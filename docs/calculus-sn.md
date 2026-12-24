# Step 3: Strong Normalization — Route A (embedding into a known SN system)

Step 3 of the validity proof plan (docs/calculus-validity-proof.md): show that
no infinite reduction sequences exist over well-formed nets (theorem 2 of the
plan), via **Route A** — embedding the reduction dynamics into a known SN
system — rather than the explicit-measure Route B.

This document: fixes the theorem precisely (§0), proves the extended-to-pure
reduction in full (§1, Stage I), sets up the pure-system translation rule by
rule (§2, Stage II), and isolates the one claim the whole route turns on —
the **Ω-blockade**: no net in this calculus can regenerate a self-application
loop despite the duplication rules (§3, Stage III). Findings needing an owner
ruling are marked **S-x**. Status (2026-12-24): S-a RESOLVED (option b);
S-b RESOLVED (option 3, stopgap kept, revisit after formalization);
S-c DEMOTED by S-a (parked); S-d RESOLVED (formation = bookkeeping, k = 0).
All four adjudication items now closed — see §5.

**§7 (added after the 2027-01-04 TD completion) carries the route-(b) main
line:** the ground/closedness side-condition fixed (Lemma 7.1, the
debt-aware groundness class), Theorem 3-P restated for ground/typable nets,
and the typed SN(Σ) citation. §0–§3 are retained as support and record.

Sources of truth: docs/calculus-formal-net.md (the formal object, §1–§9),
docs/calculus-preservation.md (the rule specifications R0–R11 as finally
adjudicated, their edge lists, and the Step 6 pointer-absorption notes),
docs/calculus-validity-proof.md (the plan; its §3 warns that size is not
monotone and that SUB/LAZ need a finiteness argument). Where this document
chooses between alternatives, the choice is marked **[decision]**.

## 0. The theorem, the route, and the logical shape

### 0.1 What must be proved

- **Theorem 3-P (SN, pure system).** There is no infinite sequence
  N₀ → N₁ → N₂ → … of well-formed nets (⊢ Nᵢ, formal-net §4) with every step
  an instance of the pure rules R0–R11 exactly as re-specified in
  docs/calculus-preservation.md §2.
- **Theorem 3-E (SN, extended system).** The same for the extended system
  (formal-net §6: SUB payloads, LAZ deferred forms, location pointers,
  forcing events).

Theorem 3-E follows from Theorem 3-P plus the Stage I lemmas (§1); the
document's obligations are Theorem 3-P and Stage I.

**Scope note.** Theorem 3-P is stated for *arbitrary* well-formed nets —
untyped, ungrounded, open. §3 shows this is exactly where the route must
fight: the classical SN citations are either duplication-free or typed, and
this calculus is untyped and duplicating (R7 bulk-copies; R6b/R8 create DUP
thunks). Whether 3-P holds as stated, or must be restricted to the
ground/typable nets that Step 5's characterization already anticipates, is
adjudication item **S-a**. **SUPERSEDED by the ruling (2026-12-24):** the
arbitrary-net statement is no longer claimed; the operative statement is the
§7 restatement (ground/typable nets). §0.1 is kept for the record.

### 0.2 Shape of an embedding proof

Route A requires three components:

- **(T1) Translation.** A map T from well-formed nets into the objects of a
  target system Σ, total on all well-formed nets.
- **(T2) Simulation.** N → N′ implies T(N) →⁺_Σ T(N′): *at least one* target
  step per net step. The non-emptiness is the load-bearing clause — §2.4
  shows exactly which rules threaten it.
- **(T3) SN(Σ).** Every Σ-reduction sequence from T(N₀) is finite.

Then an infinite net sequence would map (T total, T2 non-empty) to an
infinite Σ-sequence, contradicting (T3). Note the direction: the simulation
need not be faithful in reverse, and the image of T need not be all of Σ —
only that *no net escapes to infinity inside the image*. That restriction is
the Ω-blockade (§3).

### 0.3 Why this is not a straight citation

- |N| is not monotone (formal-net §5; preservation §5): the growth rules are
  R6b (+5 nodes), R7 (+2 + |S|, S the copied closure), R8 (+4). No size
  measure exists, as the plan warns.
- The classical SN results available are (i) **duplication-free** systems
  (MLL-style cut-elimination; the interaction-combinator core) and (ii)
  **typed** systems (typed λ / System T, where Girard-style reducibility
  gives SN). The calculus at hand is untyped *and* duplicating.
- Any target Σ that simulates R7 must itself duplicate. An untyped
  duplicating system is not SN in general (Ω loops), so (T3) cannot be cited
  wholesale for any Σ that faithfully simulates the growth rules. Either
  (a) SN(Σ) is proved *for the image of T* — an image restriction, which is
  exactly the Ω-blockade — or (b) the domain is restricted to typable nets,
  where a typed Σ applies (S-a).
- **[decision]** This document takes route (a) as the architecture and
  executes it: Stage II (§2) translates every rule and shows the simulation
  has the required shape; Stage III (§3) proves as much of the image
  restriction as goes through and states the remaining closure obligation
  precisely. Route (b) is preserved as a fallback whose cost (a net typing
  discipline does not yet exist in the formal object) is recorded under S-a.

  **UPDATE (2026-12-24, S-a adjudication):** owner ruled **option (b)**.
  Route (b) is now the main line: Theorem 3-P is restated for ground/typable
  nets only, and SN is inherited from a typed Σ (System T / Girard-style
  reducibility) instead of the Ω image-restriction. Route (a)'s machinery
  (Stages I–III, Lemmas 1.1–1.2, 3.1–3.3) is retained as support: Stage I is
  scope-independent, and the supply accounting is the type-free shadow of
  what typing will charge formally. Ω, S-c, and T-1 are demoted off the
  critical path (kept for the record; Ω only matters if route (a) is ever
  revived). See §5, S-a.

## 1. Stage I: the extended system inherits SN

### 1.1 What Stage I must absorb

The expansion map E (formal-net §6) removes every deferred structure: SUB
payloads, LAZ deferred forms, and the location pointers that carry them.
Preservation §5 lists the pointers the Step 6 absorption must handle:

