# Implementation Notes

Working notes on the internal workings of Toccata/HVM, gathered while debugging the
BMI / hash-map work (Aug 2026). Complements `docs/implementation.md` — the emphasis
here is on the machinery that actually bit us: term layout, argument passing,
protocol dispatch codegen, and the BMI C API.

Depth marker per section: **[read]** = traced in the source this session;
**[observed]** = seen in generated code / usage, not fully traced.

## 1. Term representation (new.h) [read]

A `Term` is a single 64-bit value:

```
[ Location: 32 bits ][ Label: 28 bits ][ Tag: 4 bits ]
```

Tags:

| Tag | Value | Kind |
|---|---|---|
| VAL | 0x00 | positive native value (no location) |
| VAR | 0x01 | positive variable (indirection) |
| SUB | 0x02 | negative "possible deferred redex" |
| NUL | 0x03 | positive eraser |
| ERA | 0x04 | negative eraser |
| LAM | 0x05 | positive constructor {− +} |
| APP | 0x06 | negative constructor {+ −} |
| REF | 0x07 | positive reference (no location) |
| VL1 | 0x08 | VAL alias (`termTag` maps VL1→VAL) |
| SUP | 0x09 | positive duplicator {+ +} |
| DUP | 0x0a | negative duplicator {− −} |
| OPX / OPY | 0x0b / 0x0c | negative operations {+ −} |
| I60 | 0x0d | positive integer; `newI60(x) = (x << 4) \| I60` (header comment says 56-bit int) |
| F60 | 0x0e | positive float |
| LAZ | 0x0f | positive lazy node {− +} |

Key points:

- **Native terms carry no location** — VAL, NUL, REF, ERA, I60, F60, SUB are
  self-contained in the 64-bit value (`hasLocation` returns 0 for them).
- **Pairs occupy two consecutive buffer cells.** For a pair at location `L`:
  port 1 is `nodeBuff[L]`, port 2 is `nodeBuff[L+1]`.
  `portLoc(n, t) = n + termLoc(t) - 1`.
- The pair's tag/label live in the Term value itself, not in the buffer.

## 2. Buffer, allocation, reference counting (new.c) [read]

- `nodeBuff` is a flat array of 64-bit cells. Pairs are allocated/freed in
  2-cell chunks via an O(1) free list (`allocPair` / `freePair`).
- `glblAlloced` (SAFETY) counts live pairs — **must be 0 at test end**.
- Heap `Value`s (runtime3.c structs) are separately refcounted with
  `incRef` / `dec_and_free`; `malloc_count` / `free_count` (CHECK_MEM_LEAK)
  **must match at test end**. These are two independent leak checks.
- `take(loc)`:
  - SUB / LAZ → returns a VAR indirection to `loc` (location NOT freed).
  - otherwise → frees the cell and returns the term itself; VAR is followed
    (the returned term points at the target).
- `swap(loc, term)`: atomic exchange. If the displaced term is a deferred
  redex (SUB with a location), it is queued into the redex bag and SUB is
  returned.
- `dupeArg` duplicates an argument (refcount bump) — generated for every use
  of a global (`Term glblX_n; glblX = dupeArg(glblX, &glblX_n, 0);`).

## 3. Redex bag and interaction [read]

- Per-thread bag: `pairs.rdxs[LOCAL_PAIRS_SIZE=16000][2]`.
- `pushRedex(neg, pos)` / `popRedex` / `interact(neg, pos)`.
- SAFETY: BOOM on a "bad redex" (positive neg or negative pos).
- Codegen emits either `pushRedex(...)` (STRICT builds) or a LAZ node
  (`swap(termLoc(Rslt), makePair(LAZ, 0, args, fn))`) — the `#ifdef STRICT`
  pairs seen throughout generated C.

## 4. Argument passing: APP chains and strictArgs [read]

- A call `(f a b c)` is an APP chain: `APP(a, APP(b, APP(c, SUB)))`.
  Codegen pushes args **last-first** (each `makePair(APP, 0, arg, prev)`).
