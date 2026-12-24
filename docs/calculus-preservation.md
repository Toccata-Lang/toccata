# Step 2: Preservation — per-rule analysis

Step 2 of the validity proof plan (docs/calculus-validity-proof.md): show
that every interaction rule of docs/calculus.md maps a well-formed net to a
well-formed net. Formally: if ⊢ N and N → N' by a single rule, then ⊢ N'.
Well-formedness is linearity plus edge legality (docs/calculus-formal-net.md
§3–§4), so the job is, per rule: check that no port receives two edges, that
every new edge is legal (E0–E3/X1), and that no edge joins two ports of the
same node.

## 0. Method and reading conventions

- **Sources.** Per the owner's global ruling (2026-12-23, R7 adjudication):
  **the graph is the source of truth; the prose is a guide only** — it may be
  ambiguous, vague, or even wrong, and is tightened up at landing. The graph
  structure (nodes/edges) of the twelve dot files referenced by
  docs/calculus.md is authoritative. (This supersedes the earlier "prose is
  normative for rule content" convention.) Per owner instruction,
  all dot file *names* and *comments* are ignored as stale/wrong; only the
  drawn structure of the diagrams that generated the SVGs is trusted, and
  only where it is a well-formed port graph.
- **Diagrams are read structurally.** Node identity comes from shape/color
  and edge pattern, never from labels; port identity from the node signature
  (principal = `π`, the two base ports = `α₁`, `α₂`, polarities per the node
  table). Where a diagram's structure is not a well-formed port graph (double
  edges at a port, edges to non-port anchors, same-node edges), the diagram
  is treated as an artifact and flagged, not modeled.
- **Terminals.** Lowercase `a, b, x, y, v, c, d, q` denote root ports of
  arbitrary untouched subnetworks ("contexts"). A terminal's polarity and
  kind (principal-rooted or aux-rooted) are *derived* from the Before
  pattern's well-formedness, not chosen.
