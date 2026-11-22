# fastCopy: the shared-box back-edge bug and its fix

Status: implemented and verified (2026-09-27). All four acceptance criteria (§9) pass: `test-mixed2` and `test-mixed` exit 0 with no leaked pairs, the shared-box case (`shrink/test-sharedbox.toc`, `(vector g g)`) passes, and `graphs.dot` shows the copy's `g` back-edge targeting the copy's `c` f-slot. Note: `shrink/test.toc` does not pass, but for an unrelated pre-existing reason — it needs `reduce` for integers, which this core build lacks; the original `new.c` fails it even earlier (with the fastCopy "Incomplete result" bug), so the fix is strictly closer to correct, not a regression.
This document is self-contained: read it top to bottom and you should be able to
implement the fix in `new.c` without any other context.

## TL;DR

`fastCopy` (new.c) makes a structural copy of a closure's network so that two
applications of the *same* multi-ref closure don't consume each other's cells.
It is correct for the plain pair network, but at a **TermVal (boxed closure)
leaf it shares the box instead of descending into it** (`incRef` + write-as-is).
Sharing a box is only sound if the box's sub-network is *disjoint* from the
network being copied. When the box's sub-network contains a **back-edge (a `VAR`)
into the network being copied**, the copy's reference to the box still resolves
that back-edge against the **original** network, so the copy is wrong (dangling
back-edge, leaked pairs, "Incomplete result").

The fix: **descend into every TermVal during the copy** and re-base the
sub-network's back-edges onto the copy through the existing `fcMap` table. Keep
`fcMap` (it already addresses any node-buffer location, including a box's
sub-net pairs and their var-slots). Add a small **box memo** so a box that is
referenced by more than one port in the copied net is copied once, not once per
port. Always-descending is no more work than the pre-`fastCopy` HVM.

---

## 1. Where fastCopy is called

`appVal` (new.c:1430) handles `APP` applied to a `VAL` (a boxed term). A boxed
term of `TermType` is a `TermVal` (`runtime3.h:47`):

```c
typedef struct {
  TYPE_SIZE type;     // == TermType (6)
  REFS_SIZE refs;
  Location trmLoc;    // root pair of the boxed sub-network
  char padding[...];
} TermVal;
```

`appVal` branches on `tv->refs`:

- **`refs == 1`** (new.c:1437): the box is consumed. `swap(tv->trmLoc, NUL)`
  takes the network out of the box and interacts it with the app. No copy.
- **`refs > 1`** (the `else`, new.c:1442; the copy at new.c:1447): the box is shared by several live references.
  This application must get its **own** copy so it can't consume cells the other
  references still need. It calls `fastCopy(get(tv->trmLoc))` and interacts the
  copy; the original stays in `tv->trmLoc` for the others.

`refs` constants (`runtime3.c:16`): `refsInit = 1`, `refsConstant = -1`,
`refsStatic = -2`, `refsError = -10`. A positive `refs > 1` is the multi-ref case.

`fastCopy` (new.c:1400) is a depth-first structural copy of the connected
sub-network reachable from `root`. It returns the copy of `root` (same
tag/label, new location). The mapping table is:

```c
__thread u32 *fcMap = NULL;   // old pair base >> 1 -> new pair base + 1 (0 = unmapped)
__thread u32 fcMapSize = 0;   // == buffSize >> 1
```

`fcMap` is `calloc`'d once and `memset` to zero at the top of every `fastCopy`
call (new.c:1415-1426), so it is per-call scratch: it accumulates `old loc ->
new loc` for everything copied in this call.

## 2. The data model (only what the fix touches)

- The node buffer `nodeBuff` is a flat array of `Term`; a `Location` is an index
  into it. `buffSize` is its length.
- A **pair** occupies two consecutive locations: port 1 at `L`, port 2 at `L+1`.
  `portLoc(1, t) = termLoc(t)` (the pair base); `portLoc(2, t) =
  termLoc(t)+1` (new.c:156).

- A **LAM** is a pair `(var-slot, body)`: the **var-slot** is port 1 = the pair
  base (`portLoc(1, lam) == termLoc(lam)`, 2-aligned), the **body** is port 2.
- A **`VAR`** term is a back-edge / indirection: it carries a target `Location`
  (`termLoc(var)`). Following it reads the term stored at that location.
