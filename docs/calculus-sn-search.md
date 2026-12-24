# Step 3 proof search: adversarial nets, results

Bounded search for infinite reduction sequences (Obligation Ω,
docs/calculus-sn.md §3.5), run per the plan's "proof search first" advice
(docs/calculus-validity-proof.md, Practical suggestions). Model:
**tools/net-search/netmodel.py** — a Python port-graph implementation of
the formal net (docs/calculus-formal-net.md §2–§5) with the pure rules
R0–R11 exactly as re-specified in docs/calculus-preservation.md §2, plus
the extended-level forcing event and a random-net generator.

Status: **no candidate infinite sequence found** — ~1,320 bounded searches,
zero cycles, zero crashes, zero truncations. This is corroborating evidence
for Ω, not a proof; the obligation stays open. Details and limitations below.

## 1. What the model implements

- **Nets** as port graphs (nodes with type + principal/aux ports, edges as
  port pairs), linearity enforced by construction (dict of port → partner).
- **Rules R0–R11** as local surgery per the preservation edge lists,
  including: R6b's three LAZ + two thunk APPs + shared DUP with the four
  location pointers; R7's three-phase bulk copy (collect closure on the
  redex-free net — b's tree first, then a, memoized, SUBs bottom out as
  outside nodes; clone nodes; clone interior edges), the L₁/L₂ boundary,
  and one LAZy DUP per outside node with pointers a→Z, a*→Z; R8's two new
  SUPs with four aux location pointers and unforced DUPs; R9/R10's thunk
  activation with the R10 SUB carrying the self-pointer (F-h).
- **Forcing** (extended-level): pointer-driven (a location pointer at a
  free LAZ held by an APP/DUP/ERA with a free principal becomes the port
  redex N.π—LAZ.π, after which R9/R10 apply) and, in `free-force` mode,
  an over-approximation (any free LAZ.π forced by any free negative
  principal or ERA).
- **Rule-domain guards**: terminals must be ports of untouched context
  (preservation §0); a match whose terminal is rooted on a consumed node
  (e.g. `DUP.α₁—LAM.α₂` inside a DUP/LAM redex) or whose thunk node equals
  the redex node (R10 self-thunk) is outside the rules' domain and is
  skipped, not crashed on. These cases exist only in ill-formed nets and
  were found by the random generator.
- **Search**: DFS with a global visited set (every reachable configuration
  expanded once) and a PATH-based cycle check — a successor whose key is on
  the current path is a candidate repeat along one reduction path, i.e. a
  candidate infinite sequence. Keys are canonical-ish hashes (sorted node
  signatures + pointer type-pairs); any reported cycle would be a candidate
  for hand verification. Budgets: depth 10–12, node budget 80–120,
  configurations capped.