- `strictArgs(ref, args, expected, &out)` (new.c:709) collects `expected`
  strict args off the front of the chain and returns the **remaining** APP
  chain:
  - VAL / I60 / F60 / REF → collected directly.
  - LAM → wrapped in a malloc'd `TermVal` holding an allocated pair
    (this is a heap allocation — counted by malloc_count).
  - VAR → `varArg` (lazy indirection handling) [observed].
  - SUP → duplicator: builds a lazy sharing network via `argsNet` [observed].
  - NUL → frees collected args, `count = -1` (chain exhausted).
- This is how every native/inline-C function receives its arguments. The
  `expected` count is the declared arity — a mismatch means args are silently
  left in the remaining chain (see §5 pitfall).

## 5. Protocol dispatch (codegen.toc) [read]

A protocol call `(copyAssoc m k v hash shift)` compiles to two generated
pieces:

**1. Call-site thunk** (`wrap-proto`, codegen.toc:238):

```c
args = strictArgs(ref, args, 1, &arityArgs);   // collect receiver
if (arityArgs.count == 1) {
  swap(portLoc(1, args), arityArgs.args[0]);   // put receiver back at port 1
  args = makePair(APP, 0, newI60(<line>), args);
  args = makePair(APP, 0, <fileStr>, args);
  interact(args, <protoRef>);
}
```

The chain is logically intact after the swap — nothing is dropped here.

**2. Protocol dispatcher** (`emit-proto`, codegen.toc:905):

```c
args = strictArgs(ref, args, 3, &arityArgs);   // [fileStr, line, dispVal]
if (arityArgs.count == 3) {
  swap(termLoc(args), (Term)dispVal);          // receiver back in front of remaining args
  if (termTag(dispVal) == I60) { ...integer impl or BOOM "for integers"... }
  else switch (dispVal->type) {
    case <typeNum>: pushRedex(args, <implArity>); break;
    default: <default impl — the defp's body — or BOOM "found for type Y">;
  }
}
```

The impl function receives `[receiver, ...method-args]` — the full original
arg list.

**Default implementations** [observed]: a `defp` *with a body* registers that
body as the impl for the `default:` case — verified in generated code: the
`type-name` dispatcher's default pushes the defp's body fn
(check-bad-incRef.c:18819). A `defp` without a body BOOMs in the default
case ("No implementation of 'X' found for type Y ... file:line").

**Immediate/REF receiver hazards** [read, 2026-09-02 — new-compiler-plan
item 7]:

- The I60 branch checks only `.impls[IntegerType]` — it does NOT fall
  through to a default body. A protocol with a body but no Integer impl
  still BOOMs "found for integers" on an I60 receiver.
- There is no F60 branch: a Float receiver falls into
  `switch(dispVal->type)`, which dereferences the float's bits as a
  `Value*` → garbage type → BOOM. Dispatch over Float receivers is broken
  in every protocol today.
- A REF receiver hits the same dereference (a function pointer read as a
  `Value*`) → garbage type → BOOM or misdispatch.
- The planned Function-type work (new-compiler-plan.md, phase-2 item 7)
  adds a REF branch (and an F60 branch) parallel to the I60 one, with
  fall-through to the default impl.

**Pitfall:** the protocol's param list must match the call-site arity.
Codegen does not check this. A 5-arg call against a 3-param protocol
generated code that dropped the extra args (the `bmiCopyAssoc` incident —
fixed in `9f5c40c` by making `copyAssoc` a 5-param protocol).

## 6. Function codegen shape [observed]

- A `defn` body compiles to a LAM chain (one LAM per param; innermost LAM =
  last param), then the body.
- "link args to body" pattern: the body result is swapped into the LAM's
  result port, then the node is decomposed into `apps`/`lams` and re-wrapped
  in a LAZ before `pushRedex(args, seq)`.
- Protocol impls are ordinary functions (`glbl<name><n>`) wrapped in a REF
  (`Term glbl<name><n+1> = newRef(...)`).