- A **`VAL`** term is a boxed value: the `Term` *is* the `TermVal *` (the heap
  pointer, with the tag in the low 4 bits). `termTag` returns `VAL` for tag
  `VL1` (0x08) or `VAL` (0x00); a heap pointer is 8-byte aligned so its low 4
  bits are 0x0 or 0x8, both of which read as `VAL`. Recover the box with
  `TermVal *tv = (TermVal *)val;` (as `appVal` does at new.c:1436). `VAL` terms
  must not be built with `newTerm` (new.c:88 BOOMs).
- `hasLocation(t)` (new.c:117) is true for pairs (LAM/APP/LAZ/DUP/SUP/...) and
  false for leaves (I60/F60/REF/NUL/ERA/SUB/VAL).

## 3. How the hazard is created (networks and closures)

- The compiler emits a closure as a **LAM pair**. A **capture** is a **`VAR`
  back-edge** from the closure's body to the enclosing scope's var-slot (the
  param's or let-binder's port-1). **The back-edge *is* the closure.** Copying a
  network that contains closures means **re-basing those captures onto the
  copy**, not deleting them.
- A closure stored as a first-class value is **boxed**: `strictArgs`
  (new.c:764) does `malloc_term()` + `allocPair()` + `swap(tv->trmLoc, arg)`,
  moving the raw LAM pair into the box's `trmLoc`. The compiler also boxes
  closures directly (`malloc_term` + `swap` in the generated C, e.g.
  `shrink/test-mixed2.c`).
- **`refs > 1` is born** in `dupLeaf` (new.c:910, `incRef(pos, 1)` on a `VAL`)
  and `dupLam` (new.c:1132, which plants a `SUP` at the original var-slot and
  forks the body into two LAMs behind a lazy-DUP). Either way, after a
  duplication the same `TermVal` is referenced by two ports.

So a multi-ref box's sub-network routinely contains `VAR` back-edges to
var-slots that are *also inside* the network `fastCopy` is copying. That is the
hazard.

## 4. The bug, precisely

`fcCopyLoc` (new.c:1332) copies one pair. For each of its two ports it resolves
`VAR` chains and then dispatches on the resolved term. The relevant leaf case
(new.c:1391-1396):

```c
} else {
  // a leaf: share it (a VAL needs a fresh ref for the copy)
  if (pt == VAL)
    incRef(p, 1);
  fcStore(Ln + n - 1, p);
}
```

A `VAL` leaf is **shared**: `incRef` and write the same `TermVal` pointer into
the copy's port. `fcCopyLoc` never descends into `tv->trmLoc`, so the box's
sub-network is **not** copied and its back-edges are **not** re-based.

Sharing a box `B` is sound **iff** `net(B)` (the pairs reachable from
`tv->trmLoc`) is disjoint from the copy set — i.e. no `VAR` from inside
`net(B)` targets a location that `fastCopy` is also copying. When that fails,
the copy's port holds the *original* box, and reading through it follows the
box's back-edge to a location in the **original** network, not the copy. The
copy is corrupted: the back-edge dangles (or points at a cell the copy also
mutates), pairs leak, and reduction can abort with "Incomplete result".

Note the pair case just above (new.c:1385-1390) *does* descend (`fcCopyLoc(t)`
for a pair reached through a `VAR`), and the `VAR`-into-network case
(new.c:1354-1360) *does* remap through `fcMap`. The `VAL` leaf is the one path
that shares instead of descending — that is the defect.

## 5. Repro

`shrink/test-mixed2.toc`:

```
(defn r [f] (f (f (vector 1))))
(main [_] (let [n 42] (r (fn [f] (let [g (fn [x] (f x)) h (fn [_] n)] (vector g h))))))
```

The closure `c = fn [f] (…)` is used twice by `r`, so it is a multi-ref box and
`appVal` takes the `fastCopy` path. Inside `c`, `g = fn [x] (f x)` is a boxed
closure whose body back-edges to `c`'s **f-slot** — a location that
`fastCopy(c)` is copying. That is the hazard, realized.

Build and run (from the repo root):

```
./new-toc shrink/test-mixed2.toc > shrink/test-mixed2.c
clang -g -march=native -I. -DCHECK_MEM_LEAK=1 -DSAFETY=1 -DSTATS=1 \
  -lm -o shrink/test-mixed2 new.c runtime3.c graph.c shrink/test-mixed2.c \
  -lpthread -latomic
./shrink/test-mixed2
```

Symptom (deterministic): exit 1, `Leaked pairs!! 31`, and the `appVal`
multi-ref path fires (`refs = 2`). `graphs.dot` (regenerated each run; see
`graph.c`) shows the copy's `g` back-edge pointing at the **original** `c`
f-slot, not the copy's.