- R2: the `b` location pointer back to the SUB node (F-b species).
- R3: two pointers (`ERA→LAZ`, `a→LAZ`) at one LAZ location (F-c species).
- R6b: four pointers — `Aᵢ.α₁ → Z₃` (two nodes, one location) and
  `Aᵢ.α₂ → Zᵢ` (F-n species).
- R7: source/copy pointers `a → Z₁`, `a* → Z₁` per outside node, and the
  interior closure pointers `a.aux → b`, `a*.aux → b*` (settled as location
  pointers, F-c/F-n species).
- R8: four SUP-aux pointers into the two LAZ locations (F-n species).
- R10: the SUB self-pointer `SUB.α₂ → SUB` (F-h).

Each is absorbed by expanding the pointed-at location into the pure net;
the obligations are listed, not discharged, here (Step 6 work).

### 1.2 Deferred structures: pairs, thunks, forcing

- A **deferred pair** is a SUB node carrying a (term₁, term₂) payload in the
  extended system, awaiting its positive value. It *fires* when the value
  arrives: the pair queues, and SUB/(LAM/SUP) (R11) consumes the SUB node.
- A **thunk** is a LAZ node plus its deferred form (a DUP, or an APP chain
  looping back — docs/calculus.md, LAZ Structure and Semantics). *Forcing*
  is the extended-level event that converts a location pointer at the thunk
  into a port redex `N.π — LAZ.π` (N ∈ {APP, DUP} or an ERA), after which
  R9/R10 (or R3/R4 under an ERA) consumes the LAZ.