- **Local surgery.** Every rule is a local operation on a well-formed net:
  a match (a small well-formed subgraph with terminals at its boundary), a
  set of consumed nodes, created nodes (fresh identities), deleted edges, and
  created edges among {old free ports, terminals, new nodes' ports}.
  Everything outside the match is untouched, hence stays well-formed. Only
  the local subgraph needs checking.

## 1. Legality lemmas

Three lemmas do all the work. In each, `pol(·)` is the port polarity from the
node signature; "kind" of a terminal is whether its root port is principal or
aux.

### Lemma W (cross-splice, aux hosts)

Let terminal `t₁` attach at port `p` and terminal `t₂` attach at port `q`,
with `p`, `q` both **aux** and `pol(p) ≠ pol(q)`. Deleting `{p,t₁}`,
`{q,t₂}` and creating `{t₁,t₂}` yields a legal edge, unconditionally on the
kinds of `t₁`, `t₂`.

*Proof.* Say `pol(p)=+`, `pol(q)=−` (the other case is symmetric). From
well-formedness of `{p,t₁}`: if `t₁` is principal then `pol(t₁)=+` (E2), if
aux then `pol(t₁)=−` (E3). Likewise `{q,t₂}`: principal ⇒ `pol(t₂)=−`, aux
⇒ `pol(t₂)=+`. The four kind combinations give:

| kind(t₁) | kind(t₂) | pol | new edge {t₁,t₂} | legal by |
|----------|----------|-----|------------------|----------|
| principal (+) | principal (−) | +/− | both principal, opposite | E1 |
| principal (+) | aux (+) | +/+ | principal/aux, same | E2 |
| aux (−) | principal (−) | −/− | aux/principal, same | E2 |
| aux (−) | aux (+) | −/+ | both aux, opposite | E3 |

All four legal. ∎

### Lemma R (re-wiring from an aux source)

Let terminal `t` attach at an **aux** port `p` with `pol(p)=P`. Delete
`{p,t}`, create `{p',t}`. The new edge is legal *unconditionally* (both kinds
of `t`) exactly when:

- `p'` is **aux** with `pol(p') = P`, or
- `p'` is **principal** with `pol(p') = ¬P`.

In the other two combinations (`p'` aux with `¬P`; `p'` principal with `P`)
the edge is illegal for *both* kinds of `t`.

*Proof.* If `t` is principal then `pol(t)=P` (E2, since `p` is aux); if `t`
is aux then `pol(t)=¬P` (E3). Check the four target cases:

- `p'` aux, `pol(p')=P`: `t` principal (+…): E2 same `P/P` ✓; `t` aux:
  E3 opposite `¬P/P` ✓.
- `p'` principal, `pol(p')=¬P`: `t` principal: E1 opposite `P/¬P` ✓; `t`
  aux: E2 same `¬P/¬P` ✓.
- `p'` aux, `pol(p')=¬P`: `t` principal: E2 same `P/¬P` ✗; `t` aux: E3
  opposite `¬P/¬P` ✗. **never legal.**
- `p'` principal, `pol(p')=P`: `t` principal: E1 opposite `P/P` ✗; `t` aux:
  E2 same `¬P/P` ✗. **never legal.** ∎

Lemma R is the source of every obstruction below: re-wiring a terminal onto a
principal port of the *same* polarity as its old host, or onto an aux port of
the *opposite* polarity, is impossible.

### Lemma E (ERA is polarity-blind)

Any edge incident to an ERA port is legal (E0), regardless of the other
endpoint's type, role, or polarity. Hence parking an ERA (new or existing) on
any port or terminal is well-formed, and consuming two ERAs together (R0)
preserves well-formedness.

### Note on X1

No verified rule's *reduct* uses the X1 lazy-DUP back edge. The back edges
are position-level artifacts of the extended (implementation) representation
of a thunk; under the expansion map of docs/calculus-formal-net.md §6 they
are eliminated, and the pure-net reducts below never need them. X1 matters
for Step 6 (simulation), not for preservation.

## 2. Per-rule analysis

Verdict key: ✓ proved · ⚠ conditional / needs re-specification · ✗ blocked.

### R0. ERA–ERA annihilation — ✓

(From docs/calculus-formal-net.md §9 decision 6: connected ERAs simply
cancel.)

- **Match:** edge `{ERA₁, ERA₂}` (legal by E0).
- **Surgery:** consume both ERAs; delete the edge. No new edges.
- **Check:** no new edges ⇒ nothing to check for legality; both endpoints'
  ports are consumed, so linearity is preserved. No same-node edge (the two
  ERAs are distinct nodes).
- **Verdict:** ✓. (This rule is needed because R1/R2/R4 can place an ERA on
  a port already carrying one.)

### R1. ERA/(APP|LAM|DUP|SUP) — ✓

docs/calculus.md diagrams only ERA/LAM; the section title groups the four.
The surgery is identical for all four (only the consumed node's type
changes), so one proof covers the family.

- **Match:** redex `{ERA, X.π}` (E0), X's aux terminals `a` (at `α₁`) and
  `b` (at `α₂`).
- **Surgery:** consume X and the redex ERA; create two fresh ERA nodes with
  edges `{ERA₁, a}` and `{ERA₂, b}`.
- **Check:** both new edges are E0 (Lemma E) regardless of X's type or the
  terminals' kinds. Each new ERA's single port carries one edge; `a`, `b`
  carry one edge each. Linearity ✓. No same-node edge.
- **Node/edge delta:** −1 X, −1 ERA, +2 ERA (nodes: 0); −3 edges, +2 (edges:
  −1).
- **Flags:** F-a — **RESOLVED (owner-confirmed).** The uniform `a→ERA₁,
  b→ERA₂` routing (α₁ terminal → first fresh ERA, α₂ terminal → second)
  holds for ERA/APP, ERA/DUP, and ERA/SUP as for the diagrammed ERA/LAM.
  Only ERA/LAM is diagrammed; the reading was inferred from the section
  title and the older ERA/SUP diagram ("two ERAs connect to x and y") and
  is confirmed.

### R2. SUB/ERA — ✓

- **Match:** redex `{ERA, SUB.π}` (E0); SUB aux terminals `a` (α₁, −), `b`
  (α₂, +).
- **Surgery:** consume SUB and ERA; create `ERA₁—a`, `ERA₂—b`.
- **Check:** Lemma E for both edges. Linearity ✓.
- **Flags:** F-b — **RESOLVED (owner-confirmed).** Prose (`a→ERA, b→ERA`)
  is normative. Owner's clarification: `b` is an **unspecified network,
  possibly empty**; it eventually carries a **location pointer back to the
  SUB node**; and after the interaction **the SUB node is replaced with an
  ERA value**. Consequences: SUBNUL.dot's "b chained to a second circle"
  is that location pointer (node-level, not a port edge — the pure-net
  proof is unaffected); the same-node edge `SUB:se—SUB:e` remains an
  artifact; the SUB→ERA value replacement is an extended-system (Step 6)
  detail, orthogonal to the graph surgery proved above. Also: the bare-SUB
  vs labeled-SUB guard in the prose is an extended-system detail; the formal
  rule fires on a bare (payload-free) SUB per docs/calculus-formal-net.md
  §4.

### R3. ERA/LAZ DUP — ✓ (re-specified per F-c/d/e; owner-confirmed)

- **Prose Before:** "ERA connects to LAZ principal. `a` connects to LAZ
  principal. LAZ aux ports connect to DUP and `x`." ERALAZDUP1.dot's Before
  draws both `ERA` and `a` attached at `LAZ.π`.
- **Original concern (F-c):** two edges at `LAZ.π` looked like a linearity
  violation. **Resolved:** they are two *location pointers* (`ERA→LAZ`,
  `a→LAZ`), not port edges — a LAZ/DUP thunk tolerates two location pointers
  (LAZ's "two nodes pointing to it" property, docs/calculus.md LAZ section).
  The Before is a well-formed pure-net state.

**Re-specification (owner-confirmed; closes F-c/d/e).**

- **Before (pure net):** port edges `LAZ.α₁—DUP.π` (E2, −/−) and `LAZ.α₂—x`;
  location pointers `ERA→LAZ` and `a→LAZ` (`LAZ.π` carries no port edge).
  Well-formed: every port ≤1 edge; the two pointers consume no ports. There
  is **no principal-port redex** (ERA touches LAZ only by pointer) — R3 is a
  relocation/annotation step, not a redex-consuming reduction (flagged; owner
  confirmed intended).
- **Step:** ERA's location pointer at LAZ is removed; ERA is attached as a
  **port edge** `ERA—DUP.αᵢ` (E0, Lemma E) at **either** DUP aux port
  (nondeterministic, `i ∈ {1,2}` — this is F-d). `a`'s pointer at LAZ, and
  LAZ, DUP, `x`, all survive. The prose's branching ("if `a` is then also
  interacted with ERA…" / "if instead `a` forces the DUP…") describes
  *future* queued interactions (other rules) and is **excluded from R3
  proper** (F-e).
- **After (pure net):** port edges `LAZ.α₁—DUP.π`, `LAZ.α₂—x`, and the new
  `ERA—DUP.αᵢ` (E0); location pointer `a→LAZ`. `LAZ.π` remains free.

**Check.** The only port-edge change is adding one E0 edge `ERA—DUP.αᵢ` to a
previously free DUP aux port (DUP.αᵢ had no edge; after the step it carries
one). ERA's old attachment was a location pointer (not a port), so removing
it is not a port operation. Lemma E makes the new edge legal regardless of
which aux port or polarity. Linearity ✓ (`LAZ.α₁`, `LAZ.α₂`, `DUP.π`,
`DUP.αᵢ`, `x`, `ERA` each carry ≤1 edge); no same-node edge; the `a→LAZ`
pointer is preserved.

**Status:** ✓ preservation proved. The rule is nondeterministic over the two
DUP aux ports; preservation holds for either (Lemma E). Step 6 must absorb
the two location pointers (`ERA→LAZ`, `a→LAZ`) like the R6b/R8 pointers.

### R4. ERA/LAZ APP — ✓ (candidate; preservation robust to a flagged ambiguity)

- **Match:** redex `{ERA, LAZ.π}` over an operation thunk
  (`LAZ.α₁—APP₂.π`, `LAZ.α₂—v`). The "spine looping back to LAZ" is a
  position-level artifact (APP₂'s closing edge points at LAZ's storage
  cell), absent in the pure net.
- **Surgery (prose-literal):** consume LAZ and the redex ERA; create
  `ERA₁—v` and `ERA₂—APP₂.π`. APP₂'s own aux ports untouched.
- **Check:** both new edges E0 (Lemma E). APP₂.π's old edge (—LAZ.α₁) and
  v's old edge (—LAZ.α₂) are consumed; each port ends with one edge.
  Linearity ✓.
- **Flag F-f — RESOLVED (owner-confirmed):** ERALAZOP.dot's After shows a
  *third* small circle on `APP₂.α₂`; it is the **position-level artifact**
  — the updated target of the same closing back-pointer the Before already
  had (APP₂.α₂ → LAZ cell, now → the parked ERA cell), no formal edge. The
  Before's closing edge was already adjudicated position-level (drawn to a
  non-port `:s` anchor); promoting its After counterpart to a real edge
  would create an ERA edge with no real predecessor. The pure-net After is
  exactly the surgery above; Step 4 need not revisit.

### R5. APP/LAM — ✓

- **Match:** redex `{APP.π, LAM.π}` (E1, −/+). APP aux `a` (α₁, +), `b`
  (α₂, −); LAM aux `x` (α₁, −), `y` (α₂, +).
- **Surgery:** consume APP and LAM; splice `a—x` and `b—y`.
- **Check:** `a—x`: hosts `APP.α₁(+)` and `LAM.α₁(−)`, both aux, opposite
  ⇒ Lemma W ✓. `b—y`: hosts `APP.α₂(−)` and `LAM.α₂(+)`, both aux, opposite
  ⇒ Lemma W ✓. Terminals used once each; linearity ✓. (The spliced edge may
  be a fresh E1 redex when both terminals are principal-rooted — allowed;
  redexes may arise.)
- **Cross-check:** APPLAM.dot After draws exactly `x—a` and `y—b`. ✓

### R6. APP/SUP — ✓ (both cases; R6b re-specified per F-j, owner-confirmed)

#### R6a. x = ERA (degenerate) — ✓

docs/calculus.md: "If one of the ports of the SUP node has an ERA, this just
becomes an interaction between the APP node and the other port."

- **Match:** redex `{APP.π, SUP.π}` (E1); SUP.α₁ carries ERA (call it `x`),
  SUP.α₂ carries `y`; APP aux `a`, `b`.
- **Surgery:** consume SUP and the ERA on α₁; re-wire `y` from `SUP.α₂` to
  `APP.π`. APP survives with `a`, `b` intact.
- **Check:** re-wire `y`: `p=SUP.α₂(+)` aux, `p'=APP.π(−)` principal,
  opposite ⇒ Lemma R ✓. Linearity ✓.
- **Flags:** F-g — **RESOLVED (owner-confirmed).** The prose sentence "SUP
  aux port carries ERA" is stale (a description of the Before state,
  inconsistent with SUP being consumed — NEGSUP1.dot's After has no SUP and
  no ERA circle). The surgery stands as above: consume SUP and the ERA,
  re-wire `y` to `APP.π`; the second prose sentence and the diagram agree.

