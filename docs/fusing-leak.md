# test.toc node-leak investigation ("fusing" / dupLam SUP leak)

Status: **root cause narrowed to a stranded lazy-dup body; exact stranding
line not yet confirmed.** Investigation paused 2026-11-22.

## Symptom

`test.toc` (the `rep`/`O`/`I`/`E` rope + `insert` program) run under
`-DCHECK_MEM_LEAK=1 -DSAFETY=1 -DSTATS=1`:

```
010
bad result SUP pair
- ITRS: 166
remaining nodes: 28 (158)
Leaked pairs!! 28
```

Output `010` looks plausible, but the result degenerated (see below) and 28
pairs survive. Repro binary: `scratch/leak-test/sup`
(`clang -g -o sup -march=native -I. -I.. -DCHECK_MEM_LEAK=1 -DSAFETY=1
-DSTATS=1 -lm -lpthread -latomic new.c runtime3.c graph.c test.c`, run as
`./sup party-pooper`). Instrumented log: `scratch/leak-test/graphs/sup-log.txt`.

## Confirmed facts (from SUP-lifecycle log + leak dump)

1. **Two orphaned SUP pairs are the heart of the leak:** `SUP lab=333` at
   buffer locs **080** and **086** (labels in dumps are hex; 0x14d = 333).
   Both were created by `dupLam`:
   `dupLam: CREATE SUP lab=333 loc=080 (lam loc=032)` and
   `loc=086 (lam loc=03c)`. Lab 333 is the dup label of the `ins` closure
   (`(fn [x] (ins (ins x)))` in test.toc's main let).

2. **Neither 080 nor 086 is ever terminated.** 10 SUPs are created by
   `dupLam` in the run; 8 get a proper end (`negSup CONSUME`,
   `dupSup ANNIHILATE`, or `eraSup ERASE`). Only 080 and 086 have no
   consume/annihilate/erase event. Note: 4 terminations reference SUP locs
   (038/04c/056/068) that were never logged as created — those are SUPs made
   by the **second, unlogged SUP-creation site** `strictArgs`
   (`new.c:815`, `makePair(SUP, supLabel, VAR→tail1, VAR→tail2)`), plus
   free-list location reuse. Any complete SUP accounting must log both sites.

3. **The original LAM pairs (032, 03c) are still allocated and pin the
   SUPs.** After `dupLam`, the original LAM's param cell holds the SUP term
   (`move(var, sup)`) and its body cell is FREE (`bod = take(...)`). Cells
   032/03c **never appear in the `freeLoc` log** — never freed — so the LAM
   pair can never be freed, so the SUP it references can never be collected.

4. **The l1/l2 copies were applied, but their bodies never ran.** For
   SUP@080 the copies are LAM@07e / LAM@026 (the SUP's ports are
   `VAR→port1(l1)`, `VAR→port1(l2)`); their param cells hold real arguments
   (a `REF` and a `VAL`), so `appLam` fired. But the shared body — the only
   thing that would read the param, hit the SUP, and trigger `negSup` — was
   never forced.

5. **The final result degenerated.** The result loop (`runtime3.c`,
   `resultLoop`) saw only ONE SUP level (loc 004); both ports were NUL-ish,
   so the result collapsed to `I60` (0) and `bad result SUP pair` printed.
   The actual value branches (strings sitting in SUP@080/086) were orphaned,
   never wired into the result.

6. **The erased `alt` was trivial** (`VAR→067` → NUL, alts count=1). The 28
   surviving pairs are therefore NOT an un-erased alt — they leaked during
   the main computation.

## Surviving graph (28 pairs)

A connected dead subgraph:

- 2 orphaned SUP pairs: 080, 086 (ports hold live `VAR→REF` / `VAR→VAL`
  value pairs).
- 2 original LAM pairs: 032, 03c — param cell holds the SUP term, body cell
  FREE; never freed.
- Applied l1/l2 copy pairs (e.g. 07e, 026) with arguments in their param
  cells, bodies not forced.
- 3 **unforced `LAZ` thunks**: 05e, 06e, 072 — deferred `insert` calls
  (APP-chains into `insert`; the chains are self-recursive: an APP's rest
  port points back at its own LAZ).
- The lazy-dup structure of `E`: DUP@00c (both ports = LAZ@028), LAZ@028
  (`{DUP term, VAR→REF E}`), REF E @02a.
- Assorted VAR/REF/VAL indirection pairs.

## Mechanism (high confidence)

The machine **stopped early**: the redex bag drained while live deferred
redexes were still unforced. The bodies that would consume the two SUPs live
behind the unforced thunks / lazy-dups, and nothing ever forced or erased
them. Consequently the param cells (032/03c) were never taken, the original
LAM pairs were never freed, and the whole subgraph above survives.

## Suspect code paths (exact line not yet confirmed)

- **`eraLam`** (`new.c:856`): `body = take(port2); interact(ERA, body);
  move(port1, NUL);` — never frees the LAM pair, and moving NUL into a param
  that holds a live value/SUP does not erase that value (under SAFETY a
  positive at the move target would BOOM, so a LAM erased this way must have
  had an empty/erased param — i.e. the param-SUP case takes a different,
  unhandled path).
- **`eraseLazy`, DUP case** (`new.c:1001`): when a lazy-dup LAZ is erased it
  swaps SUB into the DUP's ports and **parks the shared body into a DUP port
  via `move()`** instead of erasing it. If the sibling copy is erased first
  (or its port already freed), the parked body is never reached by any later
  ERA — order-dependent leak.
- **`move`** (`new.c:421`): when the target cell is `SUB`, `pos` is simply
  left there — **no interaction, no redex**. A positive term parked this way
  is inert; it only dies if something later reads that slot.

## Open questions / next steps

1. Confirm the exact stranding path: log the body's journey
   (`move`-parking of LAZ/body terms, `forceLazy`, `eraseLazy` case + body
   tag, `eraLam`, `appLam`) and trace the bodies of LAM@07e/026 (SUP@080's
   copies) to see whether they are parked-in-SUB, erased-too-early, or left
   in an unforced thunk.
2. Determine why the redex bag drained with the thunks unforced (lost
   wakeup vs. the thunks genuinely disconnected from the result/alt).
3. Fix candidates: erase (not park) the body in `eraseLazy`'s DUP case when
   no live consumer remains; make `eraLam` account for a param holding a
   SUP; ensure the result loop keeps popping nested SUPs until a value.

## Instrumentation notes (for resuming)

- `supLog` global + `SL(...)` macro + `__attribute__((constructor))` opener
  writing `graphs/sup-log.txt`; per-event one-liners in `dupLam` (CREATE),
  `strictArgs` (CREATE — add), `negSup` (CONSUME), `dupSup` (ANNIHILATE),
  `eraSup` (ERASE), `freeLoc` (log when the freed cell holds a SUP), plus
  `ERA interact` markers in `interact()` and result-loop/alt-erase markers in
  `runtime3.c`.
- Labels in dumps are **hex**; `0x14d` = 333.
- Pair layout: even cell = port 1, odd cell = port 2; the pair's own
  tag/label live in the Term value held elsewhere, not in the buffer.
- `new-toc` (the compiler) crashes intermittently (exit 134); retry.
- Shell capture trap: `out=$(cmd > /dev/null 2>&1)` always yields empty
  `$out`; capture stderr to a file instead.

## Environment note (2026-11-22)

During this session the agent's tool-call output was repeatedly truncated at
~30–100 chars, corrupting long `edit`/`write`/heredoc payloads and long path
arguments. Consequences: the repo-root `new.c` was accidentally instrumented
and then **restored via `git checkout`** (verified clean). The scratch copy
`scratch/leak-test/new.c` carries the working instrumentation. When resuming:
prefer short commands, one small edit per call, and verify each write; do
`cd` into `scratch/leak-test` in two steps (`cd scratch; cd leak-test`) or
via a short symlink, since the full path gets truncated.