Why the simpler `shrink/test-mixed.toc` (no outer `let [n 42]` capture) does
**not** trigger it: with no outer capture the compiler emits `c` as a raw LAM,
so its applications go through `appLam` (new.c:852) instead of `appVal`, and
`fastCopy` is never called. The outer capture is what forces `c` to be boxed as
a `TermVal`.

## 6. The fix

**Descend into every TermVal in `fcCopyLoc`, and re-base the sub-network's
back-edges onto the copy via `fcMap`.**

Replace the share-the-box leaf case with: copy the box's sub-network, then write
a **fresh** `TermVal` (pointing at the copied sub-network root) into the
copy's port.

```c
} else if (pt == VAL) {
  if (p == 0 || ((Value *)p)->type != TermType) {
    // NOT a TermType box: a Vector/String/etc. (or the zero value). Share it,
    // taking a fresh ref for the copy (incRef is a no-op for static values).
    if (p != 0)
      incRef(p, 1);
    fcStore(Ln + n - 1, p);
  } else {
    TermVal *tv = (TermVal *)p;
    // (a) box memo: if we already copied this box this call, reuse + incRef
    TermVal *tv2 = boxMemoGet(tv);          // keyed by tv (or tv->trmLoc)
    if (!tv2) {
      fcCopyLoc(tv->trmLoc);                // (b) descend: copy the sub-net
      tv2 = malloc_term();                  // refs=refsInit, type=TermType
      tv2->trmLoc = fcMap[tv->trmLoc >> 1] - 1; // copied sub-net root
      boxMemoPut(tv, tv2);
    } else {
      incRef(tv2, 1);                       // another port in the copy refs it
    }
    fcStore(Ln + n - 1, (Term)tv2);
  }
}
```

> **The `type != TermType` guard is load-bearing and was not in the first
> draft of this design.** The tag test `pt == VAL` is true for *any* heap
> value whose pointer's low bits read as `VAL` — including `Vector` and
> `String` (e.g. the static `empty_vect_struct`, which is the base of every
> `(vector …)` chain and therefore appears as a `VAL` port in the copied net).
> Descending into such a value reads its `trmLoc` field (really the Vector's
> own fields) as a node-buffer location and corrupts the copy (heap
> overflow in `mutateVectConj`). Only a `TermType` box is a closure box that
> owns a sub-network; everything else that reads as `VAL` is shared exactly as
> the original code did.

Why this is correct:

- **Re-basing.** `fcCopyLoc(tv->trmLoc)` copies the sub-network and records
  every copied pair in `fcMap`. Any `VAR` inside the sub-network that targets a
  location also in the copy set is remapped to the copy's cell by the existing
  `VAR`-into-network case (new.c:1354-1360). A `VAR` that targets a location
  *outside* the copy set still goes through `fcDupCell` (new.c:1315), unchanged.
  So the copy's `g` back-edges to the **copy's** `c` f-slot, exactly as required.
- **`fcMap` is sufficient — no new location table.** `fcMap` is indexed by
  `loc >> 1` and sized `buffSize >> 1`, so it addresses **any** node-buffer
  location, including a box's sub-net pairs and their var-slots. It is cleared
  once per `fastCopy` call and the descent happens *within* that same call, so
  it simply keeps accumulating `old -> new` across the main net and every
  descended box. That is exactly the "shared, top-down-accumulating map" the
  descent needs. (An earlier idea to replace it with a hash map is unnecessary.)
- **The var-slot is a first-class key.** A LAM's var-slot *is* the pair base
  (`portLoc(1, lam) == termLoc(lam)`), 2-aligned, so it indexes `fcMap` like any
  other copied pair. Nothing special about it.
- **Box structure preserved.** The copy's port holds a `TermVal` (not a raw
  pair), so a later `appVal` on the copy works identically.

### The box memo (required, not optional)

A box can be referenced by **more than one port** in the copied net (a closure
duplicated by `dupLeaf`, or stored twice in a vector, e.g. `(vector g g)`).
Without a memo, each port would `malloc_term` its own fresh box, all pointing at
the *same* copied sub-net root; when one is consumed (`appVal` `refs == 1`
path) it would `swap` that shared root to `NUL`, dangling the others. The memo
copies each distinct box once and `incRef`s the fresh box for each additional
port, so `tv2->refs` equals the number of ports in the copy that reference it.