#### R6b. general case — ✓ (re-specified per F-j; owner-confirmed)

**Match and side-condition (pinned per CP-3 ruling, owner ruling 2026-12-24,
docs/calculus-confluence.md §4):** redex `{APP.π, SUP.π}` (E1); `SUP.α₁`
and `SUP.α₂` are **not ERA** — the general (non-degenerate) case. An ERA on
either aux port is R6a's degenerate case; the side-condition makes R6a/R6b
exclusive (the prose's own degenerate/general division) and closes the
R6a×R6b critical pair.

Prose After: "The only live edge is SUP principal ↔ `b`. SUP aux ports
connect to two LAZ nodes. Each LAZ aux port points at an APP … and each APP
aux port connects back to its LAZ. LAZ aux ports connect to `x`/`y`. APP aux
ports connect to the LAZy DUP, which in turn connects to `a`."

**Forced skeleton** (prose + NEGSUP.dot structure, all edges legal):

- `SUP.π—b` (re-wire from `APP.α₂(−)` to principal `+`, opposite ⇒ Lemma R).
  [Legality *forces* the `b`-host to be SUP, not DUP: `b—DUP.π` is
  same-polarity-principal ⇒ Lemma R "never legal".]
- `SUP.α₁—Z₁.π`, `SUP.α₂—Z₂.π` (E2, +/+).
- `Z₁.α₁—A₁.π`, `Z₂.α₁—A₂.π` (E2, −/−).
- `Z₁.α₂—x`, `Z₂.α₂—y` (re-wire from `SUP.αᵢ(+)` to aux `+`, same ⇒ Lemma
  R ✓).
- `Z₃.α₁—D.π`, `Z₃.α₂—a` (the "LAZy DUP" `Z₃`+`D`; `a` re-wire from
  `APP.a₁(+)` to aux `+` ⇒ Lemma R ✓). [Legality forces `D` to be DUP:
  `Z₃.α₁(−)—D.π` is E2 only if `D.π=−`.]

**Obstructions as drawn** (all dissolved by the re-specification below):

1. **Double edge at `Z₃.π`.** The prose "each APP aux port connects back to
   its LAZ" requires `A₁.α₁` and `A₂.α₁` both to reach a LAZ principal. But
   `Z₁.π`, `Z₂.π` are already consumed by `SUP.αᵢ`, and `Z₃.π` is consumed
   by `Z₃.α₁—D.π`. No free LAZ principal remains. NEGSUP.dot draws exactly
   this: `cn1.α₁` and `cn2.α₁` both point at `lzA.π`.
2. **`Aᵢ.α₂` has no legal target.** "APP aux ports connect to the LAZy DUP":
   `D.π` is taken by `Z₃.α₁`; `D.α(−)—Aᵢ.α₂(−)` is same-polarity aux/aux ⇒
   E3 requires opposite ⇒ illegal.
3. **"DUP … connects to `a`" is impossible as literally stated.**
   `D.α(−)` to `a` (which faced `APP.a₁(+)`, so `a` is + principal or −
   aux): + principal ⇒ E2 same `−/+` ✗; − aux ⇒ E3 opposite `−/−` ✗. Never
   legal. (The skeleton above instead routes `a` through `Z₃.α₂`, which *is*
   legal; this is now confirmed as the intended reading.)
4. **Diagram artifacts.** NEGSUP.dot's After has two edges at `lzA.π`
   (obstruction 1) and two edges terminating at `:s` anchors, which are not
   ports of the up-triangles (`cn1.α₂`, `cn2.α₂`).

**Re-specification (owner-confirmed; closes F-j).** The After has **three
LAZ nodes**: `Z₁`, `Z₂` — each a LAZ/APP pair, a thunk APP hanging off its
negative aux port (`Z.α₁—A.π`) — and `Z₃`, the LAZ half of one shared
LAZy DUP (`Z₃` + `D₁`, `D₁` not forced). The APP aux connections are **location pointers, not port edges**: each
thunk APP's back-port `Aᵢ.α₂` points back at its own LAZ (`A₁.α₂→ Z₁`,
`A₂.α₂ → Z₂`, the one whose thunk edge points at it), and its remaining aux
port `Aᵢ.α₁` points at the LAZ of the shared LAZy DUP (`A₁.α₁→ Z₃`,
`A₂.α₁ → Z₃` — two nodes, one location: the invariant break, F-n). All four
are free in the pure net; the Step 6 expansion map absorbs them. This makes
both prose sentences literally true: "each APP aux port connects back to its
LAZ" = the `α₂` back-pointers; "APP aux ports connect to the LAZy DUP" = the
`α₁` pointers. `a` rides on `Z₃.α₂`.