- The **thunk DAG** has thunk locations as nodes, with an edge Z → Z′ iff
  forcing Z's redex depends on a value produced through Z′. The acyclicity
  of thunk structures is granted by formal-net §6 ("thunk structures are
  acyclic") and docs/calculus.md; §3.5 is where that grant gets cashed.

### 1.3 Lemma 1.1 (firing finiteness)

**Claim.** In any reduction sequence of the extended system, each deferred
pair fires at most once, and each thunk is forced at most once.

*Proof.* (a) Firing consumes the SUB node (R11's surgery consumes SUB;
preservation R11). A deferred pair is attached to exactly one SUB node, and
no rule re-creates a consumed SUB: the only SUB-creating rules are R9/R10,
and they create *fresh* nodes (fresh identities; no rule re-attaches an old
SUB). Hence each pair fires at most once — once per SUB node ever created.

(b) Forcing consumes the LAZ node (R9/R10 consume LAZ.π; R3/R4 consume it
under ERA). LAZ nodes are created only by the growth rules (R6b, R7, R8),
each creation site listed in §2.3; each LAZ node is forced at most once,
being consumed at the first forcing.

(c) R7's bulk copy is the only rule that duplicates deferred structure
alongside the port graph. Two readings (adjudication item **S-b**): the copy
*clones* each encountered SUB payload / thunk body (the clone is a fresh
node, and (a)/(b) apply to it verbatim), or the copy *shares* it (the clone
points at the original's payload node; the pair/thunk then lives on one
unique node and fires/forces at most once globally). **Both readings give
the lemma**; they differ only in counts (clone: |outside nodes| fresh
pairs/thunks; share: none), which matters for §3's accounting, not here.

(End of lemma, robust to S-b.) ∎

### 1.4 Lemma 1.2 (inheritance)

**Claim.** Given (i) the simulation obligation (formal-net §6: every
extended step M → M′ has E(N̂) = M, N̂ ⇒ᵏ N̂′, E(N̂′) = M′ for some k ≥ 0),
and (ii) Lemma 1.1, then SN(pure) implies SN(extended).

*Proof.* Suppose M₀ → M₁ → M₂ → … is an infinite extended sequence. Classify
each step by its k: steps with k ≥ 1 *project* to a non-empty block of pure
steps; steps with k = 0 are internal extended events — pointer bookkeeping,
payload updates, pair formation, thunk forcing — each attached to some
deferred-object instance.

Case 1: infinitely many steps project to non-empty pure blocks. Then the
projections concatenate to an infinite pure reduction sequence,
contradicting SN(pure).

Case 2: only finitely many steps project non-empty. Then cofinitely many
steps are k = 0 events. The deferred-object instances in existence at any
moment number at most |M| (finite), and by Lemma 1.1 each instance fires or
is forced at most once over the whole sequence — but new instances can only
be created by growth rules (R6b/R7/R8) or by R9/R10 (fresh SUBs), which are
pure rules and therefore project non-empty. Since only finitely many
non-projecting... only finitely many growth/R9/R10 events occur (Case 2),
only finitely many object instances ever exist, so only finitely many k = 0
events occur — contradicting cofinitely many. Both cases are impossible;
the extended sequence is finite. ∎

**Refinement (S-d ruling, 2026-12-24).** The "new instances" sentence can be
stated exactly, per the preservation rule inventory: the growth rules
(R6b/R7/R8) create **thunk (LAZ) instances only — never SUBs** (Lemma 3.1:
the only free principals they create are LAZ principals). Of the SUB-creating
rules, **R9 creates only a bare SUB** (a hole with no pair; its consumption is
the pure step R11, so it contributes **no k = 0 formation event**), while
**R10 alone creates a pair-receiving (deferred-redex) SUB** (F-h: SUB.α₁—APP₁.π
plus an α₂ self-pointer; "the pair forms when the value arrives"). Hence the
k = 0 *pair-formation* events are injected only by R10 firings — pure steps,
finite in Case 2 — and each R10 SUB forms its pair at most once, before its
single R11 firing (Lemma 1.1(a)). The k = 0 *forcing* events are injected only
by the growth rules' thunk creations, likewise finite in Case 2, each thunk
forced at most once (Lemma 1.1(b)). This discharges the formation-counting
question S-d raised: pair formation is bookkeeping (k = 0), and its finiteness
closes on the pure-step origin of every instance.

### 1.5 Stage I status

Lemma 1.1: **proved**, robust to S-b. Lemma 1.2: **proved conditional on
obligation (i)** — the per-pointer simulation, whose absorption list is
handed to Step 6 (preservation §5, unchanged). Stage I is architecturally
complete: *once Step 6's absorption list is discharged and the pure system
is SN, the extended system is SN.*

**UPDATE (Step 6, this session): obligation (i) is DISCHARGED** — the
absorption list (preservation §5) is discharged item-by-item and the
simulation obligation (formal-net §6) is proved as Lemma 6.2 in
docs/calculus-extended.md §2–§3; Lemma 1.2 is therefore **unconditional**.
Stage I is closed; Theorem 3-E (extended SN) is proved in
docs/calculus-extended.md §4.

## 2. Stage II: translating the pure rules

### 2.1 Choice of target

Candidates considered:

| Target | SN? | Simulates R7 (bulk copy)? | Verdict |
|--------|-----|---------------------------|---------|
| Untyped λ (β) | **No** (Ω) | needs duplication in Σ | rejected: (T3) fails |
| Interaction-combinator core, duplication-free | yes (citation scoped, **S-c**) | no duplication in Σ | core only |
| Typed λ / System T | yes (Girard-style) | needs net typing first | fallback (S-a route (b)); no net typing exists yet |
| Untyped λ with sharing (let/CBNS) | **No** (Ω) | yes, via duplication | rejected as (T3); useful as (T2) shape |

**[decision]** Stage II proceeds in two parts:

- **(α) Core rules** — R0, R1, R2, R3, R4, R5, R6a, R9, R10, R11 — are
  simulated by structural/cut-elimination steps in the duplication-free
  fragment. Their simulation is node-non-increasing and duplication-free, so
  their SN is inherited from the duplication-free citation, scoped per S-c.
- **(β) Growth rules** — R6b, R7, R8 — and the forcing dynamics are handled
  by the supply accounting of §3. This is the plan's own finiteness
  argument ("either way, SUB/LAZ deferred redexes need the finiteness
  argument", validity-proof §3), scoped to the three growth rules and the
  thunk-activation cycle they feed.

### 2.2 Core simulation (per rule)

The term-level counterpart (T2 shape): a ground net rooted at a positive
node reads as a λ-term with explicit sharing — LAM as an abstraction (the
α₁(−) terminal is the binder side, the α₂(+) terminal the body side), APP as
an elimination site (α₁(+) the operator side, α₂(−) the argument side),
SUB as a hole awaiting a value, LAZ as a delayed let, SUP as a
two-armed distribution, ERA as erasure, DUP as a sharing site. The exact
definition of T is obligation **T-1** (below); the per-rule simulation
shapes are:

| Rule | Target action | β-content | Status |
|------|---------------|-----------|--------|
| R0 ERA–ERA | erasure of an axiom link | none | ✓ shape |
| R1 ERA/X | erasure propagation to both aux terminals | none | ✓ shape |
| R2 SUB/ERA | erasure at a hole | none | ✓ shape |
| R3 ERA/LAZ DUP | relocation only (pointer → port edge); preservation: "not a redex-consuming reduction" | none | ✓ inert |
| R4 ERA/LAZ APP | thunk erasure | none | ✓ shape |
| R5 APP/LAM | the cut-elimination proper: double splice a—x, b—y = a *linear* substitution of both ports (the term-level counterpart is a let with two bindings — the sharing-λ shape, not plain β) | full | ✓ shape |
| R6a APP/SUP (x=ERA) | cut with erasure on one arm; y rewires to APP.π | partial | ✓ shape |
| R9 (APP/DUP)/LAZ DUP | thunk activation bookkeeping: LAZ consumed, DUP re-attached; structural, no growth | none | ✓ inert-ish |
| R10 APP/LAZ | thunk forcing bookkeeping: LAZ consumed, SUB created with APP₁ riding α₁ | none | ✓ inert-ish |
| R11 SUB/(LAM/SUP) | substitution of a value into a hole (let-simplification) | none | ✓ shape |

All ten core rules simulate with node count non-increasing and no
duplication; no core rule can alone sustain an infinite sequence once the
duplication-free fragment's SN is available for the image.

> **Note (post-draft, F-emb-1):** the APP row labels above ("α₁(+) the
> operator side, α₂(−) the argument side") are inverted by the rule-derived
> flow reading — α₁(+) is the **argument** wire, α₂(−) the **continuation**
> wire (evidence: R5's splices, R6b's `SUP.π—b` + thunked argument). Per the
> graphs-over-prose ruling, docs/calculus-embedding.md §3.2 governs; this
> table is route-(a)-era prose, kept for the record.

**Obligation T-1 (open).** Define T formally (ground nets → sharing-λ
terms) and verify each row of the table against the fixed definition,
including the well-definedness of T on nets with free ports and the
handling of the R3/R9/R10 pointer-free states. Gated on S-c (the citation
must say what Σ is before T can be pinned to it).

### 2.3 Growth rules: what a simulation must absorb

Node deltas and created principals, from the preservation edge lists:

| Rule | Consumes | Creates | Δ nodes | Free principals created |
|------|----------|---------|---------|------------------------|
| R6b | APP | Z₁, Z₂, Z₃ (LAZ), A₁, A₂ (APP, π thunk-edged), D₁ (DUP, π thunk-edged); SUP survives, π—b | +5 | Z₃.π |
| R7 | DUP, LAM | L₁, L₂ (LAM, π—x / π—y), Z₁ (LAZ), D₁ (thunk DUP); plus the copied closure S | +2 + \|S\| | Z₁.π |
| R8 | DUP, SUP | S₂, S₃ (SUP, π—a / π—b), Z₂, Z₃ (LAZ), D₂, D₃ (thunk DUPs) | +4 | Z₂.π, Z₃.π |

(The thunk edges `Z.α₁ — D.π` consume every created DUP principal at birth;
the created LAZ principals are the only free principals any rule produces —
Lemma 3.1 below.)

### 2.4 The zero-step threat, made precise

A simulation N → N′ mapping to T(N) = T(N′) (zero target steps) is harmless
for finite sequences but fatal to the SN transfer if it can occur
infinitely often. The threat is concrete: **R7 with an empty closure**
(S = ∅, e.g. `a`, `b` ERA terminals) consumes DUP+LAM and emits two fresh
LAMs plus an inert thunk — its entire content is duplication, with zero
elimination. In any sharing-λ target, "copy an empty closure" is a no-op on
the term. So any Σ simulating R7 either (i) charges the duplication event
itself as a distinguished step with its own termination argument — which is
Route B's measure in disguise and circular unless well-foundedness is proved
independently — or (ii) the analysis shows such steps cannot recur without
payment from the supply of redex ammunition.

**[decision]** This document takes (ii): §3 proves the supply accounting and
isolates the single closure obligation. (i) is recorded as the fallback and
is exactly what S-a's route (b) would buy via typing.

## 3. Stage III: the Ω-blockade

### 3.1 The loop question, precisely

An infinite sequence must be sustained by unbounded reuse of redex
ammunition: free or redex-ready principals, active (redex-capable) DUP
principals, pending thunks. §3.2–§3.4 catalog creation and consumption sites
for each; §3.5 states the one obligation that closes the argument.

### 3.2 Lemma 3.1 (created principals are anchored)

From the preservation edge lists (R6b, R7, R8, R9, R10): **every port
created by a rule, except a LAZ principal, is either consumed by a redex edge
at creation or port-connected to a surviving node at creation.** The only
free principals any rule creates are LAZ principals (R6b: Z₃.π; R7: Z₁.π;
R8: Z₂.π, Z₃.π — each a pure location anchor, targeted by location pointers
per the F-n adjudications).

*Consequence.* No rule ever creates a free APP.π, DUP.π, LAM.π, SUP.π, or
SUB.π. A new redex can form only between (a) pre-existing context ports and
(b) the specific rewirings preservation lists — and each listed rewiring
lands on a port that already carried (or immediately carries) an edge.

### 3.3 Lemma 3.2 (DUP lifecycle)

- The only rules consuming a DUP principal are R7 (with LAM.π) and R8 (with
  SUP.π). (R9 matches `N.π — LAZ.π` with N ∈ {APP, DUP} but consumes the
  LAZ; the DUP survives with π re-attached as `N.π — DUP.α₁`, E2, not a
  redex.)
- Thunk DUPs are born with π consumed by the thunk edge `Z.α₁ — D.π`
  (R6b: D₁; R7: D₁; R8: D₂, D₃). An inert thunk DUP's π cannot become a
  redex partner until its LAZ is consumed.
- Forcing (the extended-level event preceding R9/R10) consumes a LAZ and
  re-attaches the DUP's π to x (`x — DUP.π`, preservation R9). The activated
  DUP is redex-ready at most once: firing R7/R8 consumes it.
- **Supply conclusion.** The number of redex-capable DUP principals at any
  moment is at most (initial count) + (number of forcings so far), and each
  forcing consumes one LAZ node. DUP supply cannot grow on its own: every
  created DUP is born inert.

### 3.4 Lemma 3.3 (LAM / SUP lifecycle)

- LAM principals are created only by R7 (+2 per firing, each immediately
  connected: `x — L₁.π`, `y — L₂.π`). They are consumed by R5 (APP partner)
  and R7 (DUP partner); R11 (SUB partner) consumes the SUB and leaves the
  LAM in place, rewired to the spliced terminal.
- SUP principals are created by R8 (+2, `a — S₂.π`, `b — S₃.π`); the R6b SUP
  survives its own firing (`S.π — b`). SUPs are consumed by R6 (APP.π
  partner) and R8 (DUP.π partner).
- The residual redexes R7/R8 create (`x — L₁.π` when x is a negative
  principal; `a — S₂.π` likewise) *migrate* a redex from a consumed pair to
  a new pair: each migration consumes the DUP or LAM/SUP principal that
  hosted the previous redex. Migration chains are therefore finite per unit
  of ammunition.

### 3.5 The candidate cycle, and the one open obligation

Lemmas 3.1–3.4 reduce any infinite sequence to a single candidate mechanism:
the **forcing cycle** —

> a growth rule creates a free LAZ ⇒ forcing turns it into a redex with some
> negative principal ⇒ R9/R10 activates a thunk DUP ⇒ the activated DUP fires
> R7/R8 ⇒ the firing emits new growth-rule output (new free LAZ, new inert
> thunks, new anchored principals) ⇒ forcing again …

Each pass of the cycle creates more free LAZs than it consumes (R6b: +1,
R7: +1, R8: +2, consumption per forcing: −1), so a naive LAZ count does not
bound the cycle. What must bound it is *dependency*, not count:

**Obligation Ω (open — the crux).** In any reduction sequence, the pending
thunk locations, ordered by the thunk DAG of §1.2, form a well-founded
structure that reduction cannot cycle: forcing a thunk Z cannot recreate —
through R7's bulk copy, R9/R10's rewirings, or the outside-node LAZy-DUP
insertion — a thunk location that Z depends on. Equivalently: no reduction
sequence can regenerate a configuration from which it has already escaped.

Evidence for Ω:
- Thunk structures are acyclic by grant (formal-net §6; docs/calculus.md).
- R7's Copy Lemma (preservation R7) clones a *closed, already-visited*
  subnetwork with memoization on visited nodes: a copy cannot introduce a
  dependency on structure that does not yet exist, and the copy-order
  constraint (b's tree before a) makes every shared leaf bottom out onto an
  existing clone.
- Lemma 3.1: no created principal is free except LAZ anchors, and anchors
  are consumed by forcing (Lemma 3.2).

Gap: the interaction of R7's outside-node LAZy-DUP insertion (the
`a → Z₁`, `a* → Z₁` pointers) with thunks already present inside the copied
closure is precisely the part docs/calculus.md flags — "this is the part
where things could go off the rails" — and no lemma in this document closes
it. The plan's own proof-search advice applies: adversarial nets (a DUP/LAM
chain meeting itself, mutually-recursive LAZ thunks, a SUB pointing at
itself) must be run against the reducer or a small net model before Ω is
claimed proved by hand.

### 3.6 Fallback route (b), recorded — ADOPTED as main line (2026-12-24)

If Ω fails for arbitrary untyped nets — i.e., an ill-typed configuration can
cycle — then Theorem 3-P is false as stated and must be restricted to the
typable/ground nets of Step 5's hypothesis, where the typed target (System T
/ Girard-style SN) supplies (T3) directly and duplication is charged against
types. The cost: a typing discipline for nets does not exist in the formal
object yet (formal-net is payload-free and untyped), and Step 5's root
characterization would have to carry the same hypothesis. This is S-a.

## 4. Summary

| Component | Status |
|-----------|--------|
| Theorem shape and route architecture (§0) | fixed; **[decision]** route (a) |
| Stage I: firing finiteness (Lemma 1.1) | ✓ proved (robust to S-b) |
| Stage I: inheritance (Lemma 1.2) | ✓ proved — the simulation obligation (its condition (i)) is DISCHARGED (Step 6, docs/calculus-extended.md §3, Lemma 6.2); Lemma 1.2 unconditional |
| Stage II: core simulation, §2.2 | ✓ shape-level; SN inheritance conditional on S-c and T-1 |
| Stage II: growth-rule simulation, §2.3–2.4 | ⚠ zero-step threat identified; resolved by taking strategy (ii) |
| Stage III: supply accounting (Lemmas 3.1–3.3) | ✓ proved from the preservation edge lists |
| Stage III: Obligation Ω (thunk acyclicity / no dependency regeneration) | ⚠ **open — the crux** |
| Theorem 3-E | ✓ **proved** (Step 6 — docs/calculus-extended.md §4: 3-E ⟸ 3-P + Stage I, Stage I unconditional since the absorption discharge) |
| Theorem 3-P | ⚠ 3-P ⟸ core SN (S-c, T-1) + Ω |

  **UPDATE (2026-12-24, S-a adjudication):** the table above records the
  pre-ruling route (a) state. Under the adopted route (b), Theorem 3-P is
  restated for ground/typable nets and its proof obligation becomes the net
  typing discipline (§5, S-a); Ω, S-c, T-1 are no longer load-bearing.

## 5. Adjudication items

- **S-a (scope of Theorem 3-P). RESOLVED (owner ruling, 2026-12-24):
  option (b) — ground/typable nets.** Rationale: the owner's criterion is
  the calculus's suitability as the foundation of a programming language;
  the end-to-end result (Step 5's root characterization) only ever claims
  anything about the unfolding of closed terms, so SN for arbitrary untyped
  nets buys nothing the language needs, while option (a)'s Ω is open and
  would have to cover the known family of ill-typed implementations
  (docs/node-leaks.md, docs/closure-capture-sup-leak.md). Consequences:
  1. **New obligation TD (typing discipline).** Define a typing for nets in
     the formal object (polarity-based is the natural candidate), prove it
     decidable and preserved by R0–R11 (Step 2's method extends), and fix
     the ground/closedness side-condition. This is now Step 3's entry
     obligation. **UPDATE (2027-01-04): TD defined and mechanically checked**
     — docs/calculus-typing.md (tie-only schemas, decidability, preservation
     by R0–R11 verified for all 165 rule instances via
     tools/td-check/td_check.py). Remaining: the 3-P restatement and the
     typed SN(Σ) citation (items 2–3 below).
  2. **Theorem 3-P restated:** no infinite reduction sequence from a
     ground/typable net. SN(Σ) is then cited from the typed target
     (System T / Girard reducibility candidates) with duplication charged
     against types; Ω is not required.
  3. **Demoted:** Ω (route-a crux), S-c (Lafont citation scope — the typed
     citation replaces it), T-1 (translation into an untyped sharing-λ);
     all kept in this document for the record. Stage I (Lemmas 1.1–1.2) and
     the Stage III supply accounting are scope-independent and stay useful:
     the accounting is the type-free shadow of the typing charge.
  4. **Step 5 coupling (now binding):** the root characterization must be
     stated under the same ground/typable hypothesis; the two documents
     must cite each other's scope.
  5. **S-b's character changes:** clone-vs-share becomes a question about
     what the typing discipline must record (payload structure), not just
     about accounting counts.
- **S-b (R7 payloads). RESOLVED (owner ruling, 2026-12-24): option 3 —
  split by path, with the environment stopgap kept.** Ruling: body-internal
  deferred structures are **cloned** (fresh pairs/thunks per encounter);
  environment/outside structures are reached by **bridge** (ownership transfer /
  LAZy-DUP links), never by cell sharing. This matches the shipped `copy()`
  case table in `new.c` (inside pairs deep-copied via the visited HAMT;
  bare holes bridged by eager-DUP claim + retry redex; TermVal boxes shared
  unless they close over the copy set). **Stopgap:** outside *unforced* thunks
  (VAR→LAZ terminals) are currently given a lazy *structural copy* — N copies
  mean N reductions — which `new.c` and `docs/copy-suspend.md` both mark "NOT
  the preferred approach." That stopgap is **kept for now**; the single-reduction
  environment path (the injection design in `docs/copy-suspend.md`: per-consumer
  lazy-DUP links, one reduction however many copies, shallow copies flowing back)
  is **to be revisited after formalization is completed**, not before. Consequences:
  1. The formal object's R7 bulk copy is specified with the clone-inside /
     bridge-outside split; §3's accounting counts use the clone reading for
     inside structures (fresh pairs/thunks per encountered inside deferred
     structure) and the bridge reading for outside structures.
  2. Lemma 1.1 (firing finiteness) holds under this reading: each inside clone
     fires at most once per node; each bridged outside structure fires/forces
     at most once globally.
  3. The linearity hazard (a shared payload node's single value port receiving
     two side-dependent values) does not arise: inside deferred structures are
     never shared, so a side-dependent second value always has its own clone.
     No side-independence lemma is required.
  4. Implementation coupling (recorded, not blocking the formal proof): the
     stopgap's teardown path carries the known `erase-lazy-leak` mechanism
     (`eraseLazy`'s `t1 == LAZ` re-home branch orphans the re-homed VAR) and
     the pair-194 UAF; these are prerequisites for the single-reduction
     revisit, not for the formalization. Q6's per-link-teardown guarantees
     remain unverified and are flagged in `docs/copy-suspend.md`.
  5. **Revisit trigger:** after Steps 3–5 (SN, CR, root characterization)
     are formalized and closed, reopen this item to commit the environment
     path to reduce-once semantics (the injection design), at which point the
     teardown fixes above become blocking.
- **S-c (citation scope). DEMOTED by S-a (2026-12-24) — parked, not resolved.**
  The plan's Route A text asserts "Lafont proved interaction combinators
  themselves are SN and confluent". The duplication-augmented variants of
  interaction combinators are known to be Turing-complete, so the citation can
  carry only the duplication-free core unless the exact reference says
  otherwise. Under S-a's ruling (option b), SN is inherited from a *typed*
  target (System T / Girard reducibility candidates) with duplication charged
  against types, so this citation is no longer load-bearing for (T3). It only
  re-bites if route (a) is ever revived; no owner action needed now.
- **S-d (fresh SUB payloads). RESOLVED (owner ruling, 2026-12-24): pair
  formation is bookkeeping (k = 0).** Ruling, with the rule inventory pinned
  down: **R9 always creates a bare SUB** (a hole; consumed by the pure step
  R11's splice, no pair ever forms — drops out of S-d). **R10 alone creates a
  pair-receiving SUB**, and does so immediately as a deferred redex (F-h:
  SUB.α₁—APP₁.π + α₂ self-pointer; "the pair forms when the value arrives").
  **R6b/R7/R8 create no SUBs** — only LAZ thunks (Lemma 3.1: LAZ principals
  are the only free principals they create). Therefore the formation event S-d
  asks about exists **only for R10's SUB**, and it is **bookkeeping (k = 0)**:
  the value's arrival is driven by a pure reduction (APP₂—v), and the queuing
  hands off to R11 (itself pure); formation does no reducing. **Finiteness
  closure** (written into Lemma 1.2's refinement): formation events are
  injected only by R10 firings — pure steps, finite in Lemma 1.2 Case 2 — and
  each R10 SUB forms its pair at most once, before its single R11 firing
  (Lemma 1.1(a)). Consequence: Lemma 1.2's step-classification counts pair
  formation as a k = 0 event and its finiteness closes on the pure-step origin
  of every deferred instance; no separate reduction-step accounting is needed.
  The formal net stays payload-free (formal-net §1/§6 untouched), consistent
  with the F-h resolution.
- **T-1 (the translation T). DEMOTED by S-a (2026-12-24) — parked.** Formal
  definition of T on ground nets (and its behavior on open nets / free ports),
  and per-rule verification of the §2.2 table against it. Was gated on S-c;
  both belong to Route A, which S-a's ruling (option b) supersedes with the
  typed-target route. No owner action needed unless route (a) is revived.

## 6. Notes carried forward

- **Step 4 (CR):** untouched by this document. Preservation's note stands:
  all thirteen rules can enter the critical-pair analysis; no conditional
  rule remains. Once SN closes (Ω discharged), Newman's lemma reduces CR to
  local confluence as planned.
- **Step 5:** S-a interacting directly is now the standing case — the
  ruling (2026-12-24) restricts SN to typable nets, so the root
  characterization must be stated under the same hypothesis, and the two
  documents must cite each other's scope (binding, per §5 S-a.4).
- **Step 6 (expansion/simulation):** the absorption list is unchanged
  (preservation §5) plus S-b and S-d. Lemma 1.2 is ready to consume it.
- **Rule additions:** the zero-step analysis (§2.4) and the supply accounting
  (§3.2–§3.4) must be re-run for any future rule; R7-with-empty-closure is
  the template case for "duplication with no elimination".
- **Proof search first:** per the plan's practical suggestion, the adversarial
  runs (§3.5's list) should precede any claim that Ω is proved by hand; a
  small Python net model enumerating overlaps in small nets (the plan's own
  suggestion) would settle the clone/share question (S-b) empirically as a
  side effect. **DONE (search run, Ω not closed):**
  docs/calculus-sn-search.md — model at tools/net-search/netmodel.py;
  ~1,320 bounded searches over the §3.5 species plus random seeded/unseeded
  nets, zero cycles; stalling mechanisms match §3.3–§3.5's predictions;
  gaps G-1..G-3 recorded there (G-1: port-level forcing is under-formalized
  in the sources — a Step 6 obligation). S-b is NOT settled by the model
  (payload-free); it remains an owner ruling.

## 7. Route (b) main line — Theorem 3-P restated for ground/typable nets

(Added after the 2027-01-04 TD completion, docs/calculus-typing.md. This is
the operative statement of Step 3 per the S-a ruling, §5 S-a.2: SN is claimed
for **ground/typable** nets only, and inherited from a typed target. §0–§3's
route-(a) machinery is retained as support: Stage I (Lemmas 1.1–1.2) is
scope-independent, and the §3 supply accounting is the type-free shadow of
the typing charge. Ω, S-c, T-1 are not load-bearing here.)

### 7.1 The hypothesis class

A net entering the sequence must satisfy two side-conditions, and the class
must be **invariant** under reduction (so that the embedding of §7.3 is
applicable at every step, not just the first):

- **Typable** — the constraint system of docs/calculus-typing.md §1–§3 has a
  solution (decidable, §4 there). Preservation by every rule: **TD-transport**
  (typing.md §5, mechanically checked 165/165 at the 2027-01-04 run;
  157/157 on the 2026-12-24 post-CP-1 re-run — R11 is E1-only). Existence of a solution is
  what the route needs (typing.md §7); no solution is required to be carried
  across a step.
- **Ground, debt-aware** — the side-condition fixed here. The naive
  groundness of formal-net §5 ("no free ports; every aux port connected") is
  **not preserved by R0–R11**: R6b's reduct leaves the unforced shared DUP's
  auxes `D₁.α₁/α₂` free and the thunk APPs' pointer sites `Aᵢ.α₁/α₂` free;
  R8 leaves eight free aux ports (four fresh-SUP pointer sites `Sᵢ.αⱼ`, four
  unforced-DUP auxes); R9 opens a bare SUB hole (`SUB.α₁/α₂` free). (This
  qualifies typing.md §8 item 1's shorthand "groundness is preserved by
  R0–R11": true only in the debt-aware sense below.)

**[decision] Definition (debt-aware groundness).** A well-formed net N is
**ground** iff every free port of N is one of:

- **(i) any principal port** — groundness constrains aux ports only
  (formal-net §5's own parenthetical); by Lemma 3.1 the only free principals
  any rule ever creates are LAZ location anchors;
- **(ii) an aux port of a SUB node** — a *hole* awaiting its value
  (R9's bare SUB; R10's `SUB.α₂` self-pointer site, F-h);
- **(iii) an aux port of a DUP node D whose π carries the thunk edge
  `D.π — Z.α₁` for some LAZ Z** — an *unforced thunk DUP* (R6b's `D₁`,
  R7's `D₁`, R8's `D₂/D₃`; in the implementation these auxes carry location
  pointers, per the Q5 ruling);
- **(iv) an aux port of an APP node A whose π carries a thunk edge
  `Z.α₁ — A.π` for some LAZ Z** — a *thunk APP's pointer sites*
  (R6b's `A₁/A₂`: `α₁` points at the shared LAZy-DUP's LAZ, `α₂` back at
  its own LAZ, F-n);
- **(v) an aux port of a SUP node whose π is edged and whose both aux ports
  are free** — an *R8 fresh SUP's pointer sites* (`S₂/S₃`, F-l);
- **(vi) a port of an ERA node** — a parked/inert ERA (R3's Before pattern:
  the ERA holds a location pointer at the LAZ and its pure-net port is free
  until parked).

No rule creates a free port outside these six species — that is Lemma 7.1.
The species are pinned to the preservation doc's final edge lists (the same
lists the td-checker transcribes); per typing.md §7's caveat, any future
change to a final edge list must be mirrored here and in the checker.

**UPDATE (Step-4 rulings, 2026-12-24):** the CP-1/CP-3/CP-4 rulings
(docs/calculus-confluence.md §4) landed in the final edge lists — R11
E1-only, R6b's non-ERA side-condition, R9's free-aux side-condition.
The species list is **unchanged**: the side-conditions only narrow
matches; species (iii) already encodes CP-4's freeness (an unforced thunk
DUP's auxes are free), and the CP-2 ruling is a formal-net §7 amendment,
not a rule change.

### 7.2 Lemma 7.1 (hypothesis-class invariance)

**Claim.** If N is well-formed, ground (debt-aware), and typable, and
N → N′ by any instance of R0–R11, then N′ is well-formed, ground, and
typable.

*Proof.* Well-formedness: Step 2 (preservation, all thirteen rules ✓).
Typability: TD-transport (typing.md §5, 157/157 instances post-CP-1;
165/165 at the 2027-01-04 run). Groundness:
per-rule audit of the final edge lists — every free port created or exposed
by the surgery is of a species (i)–(vi), and every pre-existing free port
either stays free (same species — the species are structural, so untouched
nodes keep theirs) or gains an edge:

| Rule | Free-port effect | Species introduced |
|------|------------------|--------------------|
| R0 | none (both ERAs + edge consumed) | — |
| R1 | none (terminals re-attached to fresh ERAs) | — |
| R2 | none (as R1) | — |
| R3 | one free DUP aux *gains* the parked ERA edge | (debt repaid) |
| R4 | none (terminals re-attached to fresh ERAs) | — |
| R5 | none (terminal–terminal splices) | — |
| R6a | none (`y` re-wired to `APP.π`) | — |
| R6b | `Z₃.π`; `A₁.α₁/α₂`, `A₂.α₁/α₂`; `D₁.α₁/α₂` | (i); (iv); (iii) |
| R7 | `Z₁.π`; `D₁.α₁/α₂`; copied interior transports | (i); (iii) |
| R8 | `Z₂.π`, `Z₃.π`; `S₂.α₁/α₂`, `S₃.α₁/α₂`; `D₂/D₃` auxes | (i); (v); (iii) |
| R9 | `SUB.α₁/α₂`; `DUP.α₁/α₂` (were (iii)) gain edges | (ii); (debt converted (iii)→(ii)) |
| R10 | `SUB.α₂` (self-pointer site) | (ii) |
| R11 | SUB consumed; splice `a—x` — debt repaid | (debt removed) |

Two transport notes. (a) **R7's bulk copy:** the Copy Lemma's isomorphism
`S → copy(S)` preserves node type, port role, and every edge kind, so any
debt species present inside the copied closure reappears, instance-for-
instance, in the clone — the copy of a ground closure is ground. (b) **Debt
discharge:** every debt site is consumed by a later event — (ii) by R11
(SUB consumed), (iii) by forcing (the LAZ is consumed by R9/R10 or R3/R4 and
the DUP's auxes rewire), (iv)/(v)/(vi) by the Step 6 expansion map absorbing
the location pointers (preservation §5's list, unchanged). This mirrors
§3's supply accounting exactly — under route (b) the accounting is no longer
needed for SN (the typed target carries the charge, §7.3), but the debt
bookkeeping is what keeps the hypothesis class invariant, which the
embedding needs at every step. ∎

**Converse (Step 6) — PROVED 2026-12-24.** The expansion E(M) of every
*closed* extended net M is ground in the debt-aware sense.

*Proof.* Induction on M's deferred structure, well-founded by the expansion
map's own grant (formal-net §6: each deferred pair fires at most once; thunk
structures are acyclic). E(M) replaces each deferral device with its pure-net
unfolding (back edges eliminated). M is closed, so no port of M is free: every
port is either edged within M or carried by a deferral device. Hence the free
ports of E(M) arise only from the devices' unfolding interfaces, and each
device's interface is a debt species:

| Deferral device | Unfolding in E(M) | Free ports left | Species |
|-----------------|-------------------|-----------------|---------|
| SUB payload (deferred pair) | hole structure; the pure net carries the real value edge (F-h) | SUB aux ports; R10's self-pointer site (absorbed as an edge — its site free) | (ii) |
| LAZ deferred form | unforced thunk layout (docs/interactions/) | thunk-DUP auxes; thunk-APP pointer sites; R8-fresh-SUP pointer sites | (iii), (iv), (v) |
| Location pointers (VAR chains) | expanded into pure edges — preservation §5's absorption list names every species (F-c/F-n/F-l/F-h/F-b) | none — the pointed ports gain edges | — |
| Queued redex pairs (pushRedex) | deferral of a wire the pure net carries as an edge — unfolded to an edge | none | — |
| Parked/inert ERA | the ERA holds its location pointer; its pure port is free until parked | the ERA's port | (vi) |

Principal ports are unconstrained by definition (species (i)); groundness
constrains aux ports only. Every free port of E(M) is therefore of a species
(i)–(vi): E(M) is debt-ground. ∎

This is the bridge from S-a's rationale (the result is about the unfolding of
closed terms) to the hypothesis; the absorption list it rides with is
preservation §5's, unchanged — the proof's case table is that list read as
device interfaces.

### 7.3 Theorem 3-P (restated) and the typed SN(Σ) citation

**Theorem 3-P (route-b statement).** There is no infinite sequence
N₀ → N₁ → N₂ → … of well-formed nets with every step an instance of R0–R11
and every Nᵢ ground (debt-aware, §7.1) and typable (TD).

*Proof skeleton (Route A architecture, §0.2, with a typed target Σ).*

- **(T1) Translation.** A map T from ground/typable nets into the terms of Σ,
  total on the hypothesis class. The reading is §2.2's: a ground net rooted
  at a positive node reads as a λ-term with explicit sharing (LAM as
  abstraction, APP as elimination, SUB as hole, LAZ as delayed let, SUP as
  two-armed distribution, ERA as erasure, DUP as sharing site); the term's
  types are read off a solution of the TD constraint system. This is the
  former obligation T-1, now *typed* — the parked T-1 targeted an untyped
  sharing-λ and stays parked. The groundness hypothesis is what makes T
  total (the reading needs a root and closed structure); typability is what
  makes every subterm of T(N) typed.
- **(T2) Simulation.** N → N′ implies T(N) →⁺_Σ T(N′): the per-rule shapes of
  §2.2's table carry over rule by rule. The zero-step threat (§2.4 — R7 with
  an empty closure) is answered by the typing charge rather than by route-a's
  supply accounting: in a typed target, what R7 duplicates is a *typed*
  closure, and duplication of typed terms is a terminating operation of Σ —
  there is no untyped self-application loop to sustain. Concretely, Σ's
  duplication events are charged against types: the copy inherits the
  source's types (the Copy Lemma isomorphism is type-preserving under the TD
  solution), and the reducibility argument of (T3) covers every typed term,
  so no separate well-foundedness proof for duplication events is needed
  (§2.4's fallback (i) is discharged by typing, not by a Route-B-style
  measure).
- **(T3) SN(Σ).** Σ is the typed λ-calculus / System T level at which the
  TD discipline lives; SN for all typable terms there is the classical
  result — Tait's method / Girard's reducibility candidates (Tait 1967;
  Girard 1972; the System-T-level SN via reducibility candidates is
  standard). The exact Σ presentation, the definition of T, and the
  per-rule verification of (T2) are the remaining embedding obligation
  (recorded below); the citation itself does not depend on Ω — no
  image-restriction is needed because the *domain* is restricted.

An infinite ground/typable net sequence would then map, by (T1) total on the
class and Lemma 7.1 keeping every Nᵢ in the class, to an infinite Σ-sequence
from T(N₀), contradicting (T3). ∎

**Remaining embedding obligations** (the prose-level Step 3 work that is
still open; **items 1–2 are drafted in docs/calculus-embedding.md** — Σ
pinned (there §1: typed λ + explicit sharing + ⊤ + distribution), T defined
(there §3), per-rule (T2) verified for all thirteen rules (there §4), with
open sub-obligations E-1…E-3 and adjudication item E-a collected in its §6):

1. ~~Pin Σ and define T formally~~ **Drafted** — docs/calculus-embedding.md
   §1, §3 (item (T1) above); total-definition details = E-2 there (root
   convention, traversal, pointer identities; debt ports are licensed by the
   debt-aware groundness, embedding doc §3.3).
2. ~~Verify (T2) non-emptiness per rule~~ **Drafted** —
   docs/calculus-embedding.md §4: all thirteen rules verified at the reading
   level against the preservation edge lists; the two zero-step threats
   (R3, R7-with-empty-closure) fire directed steps by construction (there
   §1.3). The ≡-framework lemma (permutation + transfer) = E-3 there.
3. ~~Type-measure check (typing.md §8 item 4, binding when the embedding is
   written)~~ **DISCHARGED 2026-12-24** — E-1 closed on the all-typed-terms
citation (docs/calculus-embedding.md §1.4 C1–C4); TD-transport suffices and
   no net-theoretic measure is owed (there §5).
4. ~~Discharge the Step 6 converse of §7.2 (expansions of closed extended
   nets are debt-ground)~~ **DISCHARGED 2026-12-24** — proved in §7.2 above
   (Converse — PROVED: device-interface case table over preservation §5's
   absorption list).

### 7.4 Scope and cross-references

- **Theorem 3-E (extended system), restated:** SN for extended sequences
  whose underlying pure nets are ground/typable. It follows from Theorem
  3-P (route-b) plus Stage I — Lemmas 1.1–1.2 are scope-independent (§5
  S-a.3) — plus the Step 6 absorption list (preservation §5, unchanged).
  **PROVED (Step 6, this session):** docs/calculus-extended.md §4 — the
  absorption list is discharged (§2, Lemma 6.1 + the discharge table), the
  simulation obligation is Lemma 6.2 (§3), and Stage I is unconditional.
- **Withdrawn:** the arbitrary-net statements of §0.1. Nothing in Steps 4–5
  may rely on them.
- **Step 5 coupling (S-a.4, binding):** the root characterization is stated
  under the *same* hypothesis — ground (debt-aware, §7.1) and typable (TD) —
  and cites §7.1 for the hypothesis class, docs/calculus-typing.md §1–§3 for
  the typing and §5 for its preservation, and this section for the SN half.
  The two documents cite each other's scope.
- **Step 4 (CR)** is unaffected by the route choice and still reduces, via
  Newman's lemma, to local confluence once SN closes (§6).