## 7. BMI (BitmapIndexedNode) [read]

Clojure-style persistent trie node: 32-bit bitmap + packed child array;
`shift` advances by 5 per level.

`bmiCopyAssoc` (runtime3.c:2270) — the reference the Toccata port mirrors:

```
bit = bitpos(hash, shift)
if bitmap & bit:
  child = bmiChild(node, bit)
  if child != 0 (sub-node):
    return bmiUpdate(node, bit, copyAssoc(child, k, v, hash, shift+5))
  else (leaf):
    if key == currKey:
      if val == currVal: return node
      else: return bmiClone(node, bit, key, val)
    else: return bmiReplaceCopied(node, k, v, hash, shift, currKey, currVal)
else:
  return addCopiedBMI(node, k, v, hash, shift)
```

C-API hazards (both caused real bugs, see status.md):

- `bmiKey` / `bmiVal` return **borrowed** pointers into the node's array —
  the Toccata wrappers must `incRef` (double-free fixed in `9ac6c7d`).
- `bmiChild` returns 0 for leaves — the Toccata wrapper maps that to a
  Maybe (`Some`/`None`), and `bmiCopyAssoc` branches with
  `(either (map (bmiChild m bit) <recurse>) <leaf-case>)`.
- The sub-node recurse branch only executes when a position holds a sub-node
  (a hash collision at that level) — single-entry tests never reach it.

## 8. sha1 [read]

- **Truncated SHA-1**: `SHA1_HASH` is 8 bytes (64-bit digest), not the full
  160 bits (runtime3.c:1631). Standard Steve Reid public-domain core.
- `integerSha1` (runtime3.c:1829) hashes the type field then the value — but
  reads **8 bytes from a 4-byte `unsigned type`**, pulling in 4 bytes of
  adjacent stack memory. Hash may not be reproducible outside the exact
  runtime binary. Open issue — see status.md Known Issues.
- Dispatched per-type through the `sha1` function pointer
  (`Term (*sha1)(FnArity *, Term)`, runtime3.c:3225).

## 9. Build & test pipeline (Makefile) [read]

- Compiler build: `./toccata compiler.toc > new-toc.tmp` → sed hack
  (`FnArity`→`Vector`) → awk `#line` markers → clang-format → link with
  `core.c` → `new-toc` binary.
- Regression test: `./new-toc regression-tests/X.toc > X.c` (same
  post-processing) → compile with `new.c runtime3.c graph.c` →
  `./X party-pooper | sort > X.rslt`.
- `.rslt` files are golden outputs; `git diff` after a run should show only
  execution stats (ITERS, node counts).
- `REG_TESTS` list in the Makefile; `hash-map-regressions` is currently
  commented out of the list.
- Special targets: `test-hvm`, `test-hash-map`, `test-runtime`
  (all with `-DTESTING_HVM=1`).
- Flags: `-g -DCHECK_MEM_LEAK=1 -DSAFETY=1 -DSTATS=1`; ASan available via a
  commented-out CFLAGS flag.