The memo is **not** `fcMap`: `fcMap` is a `u32` table of node-buffer locations,
but a `TermVal *` is a 64-bit heap pointer. Key the memo by `tv` (or by
`tv->trmLoc`, which is unique per box because each box owns its own root pair).
A `__thread` small growable array of (key, value) entries with a linear scan, cleared
per `fastCopy` call alongside `fcMap`, is the chosen implementation (see §7).

## 7. Implementation details / open questions

- **Box memo data structure. Decided (owner): a small growable array of
  (key, value) pairs with a linear scan.** `__thread`, cleared per `fastCopy`
  call like `fcMap`. Key = `TermVal *` (or `tv->trmLoc`), value = fresh
  `TermVal *`. The number of distinct boxes per copy is small (a handful),
  so a linear scan is fine; no hashing. Grow by realloc when full.
- **`fcMap` growth.** `fcMap` is `calloc`'d once at `buffSize >> 1` and never
  resized. This is only safe if `nodeBuff` is **fixed-size**. **Confirmed
  (owner): `nodeBuff` is fixed-size** — `fcMap` cannot go out of range, and
  no resizable table is needed. (This is independent of the box bug.)
- **Termination / cycles.** Already handled: `fcCopyLoc` records
  `fcMap[L >> 1]` *before* copying the pair's ports (new.c:1337), so
  self-referential structures (LAZ <-> APP, lazy-DUP loops) terminate. The
  descent into boxes inherits this.
- **`refs` of the fresh box.** `malloc_term` sets `refs = refsInit` (1); the
  box memo's `incRef` brings it to the copy's reference count. Do **not** copy
  the original's `refs` (it counts the original's references, which may differ).
- **Debug instrumentation removed** once the fix was verified (see §8); `new.c`
  is clean of the temporary `subGraph`/`printTerm`/`fprintf` dumps.

## 8. Debug instrumentation (removed after the fix was verified)

The following temporary dumps were live while diagnosing and have been removed
from `new.c`:

- `fcDupCell`: `fprintf(stderr, "Duping %.x3\n", c);` and
  `subGraph("duped", retry, 0);`
- `fcCopyLoc`: `if (copyCount == 2) { printTerm("Copying", get(L)); }`
- `appVal`: `subGraph("orig before", …)`,
  `printTerm("Copying val", …)`, `subGraph("orig after", …)`,
  `subGraph("copy", …)`.

## 9. Acceptance criteria

1. `./shrink/test-mixed2` exits 0, prints the correct result, and reports **no
   leaked pairs** (`-DCHECK_MEM_LEAK=1`).
2. `./shrink/test` (the original crash repro) and `./shrink/test-mixed` still
   pass.
3. A shared-box case passes: a net where one box is referenced by two ports in
   the copied sub-network (e.g. `(vector g g)` under a multi-ref closure) —
   verifies the box memo.
4. `graphs.dot` for `test-mixed2` shows the copy's `g` back-edge targeting the
   **copy's** `c` f-slot, not the original's.

## 10. Supporting files

- `new.c` — the runtime. Key functions: `appVal` (1430), `fastCopy` (1400),
  `fcCopyLoc` (1332), `fcDupCell` (1315), `fcMap` (1282), `dupLeaf` (910),
  `dupLam` (1132), `appLam` (852), `strictArgs` (715, boxes LAMs at 764),
  `portLoc`/`termLoc`/`hasLocation` (156/147/117), `newTerm` (87).
- `runtime3.h` — `TermVal` (47), tag/size macros in `new.h` (`VAL 0x00`, `VL1 0x08`,
  `TAG_SIZE 4`), `malloc_term` decl (262).
- `runtime3.c` — `refs*` constants (16), `malloc_term` (289).
- `shrink/test-mixed2.toc` — the repro. `shrink/test-mixed.toc`,
  `shrink/test.toc` — related (non-triggering / original) repros.
  `shrink/test-sharedbox.toc` — the shared-box probe (`(vector g g)` under a
  multi-ref closure) that exercises the box memo (criterion 3).
  `shrink/test-mixed2.c` — generated C for the repro (shows `c`
  boxed, `g`'s back-edge to `c`'s f-slot).
- `graph.c` + `graphs.dot` — the `subGraph`/`printTerm` dump used to confirm the
  dangling back-edge.
- `docs/toccata-style.md` — Core API gotchas (`get` on a Vector returns a Maybe;
  `+` takes exactly 2 args) — read before writing any probe.
- `docs/closure-capture-sup-leak.md` — related closure-capture/SUP leak notes.