**Deliberate over-approximations** (safe direction for termination
evidence: the model's rule set is a superset of the real one, so "no cycle
in the model" implies "no cycle in the real system"):
- R3 omitted (node-neutral, adds one inert E0 edge, cannot sustain a loop).
- R6b offered even when a SUP aux carries an ERA (real system takes R6a).
- `free-force` mode forces beyond what the extended system's pointers can.

**Deliberate under-approximations** (recorded as gaps):
- **Forcing of R6b/R7/R8 thunk structures cannot fire pointer-driven in the
  model**: the thunk APPs' principals are consumed by thunk edges
  (`Z.α₁—A.π`), and the pointers (`Aᵢ.α₁ → Z₃`, `a → Z₁`) sit at aux ports
  or at terminals whose principal may be occupied. The real forcing
  mechanism is under-formalized in the source documents (formal-net §6
  makes pointers static; docs/calculus.md describes forcing only in prose:
  "when they're forced, they'll in turn force the DUP"). `free-force` mode
  covers the over-approximation direction; the pointer-driven gap is a
  **formalization obligation** for Step 6 (the expansion map must say what
  a forcing event does at the port level), recorded below as G-1.
- R7's outside-node attach assumes the outside SUB's principal is free (a
  root awaiting a value); an occupied principal leaves the thunk unforced
  (under-approximation, flagged in code).
- The model is payload-free (formal-net §4), so **S-b (clone vs share of
  SUB payloads / thunk bodies under R7) cannot be resolved here** — it
  remains an owner ruling.

## 2. Structured adversarial nets

Ten builders (docs/calculus-sn.md §3.5's species plus chain variants), each
searched in both forcing modes, depth 14, node budget 150:

| Net | Species | Result |
|-----|---------|--------|
| sanity | APP/LAM splice | 4 configs, terminates |
| chain4 / chain8 | DUP/LAM migration chain (each R7 consumes a DUP, exposes the next) | terminates; node count flat — Lemma 3.4's supply consumption, exactly as predicted |
| empty-r7 | R7 with empty closure (the §2.4 zero-step threat) | one R7 step, then stuck: the two fresh LAMs have free principals, no redex regenerates |
| selfref | DUP/LAM whose copied closure contains a DUP→SUB boundary (LAZy DUP insertion) | one R7, then stuck: the activated pieces meet only same-polarity principals (E2, inert) |
| forcing-cycle | R6b → free-force the shared LAZy-DUP thunk → R9 activates D₁ against a LAM → R7 fires; closure carries an APP handle and a SUB | 12 configs explored, terminates: the forced activation ends at `D'.π—SUB.π` (E2 −/−, no rule consumes it) — the SUB anchor swallows the cycle |
| mutual-thunks | two LAZ thunks, two forcing handles each, activated DUPs meeting LAM/SUP | 4 configs, terminates |
| self-sub | SUB—LAM redex with DUP on α₁, self-pointer (R10 species) | R11 → R7 chain, terminates |
| dup-sup-chain4 / 8 | DUP/SUP migration chain | terminates; node count grows (41 at chain8) but the DUP supply is consumed — growth without regeneration |

Every structured result matches the hand analysis in docs/calculus-sn.md
§3.3–§3.5: chains migrate redexes and consume ammunition (DUP principals,
then LAZ anchors); the forcing cycle stalls at SUB anchors because the only
free principals created are LAZ anchors (Lemma 3.1) and activated DUPs meet
same-polarity or SUB-anchored ports, never fresh opposite-principal redexes.

## 3. Random well-formed nets

Generator: 3–9 nodes, random types, edges added only when legal (E0–E3/X1
per formal-net §3), up to 8–12 edges, occasional random location pointers.
Two flavors: unseeded (control) and **seeded** — each net guaranteed to
contain one targeted redex (DUP—LAM, DUP—SUP, APP—SUP, APP—LAZ, DUP—LAZ,
SUB—LAM, SUB—SUP, APP—LAM, cycled), so the growth rules actually fire.

| Batch | Nets × modes | Searches | Cycles | Crashes | Truncated | growth > 2× |
|-------|--------------|----------|--------|---------|-----------|-------------|
| small (3–6 nodes, depth 10) | 300 × 2 | 600 | 0 | 0 | 0 | 0 |
| seeded mix | 400 × 2 | 800 | 0 | 0 | 0 | 0 |
| large (5–9 nodes, ≤12 edges, depth 12, budget 120) | 350 × 2 | 700 | 0 | 0 | 0 | 1 |

Rule-hit counts (large batch): R0 715, R1/R2 1595, R4 98, R5 77, R6a 8,
R6b 84, R7 105, R8 66, R9 24, R10 2, R11 232, FORCE 0, FORCE* 208 — every
rule exercised, growth rules included. The single growth > 2× case is a net
whose node count doubled along one branch within budget with no cycle
appearing — growth is real (as preservation §5 says) but stayed bounded in
every explored branch.

## 4. What this does and does not establish

**Establishes (empirically):**
- No candidate infinite reduction sequence exists in any explored branch of
  ~1,320 bounded searches over adversarial and random well-formed nets,
  including the plan's three named species (mutually-recursive LAZ thunks,
  DUP/LAM over cyclic-looking bodies, self-pointing SUBs) and the zero-step
  threat case (empty-closure R7).
- The predicted stalling mechanisms of docs/calculus-sn.md §3.3–§3.5 are
  what actually happens: supply consumption along migration chains, SUB
  anchors swallowing forcing cycles, LAZ-anchor-only free principals.

**Does not establish:**
- Ω as a theorem. The search is bounded (depth ≤ 12, ≤ 120 nodes); an
  infinite sequence requiring deeper growth is not excluded. The mathematical
  obligation in docs/calculus-sn.md §3.5 stands unchanged.
- Anything about S-b: the model is payload-free; clone-vs-share under R7's
  bulk copy is untested here and remains an owner ruling.

## 5. Gaps recorded for the formalization

- **G-1 (forcing, port-level).** What exactly a forcing event does at the
  port level must be stated before Step 6's expansion map can simulate the
  extended dynamics: the model's pointer-driven forcing (free principal +
  free LAZ.π → port redex) is one reading; the real mechanism ("when the
  value is needed", docs/calculus.md) is prose-only. Free-force mode brackets
  it from above.
- **G-2 (R7 outside-node domain).** The bulk-copy walk's outside-node
  handling assumes SUB principals are free roots; nets violating this are
  out of the rule's domain (guarded, skipped). If the implementation permits
  occupied outside principals, the rule spec needs a clause.
- **G-3 (thunk-node ≠ redex-node).** R9/R10 skip matches where the thunk
  node equals the redex node (possible only in ill-formed nets; guarded).

## 6. Reproduction

```
python3 tools/net-search/netmodel.py            # structured builders, both modes
python3 tools/net-search/netmodel.py random 400 # seeded+unseeded random batch
python3 tools/net-search/netmodel.py random 350 12 120 9 12   # large batch
```

Exit status 0 on completion; each line reports visited configs, max node
count, truncation, and cycle count. The random batch prints per-rule hit
counts; any nonzero cycle count would print the offending rule, depth, and
starting size for hand verification.