**Final edge list** (9 edges; `S` = surviving SUP, `A₁`/`A₂` = thunk APPs,
`D₁` = shared DUP; `a`, `b`, `x`, `y` = terminals):

```
 1  S.π   — b          live edge (re-wire from APP.α₂); the only possible redex
 2  S.α₁  — Z₁.π       E2 (+/+)
 3  S.α₂  — Z₂.π       E2 (+/+)
 4  Z₁.α₁ — A₁.π       E2 (−/−), thunk edge
 5  Z₂.α₁ — A₂.π       E2 (−/−), thunk edge
 6  Z₁.α₂ — x          re-wire from SUP.α₁
 7  Z₂.α₂ — y          re-wire from SUP.α₂
 8  Z₃.α₂ — a          re-wire from APP.α₁ (shared LAZy DUP carries a)
 9  Z₃.α₁ — D₁.π       E2 (−/−)

Location-pointers (free in the pure net):
  A₁.α₁ → Z₃, A₂.α₁ → Z₃   (the shared LAZy-DUP's LAZ; two nodes, one location)
  A₁.α₂ → Z₁, A₂.α₂ → Z₂   (back at the LAZ that points at each APP)
```

**Check.** Linearity: `S` 3/3, `Z₁` 3/3, `Z₂` 3/3, `Z₃` 2/3 (π free),
`A₁` 1/3, `A₂` 1/3, `D₁` 1/3 (π only); `b`, `x`, `y`, `a` once each.
Legality: edges 2–5, 9 are E2 (same polarity); edges 1, 6, 7, 8 are Lemma R
re-wirings in always-legal zones (1: aux − → principal +, opposite;
6, 7: aux + → aux +; 8: aux + → aux +), legal for both kinds of terminal.
All edges in {E1, E2, E3}; no X1 needed; no same-node edge. The three
obstructions dissolve: `Aᵢ.α₁→ Z₃` are location pointers, so no double
edge at `Z₃.π`; `Aᵢ.α₂` points at its own LAZ, not an edge;
`a` is routed via `Z₃.α₂`. The only possible residual redex
is edge 1, matching the prose "the only live edge is SUP principal ↔ `b`".

**Status:** ✓ preservation proved for the re-specified reduct. The
location pointers are an invariant-break recorded as F-n and an obligation
on the Step 6 expansion map.

### R7. DUP/LAM — ✓ (re-specified per F-k; owner-confirmed; Copy Lemma proved)

Prose After (pre-tightening): "`a`, `b` each connect to a LAM. LAM aux ports
connect to SUP. SUP principal connects to `x`. LAZ aux ports connect to DUP
and `y`." The two SUP sentences are **stale** (owner ruling, Q2): no SUP node
exists in the reduct, and the wiring is illegal in any case — LAM's only free
aux is α₂(+), SUP aux ports are (+) (E3 same-polarity, never legal), LAM.α₁
is taken by `b`, SUP.π is taken by `x`. No one-word substitution repairs
them (SUP→DUP: no LAM aux connects to any DUP in the dot, and "DUP.π—`x`"
is never-legal for a P=− terminal; SUP→LAZ: legal in isolation but
contradicts the dot — `laz2.π` carries `a`/`a*`, not `x` — and collides with
the next sentence). Per the global ruling, the graph (DUPLAM.dot) is the
source of truth; the skeleton below follows it.

**Naming (owner ruling, Q1 — dot order).** Before: redex `DUP.π—LAM.π`;
`DUP.α₁—x`, `DUP.α₂—y`; `LAM.α₁(−)—b`, `LAM.α₂(+)—a`. `a` is the positive
node, principal-rooted (body side); `b` the negative node, principal-rooted
(binder side) — its kind is schematic: a bare SUB (no deferred redex), a DUP
node or a tree of DUP nodes (`a`'s positive aux ports point at the tree's
negative aux leaves, E3 opposite ✓), or an ERA (E0, polarity-blind). The old
F-k note "`b` cannot land on a principal port" was an artifact of the
prose-order assumption: under the ruled naming `b`→LAM.π is always-legal and
`a` is the terminal blocked from principal+ (every LAZ principal is +, so
`a`/`a*` can never port-edge into a LAZ principal — the dot's `a`,`a*` →
`laz2.π` links are forced location pointers, F-c species).

**Boundary obstructions to the literal prose skeleton** (Lemma R zones;
#2–#3 are node-polarity facts, unchanged by the Q1 ruling; #1 swapped sides
under it):

1. (swapped) `b`→new-LAM.π is always-legal; `a`→new-LAM.π is never legal.
2. LAM.α₂(+)—SUP.αᵢ(+) is E3 same-polarity — never legal; only α₁ ports can
   reach SUP's aux ports, and SUP.π is taken by `x` (blocked by linearity).
3. `y` (P=−) → LAZ.α₂(+) is never legal — the prose's "LAZ aux ports connect
   to DUP and `y`" would force the non-canonical wiring LAZ.α₁—`y`,
   LAZ.α₂—DUP.αᵢ, blocking the canonical `Z.α₁—D.π` thunk edge.

**Copy Lemma — PROVED (clone part).** The bulk-copy walk (clone every node
of the copied subnetwork `S` exactly once, memoize on visited; terminal edges
map to the same terminal; the walk stops at an outside SUB, not cloned)
terminates in ≤ |S| steps, and the clone map f is a port-graph isomorphism
`S → copy(S)`: a bijection preserving node type, port role, and polarity;
every edge maps to an edge of the same kind (E1/E2/E3; X1 by the same
argument) and conversely; linearity and no-same-node-edge are preserved —
every legality condition is a function of (node type, port role, polarity)
only, all preserved by f. **Copy-order constraint:** `b`'s tree must be
traversed and copied **before** `a`, so that all of its leaves are in the
visited set before `a`'s multiple pointers reach them — they then bottom out
onto the existing clones (shared, not re-cloned); this is the
"already-visited" bottom-out condition doing real work. (The constraint's
rationale confirms the settled reading: the `a.aux—b` links are location
pointers — see the note under the edge list.) Scope: the cloned
interior + terminal re-attachments; the outside-node LAZy-DUP surgery is
rule-level, checked below.