- `hvm-core.toc` is loaded at runtime by the `new-toc` binary ("*** Loaded
  core") — editing it needs no compiler rebuild; the test rules list it as a
  prerequisite, so `make test-X` regenerates the `.c` automatically.

## 10. Toccata language notes (as observed) [observed]

- `defn` / `defp` (protocol) / `deftype` / `extend-type`.
- `!` type-annotation comments; `(inline Type "C code")` with `_1.._N`
  arg placeholders and a `result` output.
- Maybe: `None` / `Some [x]` with protocols `map`, `either`, `flat-map`,
  `cond`, `and`, `or`, `recurse`, `extract` (hvm-core.toc:439+).
- Control: `int-cond`, `cond`, `and`, `or`, `either`.
- `->` threading; `_FILE_` / `_LINE_` macros; `rt/test` from
  `regression-tester.toc`.
- Named-defn recursion works; tail recursion tested to 30000 iterations
  (test-tail-recur-1/3).
- Inline-C constraint: top level of a file, or the only code expression in a
  `defn` body (see status.md Lessons Learned).
- `let` is syntax sugar for an immediate application to an anonymous
  function: `(let [x (some expression)] ...)` is
  `((fn [x] ...) (some expression))`.
- A `let` binding cannot reference an earlier binding in the same `let`
  (`(let [m2 ... c (count m2)] ...)` is "Invalid expression") — nest the
  lets.
- **Segfault on large function bodies [observed]:** when a function gets too
  many expressions, the current compiler segfaults. Workaround: factor out
  some of the side-effecting expressions to their own functions and call them
  (see status.md Lessons Learned). `regression-tests/test-bmi.toc` did this in
  `a93b2f2` — `main` was split into `test-copy-assoc` and `test-mutate-assoc`.

## 11. Debugging [observed]

- lldb v18.1.3 at /usr/bin/lldb — concrete workflow in
  `skills/memory-leak-hunting.md`.
- `graph.c` → `graphs.dot` → `dot -Tsvg graphs.dot > graphs.svg`.
- Print helpers in new.c: `printTerm`, `printRawTerm`, `pb`, `pr`,
  `checkBuff`, `printBuff`.
- SAFETY mode gives: bad-redex BOOMs, strictArgs arity BOOMs (with
  `printTerm` dump), `glblAlloced` tracking, `swap(VOID)` BOOM.
- `prefs(char *tag, Term v)` (runtime3.c:32) is the C-level probe: prints
  `tag: I60`, `tag: <ptr> <refs>`, or `tag: <ptr>` (for null) to stderr.
  Read-only — it never touches refs. As a C statement it runs exactly where
  written, so it can be dropped at any point in a C function.
- `(prefs "tag" x)` (hvm-core.toc:36, `! tag String`) is the Toccata-level
  wrapper: copies the tag (≤63 chars) to a stack buffer — pooled String
  buffers are not reliably NUL-terminated past `len` — calls the C `prefs`,
  consumes the tag, and **returns `x` unchanged** (pass-through; the
  return-exception means `x`'s ref is NOT decremented). Because Toccata
  execution order is not lexical order (see §12), use it as a wrap —
  `(prefs "tag" <expr>)` — so the print is tied to the moment `<expr>`'s
  value is produced.
- `rt/test` aborts on failure — the process dies before the malloc/free
  counts print, leaving an empty `.rslt`. For leak hunting, evaluate the
  bare expression instead of asserting.

## 12. Evaluation and refcounting: what the prefs probes showed [observed]

From leak-hunting the BMI createNode branch (Aug 2026), with `(prefs "tag" x)`
probes at each stage of a two-assoc expression:

- **Every appearance of a value in the code is a use, and each use has its
  own ref.** The compiler arranges (dupeArg / redex construction) that each
  appearance can consume exactly one ref. Consequence: a `(prefs "tag" x)`
  probe's printed count *includes* the ref for `x`'s appearance in the call
  (the current wrapper passes `x` through rather than consuming it, but the
  appearance still carries its ref at print time), so background count =
  printed − 1.
- **Refs for future uses exist before those uses run.** Right after the let
  bindings (before any assoc executed), the probed values already carried
  refs for uses still ahead: k1 (5 appearances total) showed background 3,
  k2 (5) showed 2, v1 (4) showed 3, v2 (4) showed 2. The compiler
  pre-creates refs for upcoming uses; the exact schedule depends on code
  position, not just appearance count — k1 and k2 had the same number of
  appearances, but k1 (a first-assoc arg) carried one more eager ref than
  k2 (a second-assoc arg).
- **Unforced lazy redexes are freed with their held refs.** A `cond` branch
  that never runs (e.g. the `bmiClone` redex when the `bmiReplaceCopied`
  branch is taken) holds refs to its args in its APP/LAZ pairs, but those
  refs are released when the unforced redex is discarded. Evidence: the
  same-key-different-value test (bmiClone branch) ends diff 0 even though
  the unforced bmiReplaceCopied redex holds m/k/v/currKey/currVal refs.
- **Dataflow, not source order.** The generated code builds redex pairs
  (`makePair` APP/LAZ) and forces them as interaction demands; a value's
  refcount at any point reflects which redexes have been built and forced,
  not which source lines have "executed". Let bindings whose value is a VAR
  indirection (e.g. `m1` passed to a later call) carry no heap ref of their
  own.

## 13. Hash-map phase lessons [read]

Rescued from `docs/hash-map-plan-toccata.md` when it was removed (2026-08-26,
phase complete). The borrowed/owned ref-convention lessons live in
`skills/memory-leak-hunting.md` (Patterns 7–8); the appearance/refcount
mechanics are in §12.

- **`assoc*`'s magic number 3.** `refs-count == 3` means the caller holds
  exactly one ref to the node (1 external + 2 dupe-refs for the node's other
  two appearances in `assoc*`'s body) — i.e. safe to mutate in place. This is
  the mutate-vs-copy decision criterion in `hvm-core.toc`.
- **What the counters measure.** `malloc_count` counts `my_malloc` pool
  refills (50/300-struct batches with free lists) and saturates at the
  high-water mark — it stays ~constant across workloads and is not a workload
  signal. The leak signals are `diff` (checked-out values never returned) and
  `remaining nodes: 0 (N)`.
- **The mutate path has no no-op branch.** Unlike `bmiCopyAssoc`,
  `bmiMutateAssoc` runs `bmiSetKV` even for same-key-same-value (slot reset,
  old contents freed).

## 14. The runtime3.c C API: Term vs Value* [read]

Rescued from `skills/editing-runtime3.md` (removed 2026-08-26) — the parts
still useful when writing inline C against the runtime, re-verified against
the current source (the original doc predates some struct/signature changes).

**runtime3.c uses `Term` (unsigned long) for most operations, not `Value *`.**
This is the fundamental difference from core.c and the source of most type
adaptation work at the C/Toccata boundary.

### Key signatures

| Function | Takes | Returns |
|---|---|---|
| `incRef` | `Term v, int deltaRefs` | `Term` |
| `incRefVal` | macro: `((Value *)incRef((Term)(v), (n)))` | `Value *` |
| `dec_and_free` | `Term v, int deltaRefs` | void |
| `integerSha1` | `Term arg0` | `int64_t` |
| `strSha1` | `Value *arg0` | `int64_t` |
| `termTag` | `Term val` | `Tag` |

`newI60` / `getI60` are macros in `new.h` (the HVM term layer), not
runtime3.c functions. `termVal` is a no-op macro in `new.h`
(`#define termVal(x) (x)`) — the cast `(Term)(Value *)` is what actually
converts. Note: under `FAST_INCS` (not used by the Makefile builds), `incRef`
becomes a macro over `Value *` instead of the `Term`-taking function.

### Casts at the boundary

```c
// Value * -> Term
incRef((Term)(Value *)ptr, 1);
dec_and_free((Term)(Value *)ptr, 1);

// Term -> Value * (when a function takes Value *)
someFn((Value *)incRef((Term)(Value *)ptr, 1));
```

### Node array element types (runtime3.h)

| Node | Array |
|---|---|
| `BitmapIndexedNode` | `Term array[]` |
| `ArrayNode` | `Term array[ARRAY_NODE_LEN]` |
| `HashCollisionNode` | `Value *array[]` |

BMI/ArrayNode slots hold `Term`s (cast as needed); collision-node entries are
`Value *`s. The `Value *array[]` BMI in `core.h` belongs to the old core.c
runtime — don't confuse the two headers.

### Types that DON'T exist in runtime3.c

These exist in core.c but NOT in runtime3.c:

| Type | Replacement |
|---|---|
| `Integer` struct | Integers are I60 terms — `newI60(x)` / `getI60(x)` |
| `ListType` | Not defined — no switch cases for it |
| `HashedValue` struct | No hash caching — compute hashes fresh |
| `new_num` / `new_i24` | Use `newI60(x)` instead |

## 15. REF values and type identification [read]

Verified 2026-09-02 while settling the interpreter's primitive
representation (new-compiler-plan.md, phase-2 item 7).

- **Every core symbol is a REF term.** defns, defp dispatchers, and
  constructors — including zero-arg ones (`None` compiles to a REF that
  interacts `APP(APP(I60(0), I60(<typeId>)), args)` with `construct`) — are
  `newRef(fnPtr)` globals; a bare symbol in source *is* that REF (observed
  in generated C, e.g. test12.c:150-156). `construct` is a global REF
  (runtime3.c:3083) that builds a typed `Value` from the arg chain.
- **REFs print by name** — generated C carries a `refNames` table
  (`{fnPtr, "name"}` pairs), so `pr*` on a core symbol prints its name.
- **`type-num` aborts on REFs** (hvm-core.toc:74; `case REF:
  BOOM("too tire")` at :86). Repro: `env-test.toc` (`(type-num pr*)`)
  prints `too tire`. I60 → `IntegerType`, F60 → `FloatType`, VAL → its
  type field; the strict-args wrapper forces non-ready args first.
- **`FunctionType` (4)** is defined in runtime3.h:159 but unused in the
  new runtime. Precedent: the old core has a reified `Fn` Type that checks
  it (core.toc:264), and the new-toc typer types defn globals as `'Fn`
  (typer.toc:404, 739).
- **`dec_and_free` on a REF is safe**: it falls to the `default:` case →
  `pushRedex(ERA, pv)`, and `interactions[ERA][REF] = nop`.
- **`appVal` (APP on a VAL) BOOMs** with "Invalid APP VAL pair" unless the
  VAL is `TermType` (6) — a wrapped LAM, i.e. a local fn value (the
  `case LAM` wrap in `strictArgs`, new.c). Calling any other non-function
  value is a machine crash, not a clean error; APP on I60/F60 is `badrdx`
  (interaction-table default).
- **DUP works on values**: `interactions[DUP]` is `dupLeaf` for
  VAL/REF/I60 and `negVar` for VAR — the compiler DUPs a source value that
  is used more than once.

## 16. new-toc segfaults on nested self-application [observed]

2026-10-23, while trying to write the `fix` combinator in pure Toccata
for the superposition reader (docs/superposition-reader.md). `new-toc`
segfaults (exit 139, zero diagnostics, 5/5 reproducible) when compiling a
self-application whose lambda's body itself contains a self-application.

Minimal repro (the full `fix` shape is `scratch/probe-fix.toc`):

```toc
(defn t11 [f]
  (let [a (fn [x] (x x))]
    (a a)))

(defn main [argv]
  0)
```

Bisect table — each row a standalone file with a `main`:

| shape | result |
|---|---|
| `(let [a (fn [x] (f x))] (a a))` — single self-app | compiles |
| double-use of a captured var in a nested closure, no self-app | compiles |
| `(a a)` + `(str x x)` in the body — double-use, not self-app | compiles |
| `(a a)` + closure calling `x` twice: `(x 1) (x 2)` | compiles |
| `(x x)` inside a closure, no outer self-app | compiles |
| **`(a a)` whose body contains `(x x)`, closure or not** | **segfault** |

One level of self-application is fine; nesting a second one crashes the
compiler. Any fixed-point combinator needs self-application by
construction (the Y-combinator has the outer `(a a)` and the inner
`(x x)`), so a pure-Toccata `fix` is blocked by this bug. Working around
it is the point of the inline-C `fix` (self-referential LAZ built
directly in C, never through codegen) — see
docs/superposition-reader.md.

## 17. OPX/OPY (`+` node) × LAZ interaction bugs (new.c) [read]

2026-11-15, while chasing the `Incomplete result` abort (runtime3.c:3495,
result cell left as bare `SUB`) on `shrink/test.toc` (nested `flat-map`
with `(r (fn [f] (= f ...)))`, `r = (fn [f] (f (f [1])))`). Traced the
whole `+`-node / LAZ machinery in new.c. The happy path reduces
correctly; the defects are in the edge cases.

**How it is wired.** `makeOp` (new.c:1588) builds the `+` node as an OPX
at `T`: cell `T` (port 1) = `y` (first operand), cell `T+1` (port 2, the
result port) = a LAZ thunk `(LAZ, t, x)` sitting inside the OPX's own
port 2. The returned VAR is stale — its own cell (`T+1`) was just
overwritten by the LAZ, so following it lands directly on the LAZ.
Consumers reach the LAZ only through a VAR; all three forcing sites
clear the sitting cell first (`negVar` new.c:1465 plants the waiting
negative; `varArg` new.c:664 plants `SUB` then the retry `SUB(5,
newArgs, ref)`; the runtime3.c result loop ~:3499 plants `SUB`).
`forceLazy` (new.c:369) then pushes `(OPX, x)` → `opxNum` (new.c:923)
swaps `x` into cell `T`, takes out `y`; `y` I60 → `opyNum` computes and
`move(T+1, result)`; `y` VAR → `interact(OPY, VAR)` → `negVar` plants
the fresh OPY. The planted waiter is swapped out by that final `move`
and woken. Correct.

**Bugs found:**

1. **No `[OPX][LAZ]` / `[OPY][LAZ]` jump-table entries** (table at
   new.c:1773–1806) — both default to `badrdx`. `opxNum`'s default
   branch (new.c:936) does `pushRedex(newTerm(OPY, op, ...), arg)` with
   no LAZ check: if the first operand `y` (cell `T`) is itself a LAZ
   thunk, aborts `Bad interaction: OPY LAZ`. Likewise a bare
   (non-VAR-hidden) LAZ arriving as `x` hits `interact(OPX, LAZ)` →
   `badrdx`. The design assumes LAZes are always behind a VAR (see the
   TODO at new.c:1123) but nothing enforces that for OP ports.
2. **`forceLazy` never clears the cell the LAZ sat in, and never frees
   the LAZ pair** (the comment at new.c:370–375 admits the pair leak;
   the sharper hazard is the stale LAZ term left in the cell). Safety
   depends on every caller clearing the sitting cell first. If any path
   forces without clearing, a later `move()`/`swap()` on that cell
   returns the stale LAZ → `pushRedex(LAZ, value)` → the SAFETY check
   in `pushRedex` (new.c:182, `isPositive(neg)`) BOOMs "bad redex" (or
   `badrdx` without SAFETY). The stale LAZ's ports are already freed, so
   a double force (two consumers racing on the stale VAR `makeOp`
   returns) takes freed cells and pushes a garbage/lost redex — the
   value that was supposed to fill the cell never does.
3. **`strictArgs` (new.c:815): `case LAZ:` falls into `default:` →
   `BOOM("unhandled tag")`** — a bare LAZ as a strict argument aborts;
   only VAR-hidden LAZes (routed to `varArg`) are handled.
4. **`varArg` (new.c:691): `default: BOOM("nativeArgs")`** — if the cell
   holds an already-arrived value (race between `strictArgs`' `take()`
   and `varArg`'s `get()`), it aborts instead of using the value.

**Connection to the observed abort.** `Incomplete result` (result cell =
bare `SUB`) is the result loop's LAZ case (swap `SUB` in, `forceLazy`)
followed by the OP never completing: the wakeup that was supposed to
fill the cell was lost. Matches bug 2's double-force / stale-LAZ hazard
(or a lost retry in the `varArg`/`negVar` planting), not a
mis-computation — the `+` arithmetic path itself is sound. Graph dump
`graphs/0079-11-622770257921.dot` supports it: at abort time the `+`
node still shows `42` in port 1 and an empty (SUB/VAR) circle in port
2, i.e. the op was mid-flight when the result was read. Next step to pin
the exact lost wakeup: the per-interaction trace (commented-out dump in
`interact()`, new.c:1509) run until the last `(OPX, x)` redex, or the
`flat-map`/DUP side that feeds `k` into the `+`.
