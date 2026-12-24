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
ruling are marked **S-x**; none are resolved here.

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
adjudication item **S-a**.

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

### 1.5 Stage I status

Lemma 1.1: **proved**, robust to S-b. Lemma 1.2: **proved conditional on
obligation (i)** — the per-pointer simulation, whose absorption list is
handed to Step 6 (preservation §5, unchanged). Stage I is architecturally
complete: *once Step 6's absorption list is discharged and the pure system
is SN, the extended system is SN.*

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

### 3.6 Fallback route (b), recorded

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
| Stage I: inheritance (Lemma 1.2) | ✓ proved, conditional on the simulation obligation (Step 6 list) |
| Stage II: core simulation, §2.2 | ✓ shape-level; SN inheritance conditional on S-c and T-1 |
| Stage II: growth-rule simulation, §2.3–2.4 | ⚠ zero-step threat identified; resolved by taking strategy (ii) |
| Stage III: supply accounting (Lemmas 3.1–3.3) | ✓ proved from the preservation edge lists |
| Stage III: Obligation Ω (thunk acyclicity / no dependency regeneration) | ⚠ **open — the crux** |
| Theorem 3-E | ⚠ 3-E ⟸ 3-P + Stage I (Stage I proved; absorption is Step 6) |
| Theorem 3-P | ⚠ 3-P ⟸ core SN (S-c, T-1) + Ω |

## 5. Adjudication items

- **S-a (scope of Theorem 3-P).** Arbitrary untyped nets vs the
  ground/typable nets Step 5 anticipates. If Ω fails for ill-typed nets,
  Step 3 must be restated under the restricted hypothesis and route (b)
  (§3.6) becomes the main line. Owner ruling needed. Note the sibling
  phenomenon: the implementation's stranded-structure leaks
  (docs/node-leaks.md, docs/closure-capture-sup-leak.md) show ill-typed
  configurations do exist at the implementation level — they leak nodes
  rather than loop, but they are the same family of configurations Ω must
  exclude.
- **S-b (R7 payloads).** Clone vs share for SUB payloads and thunk bodies
  under the bulk copy (§1.3(c)). Lemma 1.1 holds under either reading; the
  choice changes §3's accounting counts (clone adds fresh pairs/thunks per
  outside node; share adds none). Owner ruling needed.
- **S-c (citation scope).** The plan's Route A text asserts "Lafont proved
  interaction combinators themselves are SN and confluent". The
  duplication-augmented variants of interaction combinators are known to be
  Turing-complete in the literature, so the citation can carry only the
  duplication-free core unless the exact reference says otherwise. The exact
  reference and its scope must be pinned before (T3) is load-bearing for
  §2.2. Owner input needed.
- **S-d (fresh SUB payloads).** R9/R10 create fresh SUBs; in the pure net
  they are payload-free (formal-net §4). In the extended system, R10's SUB
  receives its deferred pair "when the value arrives" (preservation R10).
  Confirm that pair *formation* is bookkeeping, not a reduction step —
  otherwise the step-classification in Lemma 1.2's proof must count it.
- **T-1 (the translation T).** Formal definition of T on ground nets (and
  its behavior on open nets / free ports), and per-rule verification of the
  §2.2 table against it. Gated on S-c.

## 6. Notes carried forward

- **Step 4 (CR):** untouched by this document. Preservation's note stands:
  all thirteen rules can enter the critical-pair analysis; no conditional
  rule remains. Once SN closes (Ω discharged), Newman's lemma reduces CR to
  local confluence as planned.
- **Step 5:** S-a interacts directly — if SN is restricted to typable nets,
  the root characterization must be stated under the same hypothesis, and
  the two documents should cite each other's scope.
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