**Re-specification (owner-confirmed; Q1–Q5 ruled; closes F-k).** Consume the
redex DUP+LAM; bulk-copy the closure (Copy Lemma ⇒ the copy is well-formed
and ≅ the source). Two new LAMs, one per continuation: **L₁** the copy side
(`x`→L₁.π; auxes carry the copies `a*`@α₂, `b*`@α₁) and **L₂** the source
side (`y`→L₂.π; auxes carry `a`@α₂, `b`@α₁) — same port indices as the
Before, always-legal for both terminal kinds. Each node encountered outside
the copied closure (not yet visited; e.g. `q`, an arbitrary network rooted at
a positive term) gets **one LAZy DUP** (a LAZ `Z` + one DUP `D` that is not
forced): the outside node itself survives and rides `Z.α₂`; `Z.α₁—D.π` is
the canonical thunk edge; `D`'s aux ports are free. The LAZy DUP is inserted
at the outside node's location in the source network, and the source's and
the copy's references to it become **two location pointers at the shared
thunk** — in the implementation these route through the DUP's aux ports
(each holding a location pointer to its LAZ), an encoding detail the Step 6
expansion map absorbs; the pure net keeps the dot's abstraction (two
pointers at `Z.π`, F-c/F-n species). Multiple outside nodes → multiple
LAZy DUPs, each independently treated.

**Final edge list** (8 edges; `L₁`/`L₂` = the new LAMs, `Z₁`/`D₁` = the
outside-node LAZy DUP; `x`, `y`, `a`, `b`, `q` = terminals, `a*`, `b*` =
their copies):

```
 1  x    — L₁.π     re-wire from DUP.α₁; possible residual redex if x is
                    principal−
 2  y    — L₂.π     re-wire from DUP.α₂; ditto
 3  b    — L₂.α₁    re-wire from LAM.α₁ (same index; E2 −/−; E0 if ERA)
 4  b*   — L₁.α₁    copied binder terminal (same index)
 5  a    — L₂.α₂    re-wire from LAM.α₂ (same index; E2 +/+)
 6  a*   — L₁.α₂    copied body terminal (same index)
 7  Z₁.α₁ — D₁.π    E2 (−/−), thunk edge
 8  Z₁.α₂ — q        outside node rides the LAZ aux (E2, +/+)

Location-pointers (free in the pure net):
  a → Z₁, a* → Z₁   source and copy reference the shared LAZy-DUP thunk
                    (two nodes, one location — F-n species; the
                    implementation routes them via D₁'s aux ports)
  a.aux → b         interior closure links: a's positive aux locations
  a*.aux → b*       point at b's root / tree leaves (b first, then the
                    copies); location pointers, F-c/F-n species —
                    NOT port edges (see the note below the list)
```

(The `a.aux—b` link inside the closure — the dot's `b`—`a` terminal-to-
terminal edge, drawn with bad anchors — is interior structure: **settled as
location pointer(s)** (a's positive aux locations point at `b`'s root / the
tree's leaves; the copies' `a*.aux → b*` likewise), free in the pure net,
absorbed by the Step 6 expansion map. Rationale: (1) the copy-order
constraint is load-bearing only under the pointer reading — with port edges
the Copy Lemma's isomorphism would make traversal order immaterial; (2) the
owner's ruling language is "pointing at"; (3) it is the F-c/F-n species
(multiple references converging on shared structure), as in F-b and F-n.
The dot cannot discriminate visually — terminal attachments are all drawn
as edges — but its structural facts are coherent only as pointers.)

**Check.** Linearity: `L₁` 3/3, `L₂` 3/3, `Z₁` 3/3 (α₁, α₂ only — π free),
`D₁` 1/3 (π only; auxes free, unforced); `x`, `y`, `a`, `b`, `q`, `a*`,
`b*` once each. Legality: edges 1–2 are Lemma R re-wirings in the always-
legal zone (aux − → principal +, opposite), possible residual redexes only
where the terminal is principal−; edges 3–6 are same-index re-wirings,
always-legal for both terminal kinds (E2 same-polarity; E0 if ERA); edges 7–8
are E2. No X1 needed; no same-node edge; no double edge at any port — `a`
and `a*` are location pointers, not edges, so `Z₁.π` carries no port edges
(the two-pointers-one-location invariant break is the F-n species, already
tolerated in R3/R6b/R8, and is an obligation on the Step 6 expansion map).
The Copy Lemma covers the cloned interior; the LAZy-DUP surgery is legal by
the same R6b/R8 pattern.

**Status:** ✓ preservation proved for the re-specified reduct. The Copy Lemma
discharges the bulk-copy half of F-k; the boundary skeleton is the ruled
candidate (A). The location pointers are the F-n-species invariant break and
an obligation on the Step 6 expansion map.

### R8. DUP/SUP — ✓ (re-specified per F-l; owner-confirmed)

Prose After: "`a` connects to a new SUP. `b` connects to a new SUP. Each new
SUP aux ports connect to LAZ and DUP chains routing to `x`, `y`. The LAZ aux
ports connect to DUP and the respective x/y terminals. DUP aux ports connect
to LAZ and the other LAZ, forming cross-chains."

**Forced skeleton** (prose + DUPSUP.dot, all legal):

- `a—S₂.π`, `b—S₃.π` (re-wire from `DUP.α(−)` to principal `+`, opposite ⇒
  Lemma R ✓).
- `S₂.α₁—Z₂.π`, `S₂.α₂—Z₃.π` (E2, +/+).
- `Z₂.α₁—D₂.π`, `Z₃.α₁—D₃.π` (E2, −/−).
- `Z₂.α₂—x`, `Z₃.α₂—y` (re-wire from `SUP.αᵢ(+)` to aux `+` ⇒ Lemma R ✓).

**Obstructions as drawn** (all dissolved by the re-specification below):

1. **Double edges at `Z₂.π` and `Z₃.π`.** DUPSUP.dot's After draws
   `sup2.α₁` *and* `sup3.α₁` into `laz2.π`, and `sup2.α₂` *and* `sup3.α₂`
   into `laz3.π`. Two linearity violations.
2. **The prose's "cross-chains" have no target.** "DUP aux ports connect to
   LAZ and the other LAZ": every LAZ principal is already consumed by the
   forced skeleton, and `D₂.α`/`D₃.α` are left free. `D₂.α—D₃.α` is
   same-polarity aux/aux ⇒ illegal.
3. `S₃.α₁`, `S₃.α₂` are left undetermined by the prose.

**Re-specification (owner-confirmed; closes F-l).** The two new SUPs' aux
ports are not port edges at all: all four are **location pointers** into the
two LAZs — `S₂.α₁→ Z₂`, `S₂.α₂ → Z₃`, `S₃.α₁ → Z₂`, `S₃.α₂ → Z₃` (owner:
"S₃ same as S₂ … allowed because these are LAZ/DUP nodes"; "S₂ and S₃ aux
ports all contain location pointers"). The DUP aux ports are left **free** —
an unforced DUP, exactly as `D₁` was in R6b; the prose's "DUP aux ports
connect to LAZ and the other LAZ, forming cross-chains" is a stale
implementation detail, superseded (owner-confirmed). The LAZ principals
`Z₂.π`, `Z₃.π` therefore carry no port edges — pure location anchors, each
targeted by two pointers. (The E3 candidate completion previously offered —
routing `S₃`'s aux to `D₂.α`/`D₃.α` — is rejected: the aux connections are
pointers, not edges.)

**Final edge list** (6 port edges; `S₂`/`S₃` = new SUPs, `Z₂`/`Z₃` = LAZs,
`D₂`/`D₃` = DUPs; `a`, `b`, `x`, `y` = terminals):

```
 1  S₂.π  — a        re-wire from DUP.α₁(−); possible residual redex
 2  S₃.π  — b        re-wire from DUP.α₂(−); possible residual redex
 3  Z₂.α₁ — D₂.π     E2 (−/−), thunk edge
 4  Z₃.α₁ — D₃.π     E2 (−/−), thunk edge
 5  Z₂.α₂ — x        re-wire from SUP.α₁(+)
 6  Z₃.α₂ — y        re-wire from SUP.α₂(+)

Location-pointers (free in the pure net):
  S₂.α₁ → Z₂   S₂.α₂ → Z₃
  S₃.α₁ → Z₂   S₃.α₂ → Z₃

DUP aux ports (D₂.α₁/α₂, D₃.α₁/α₂): free — the DUPs are not forced.
```

**Check.** Linearity: `S₂` 1/3, `S₃` 1/3, `Z₂` 2/3, `Z₃` 2/3, `D₂` 1/3,
`D₃` 1/3; `a`, `b`, `x`, `y` once each. Legality: edges 3–4 are E2 (same
polarity); edges 1–2 re-wire aux − → principal + (opposite ⇒ Lemma R
always-legal zone); edges 5–6 re-wire aux + → aux + (Lemma R ✓). All edges in
{E1, E2, E3}; no X1 needed; no same-node edge. The obstructions dissolve:
the double edges at `Z₂.π`/`Z₃.π` vanish because the SUP aux connections are
pointers, not edges; the cross-chain clause is superseded; `S₃.α₁`,
`S₃.α₂` are determined (pointers at `Z₂`, `Z₃`). The invariant-break is the
F-n species: two nodes (`S₂.α₁`, `S₃.α₁`) pointing at one LAZ location
(`Z₂`), ditto `Z₃` — justified by the LAZ/DUP nodes being thunk locations.
Step 6 must absorb the four pointers into the two LAZ locations. Residual
redexes: at most edges 1–2 (if `a`/`b` are principal −).

**Status:** ✓ preservation proved for the re-specified reduct.
### R9. (APP/DUP)/LAZ DUP — ✓

- **Match:** redex `{N.π, LAZ.π}` (E1), `N ∈ {APP, DUP}` (negative); lazy-DUP
  thunk `LAZ.α₁—DUP.π`, `LAZ.α₂—x`; N's aux terminals `a`, `b`.
  **Side-condition (pinned per CP-4 ruling, owner ruling 2026-12-24,
  docs/calculus-confluence.md §4):** the thunk DUP's aux ports `DUP.α₁` and
  `DUP.α₂` are **free** (an *unforced* thunk DUP, sn.md §7.1 species (iii)).
  The surgery writes both; the side-condition makes explicit the freeness
  preservation's own linearity check implicitly assumed, and closes the
  surgery-write audit's sole two gaps.
- **Surgery:** consume LAZ. N and DUP survive. New edges `N.π—DUP.α₁` and
  `DUP.α₂—SUB.π` (a fresh bare SUB). Re-wire `x` from `LAZ.α₂` to `DUP.π`.
- **Check:**
  - `N.π—DUP.α₁`: new port-to-port edge; `N.π(−)`, `DUP.α₁(−)`: E2 same ✓.
  - `DUP.α₂—SUB.π`: `−/−`: E2 same ✓.
  - `x`: re-wire `p=LAZ.α₂(+)` aux → `p'=DUP.π(−)` principal, opposite ⇒
    Lemma R ✓.
  - Linearity: `N.π`, `DUP.π`, `DUP.α₁`, `DUP.α₂`, `SUB.π`, `x` each carry
    one edge; `a`, `b` untouched. ✓
- **Note:** the surgery is identical for `N=APP` and `N=DUP` (only N's type
  differs), so one proof covers the family. The thunk's self-referential
  back-edges are position-level (expanded away), so no X1 edge appears.
- **Verdict:** ✓.

### R10. APP/LAZ — ✓

- **Match:** redex `{APP₁.π, LAZ.π}` (E1); operation thunk `LAZ.α₁—APP₂.π`,
  `LAZ.α₂—v`; APP₂'s aux `c` (α₁), and a closing edge/terminal on α₂.
- **Surgery (amended per F-h ruling — the new SUB is NOT bare):** consume
  only the LAZ; **APP₁ survives**. APP₂ re-wired: `π—v`. New edges:
  `APP₂.α₂—SUB.π`; `SUB.α₁—APP₁.π`; and SUB.α₂ holds a **position pointer
  back to the SUB node** (not a port edge). APP₂.α₁—`c` and APP₁'s auxes
  `a`, `b` untouched.
- **Check:**
  - `APP₂.π—v`: re-wire `p=LAZ.α₂(+)` aux → `p'=APP₂.π(−)` principal,
    opposite ⇒ Lemma R ✓. (APP₂.π's old edge —LAZ.α₁ is consumed.)
  - `APP₂.α₂—SUB.π`: `−/−`: E2 same ✓. (APP₂.α₂'s old edge is consumed.)
  - `SUB.α₁—APP₁.π`: SUB.α₁(−) — APP₁.π(−): E2 same polarity ✓. (APP₁.π's
    old edge —LAZ.π is consumed; the redex partner LAZ is consumed.)
  - `SUB.α₂`: position pointer back to SUB — free in the pure net (the
    F-b/F-n species: a node-level reference the port graph cannot express;
    a same-node port edge would be illegal, so pointer is the only option).
  - Linearity ✓. SUB: π, α₁ edged, α₂ pointer-only. APP₁: π, `a`, `b`.
- **Future behaviour (owner-given):** when `APP₂—v` reduces, the resulting
  positive value is placed in the location holding the SUB term; the
  deferred redex the SUB pointed to — APP₁ and the value — is then queued
  to reduce (the SUB/(LAM/SUP) territory, R11).
- **Flag F-h — RESOLVED (owner-confirmed):** the drawn `SUB—APP₁.π` edge is
  **real** (the new SUB is not bare; APP₁ rides SUB.α₁); the SUB self-loop
  is a **position pointer back to the SUB node** (SUB.α₂), not a same-node
  edge. The deferred pair is not stored as payload: the pure net carries
  the real edges plus one location pointer; the pair forms when the value
  arrives. The formal net stays payload-free (formal-net §1/§6 untouched).
- **Verdict:** ✓ for the graph surgery.

### R11. SUB/(LAM/SUP) — ✓

- **Match:** redex `{SUB.π, x}` where `x` is the positive partner (E1 ⇒ `x`
  is + principal: LAM.π / SUP.π / LAZ.π). **Restricted to E1 per the CP-1
  ruling (owner ruling 2026-12-24, docs/calculus-confluence.md §4): the E0
  branch (`x` = ERA) is DELETED — R2 remains the sole SUB/ERA rule** (the E0
  branch matched R2's edge with non-joinable reducts). SUB aux `a` (α₁, −).
  There is **no `b`** (owner-confirmed, F-i): the matched SUB carries no α₂
  terminal.
- **Surgery:** consume SUB; splice `a—x`.
- **Check:** case analysis on kinds:
  - `a` − principal, `x` + principal: E1 opposite ✓.
  - `a` + aux, `x` + principal: E2 same ✓.
  All legal. Linearity ✓.
- **Flags:** F-i — **RESOLVED (owner-confirmed): there is no `b`.** The
  question of `b`'s fate was moot; SUBPOS.dot's `b` (absent from the After,
  with a same-node self-loop artifact in the Before) is an artifact.
- **Verdict:** ✓.

## 3. Summary

| Rule | Verdict | Reason |
|------|---------|--------|
| R0 ERA–ERA | ✓ | no new edges |
| R1 ERA/(APP\|LAM\|DUP\|SUP) | ✓ | Lemma E; family uniform (F-a confirmed) |
| R2 SUB/ERA | ✓ | Lemma E (F-b resolved; prose normative) |
| R3 ERA/LAZ DUP | ✓ | re-specified per F-c/d/e; two location pointers; ERA→DUP aux E0 |
| R4 ERA/LAZ APP | ✓ | Lemma E (F-f resolved: position-level artifact) |
| R5 APP/LAM | ✓ | Lemma W ×2 |
| R6a APP/SUP (x=ERA) | ✓ | Lemma R (F-g: prose confirmed stale) |
| R6b APP/SUP (general) | ✓ | re-specified per F-j; location pointers (F-n); non-ERA side-condition (CP-3 ruling) |
| R7 DUP/LAM | ✓ | re-specified per F-k; Copy Lemma proved; Q1–Q5 ruled |
| R8 DUP/SUP | ✓ | re-specified per F-l; location pointers; DUP aux free |
| R9 (APP/DUP)/LAZ DUP | ✓ | E2 ×2 + Lemma R; free-aux side-condition (CP-4 ruling) |
| R10 APP/LAZ | ✓ | Lemma R + E2 ×2 (F-h: SUB not bare; α₂ pointer) |
| R11 SUB/(LAM/SUP) | ✓ | case analysis (F-i: no `b`); E1-only (CP-1 ruling — E0 branch deleted) |

**Preservation is proved for R0, R1, R2, R3, R4, R5, R6a, R6b, R7, R8, R9,
R10, R11** (thirteen rules plus the R1 family). Nothing is blocked; nothing
is conditional — Step 2's rule-by-rule analysis is complete.

## 4. Findings and adjudication items

- **F-a** (R1): **RESOLVED (owner-confirmed).** Uniform `a→ERA₁, b→ERA₂`
  routing for ERA/APP, ERA/DUP, ERA/SUP as for ERA/LAM (only ERA/LAM is
  diagrammed).
- **F-b** (R2): **RESOLVED (owner-confirmed).** Prose is normative. `b` is
  an unspecified network (possibly empty) that eventually carries a
  location pointer back to the SUB node; after the interaction the SUB node
  is replaced with an ERA value. The dot's chained circle = that pointer;
  the same-node edge is an artifact; the SUB→ERA replacement is a Step 6
  (extended-system) detail.
- **F-c** (R3): **RESOLVED.** The Before's two attachments at `LAZ.π` are two
  location pointers (`ERA→LAZ`, `a→LAZ`), not a linearity violation — a
  LAZ/DUP thunk tolerates two location pointers. Well-formed pure-net state.
- **F-d** (R3): **RESOLVED.** Nondeterministic — ERA lands on either DUP aux
  port; preservation holds for both by Lemma E (E0 legal on any port).
- **F-e** (R3): **RESOLVED.** The branching clauses are future queued
  interactions (other rules), excluded from R3 proper. R3 is the relocation
  step only.
- **F-f** (R4): **RESOLVED (owner-confirmed).** The third circle on
  `APP₂.α₂` in ERALAZOP.dot's After is a position-level artifact — the
  updated target of the thunk's closing back-pointer (LAZ cell → ERA cell),
  not a formal edge. The pure-net After is the R4 surgery as proved; Step 4
  need not revisit.
- **F-g** (R6a): **RESOLVED (owner-confirmed).** "SUP aux port carries ERA"
  is stale; the surgery is consume-SUP-and-ERA, re-wire `y` to `APP.π`.
- **F-h** (R10): **RESOLVED (owner-confirmed).** The drawn `SUB—APP₁.π`
  edge is real: the new SUB is not bare — APP₁.π rides SUB.α₁ (E2 −/−),
  APP₁ survives with its auxes; the SUB self-loop is a position pointer back
  to the SUB node, riding SUB.α₂ (free in the pure net, F-b/F-n species).
  No payload storage: the deferred pair (APP₁, the arriving value) forms
  when `APP₂—v` reduces and parks the positive value in the SUB's location;
  it then queues to reduce (SUB/(LAM/SUP), R11 territory). Step 6 must
  absorb the single position pointer `SUB.α₂ → SUB`.
- **F-i** (R11): **RESOLVED (owner-confirmed): there is no `b`.** The
  matched SUB carries no α₂ terminal; SUBPOS.dot's `b` and self-loop are
  artifacts. No freeing/routing/erasure question arises.
- **F-j** (R6b): **RESOLVED (owner-confirmed).** Three LAZ nodes: `Z₁`,
  `Z₂` each paired with its own thunk APP; `Z₃` the LAZ half of the shared
  LAZy DUP. The thunk APPs' `α₁` ports are location pointers at `Z₃` (two
  nodes, one location), their `α₂` back-pointers go to their own LAZs
  (`Z₁`/`Z₂`); none are edges; `a` rides `Z₃.α₂`. Final 9-edge list and
  check in the R6b section above. Yielded finding F-n.
- **F-n** (R6b, global): the thunk-APP aux ports carry **location pointers**,
  not port edges. `A₁.α₁→ Z₃` and `A₂.α₁ → Z₃`: two nodes pointing at one
  LAZ location (the shared LAZy-DUP's LAZ) — exactly the pure-net
  invariant-break, same species as SUB's ("two nodes point to a single
  location"). `Aᵢ.α₂` are back-pointers at each APP's own LAZ (`Z₁`/`Z₂`) —
  also node-level references the port graph cannot express. Preservation is
  unaffected (all four ports stay free in the pure net; no legal port-edge
  configuration exists — `Z₃.π` cannot take both `Aᵢ.α₁` edges by linearity,
  and `Zᵢ`'s other ports are occupied or polarity-blocked), but the Step 6
  expansion map must absorb all four pointers.
- **F-k** (R7): **RESOLVED (owner-confirmed, Q1–Q5 ruled 2026-12-23;
  a.aux—`b`-link detail settled as location pointers).**
  Copy Lemma proved (clone part) with the copy-order constraint (`b`'s tree
  copied before `a`). Q1: dot order — `b`@α₁(−), `a`@α₂(+); `a` positive
  principal-rooted, `b` negative (bare SUB, DUP/tree of DUPs, or ERA); the
  old "b cannot land on a principal port" note inverted. Q2: the prose's SUP
  sentences stale. Q3: candidate (A) wiring; `q` = arbitrary positive-rooted
  network riding `Z.α₂`; the LAZy DUP is inserted at the outside node's
  location. Q4: two new LAMs — `x`→copy side, `y`→source side, same port
  indices. Q5: one LAZy DUP per outside node; implementation routes the two
  references through the DUP's aux ports (Step 6 absorbs). Final 8-edge list
  and check in the R7 section above. Global instruction recorded: graph =
  source of truth, prose = guide.
- **F-l** (R8): **RESOLVED (owner-confirmed).** All four aux ports of the
  two new SUPs are location pointers into the two LAZs (`Sᵢ.α₁→ Z₂`,
  `Sᵢ.α₂ → Z₃`); the DUP aux ports are left free (unforced DUPs, as `D₁`
  was in R6b); the prose's cross-chain clause is a stale implementation
  detail, superseded. Final 6-edge list and check in the R8 section above.
  The E3 candidate completion was rejected (the aux connections are
  pointers, not edges). Same invariant-break species as F-n (two nodes →
  one LAZ location).
- **F-m** (global): Lemma R's two "never legal" zones (re-wire onto a
  same-polarity principal, or onto an opposite-polarity aux) are the single
  recurring source of obstruction. Any future rule must keep its re-wirings
  in the two always-legal zones, or carry an explicit side condition on the
  terminal's kind.
- **Step-4 ruling write-ins (owner rulings 2026-12-24; docs/calculus-
  confluence.md §4):** three rulings landed in the final edge lists above —
  **CP-1**: R11 restricted to E1, the E0 branch (`x` = ERA) deleted (R2 is
  the sole SUB/ERA rule); **CP-3**: R6b's non-ERA side-condition pinned
  (`SUP.α₁`, `SUP.α₂` not ERA); **CP-4**: R9's free-aux side-condition
  pinned (`DUP.α₁`, `DUP.α₂` free — the unforced-thunk DUP of sn.md §7.1
  species (iii)). CP-2 (the aux-swap ≅ reading) is a formal-net §7
  amendment, not a rule change. Mirror obligation (td-check §7 discipline):
  landed in td_check.py (R11's ERA instances removed) and cp_check.py
  (baseline re-pinned); embed_check.py audited — no-op (its R11 instance is
  already E1-shaped, R6b's terminals non-ERA, R9 term-level); sn.md §7.1's
  debt-species list unchanged (side-conditions only narrow matches).

## 5. Notes carried forward

- **Step 3 (SN):** size is not monotone — R6b/R7/R8 grow the net (thunk/copy
  creation), R1/R2/R3 are node-neutral, R9/R10 are node-neutral-or-shrinking.
  Any termination measure must account for growth, as docs/calculus-validity-
  proof.md §3 warns.
- **Step 4 (CR):** all proved rules
  (R0, R1, R2, R3, R4, R5, R6a, R6b, R7, R8, R9, R10, R11) can
  enter the critical-pair analysis; no conditional rule remains.
- **Step 6 (simulation):** F-f resolved (position-level, no formal
  edge, nothing to absorb); F-h resolved (the pure net carries the real
  `SUB.α₁—APP₁.π` edge; the expansion map must absorb R10's one position
  pointer `SUB.α₂ → SUB`); F-n's location pointers (both `Aᵢ.α₁` at the
  shared `Z₃` — two nodes, one location — and both `Aᵢ.α₂` back at their own
  LAZs `Z₁`/`Z₂`), R8's four SUP-aux pointers (two per LAZ location,
  `Z₂`/`Z₃`), R3's two location pointers (`ERA→LAZ`, `a→LAZ`), R7's two
  source/copy pointers at each outside-node thunk (`a→Z₁`, `a*→Z₁` in the
  dot instance; implementation-routed via the DUP's aux ports), R7's
  interior closure pointers (`a.aux→b`, `a*.aux→b*` — settled as location
  pointers, not port edges), and R10's
  self-pointer (`SUB.α₂ → SUB`) must all
  be expanded into the pure net.
  **DISCHARGED (Step 6, this session):** every item of this list is
discharged in docs/calculus-extended.md §2 (Lemma 6.1 + the discharge
  table — each pointer's unfolding at the absorption site, the extended
  step it licenses, and the k value), and the simulation obligation
  (formal-net §6) is proved as Lemma 6.2 (calculus-extended.md §3). The
  list is unchanged; no edge list here changed.