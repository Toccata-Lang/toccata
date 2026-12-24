# Proving the Interaction Calculus Ruleset Valid

Goal: prove that the rewrite rules in docs/calculus.md reduce an arbitrary
network down to a network rooted at a positive node. "Valid" here means three
separate theorems plus one characterization.

## The statement, decomposed

1. **Well-formedness preservation** — every rule maps a legal net to a legal
   net (typing/polarity/linearity invariants survive).
2. **Strong normalization (SN)** — no infinite reduction sequences exist, so
   *some* normal form is always reached.
3. **Confluence (CR)** — the normal form reached is unique (up to the usual
   edge-permutation equivalence), so "the" result is well-defined regardless
   of strategy.
4. **Normal-form characterization** — a net in normal form (no
   principal↔principal edges left) with the right groundness invariant *is* a
   network rooted at a positive node.

(2)+(3) is what makes the ruleset "valid"; (1) and (4) are what make the
target shape meaningful.

## Step 1: Fix the formal object

Before any proof you need a decidable syntax for nets: nodes with typed ports,
the edge rules from docs/calculus.md (principal↔principal opposite polarity,
aux↔principal same polarity, aux↔aux opposite polarity, plus the declared
lazy-DUP back-edge exception), and linearity (each port has exactly one edge,
except free aux ports in open nets). Define **ground** (all aux ports
connected, or the net is closed) and **normal form** (no principal↔principal
edge anywhere) precisely.

Make a decision early about SUB and LAZ: docs/calculus.md admits SUB nodes
holding deferred redexes "break the rules of Interaction Combinators" (two
pointers to one location). Cleanest is to define an **expansion map** `E` that
replaces every deferred SUB/LAZ structure with its pure-net unfolding (the
layout shown in the graphs, without the back edges), and prove every
extended-system step is simulated by a (possibly empty) sequence of
pure-system steps under `E`. That reduces the hard half of the problem to the
standard system.

## Step 2: Preservation (the easy lemma)

Case-analyze each of the ~10 rules: show the reduct's edges satisfy the same
polarity/aux rules and remain linear. ERA consumption is the only place edges
disappear, and it is linear (one in, two out). DUP/LAM and APP/SUP are the
interesting cases — those are where node count changes, so preservation must
also show the *new* nodes (copies, fresh SUPs/LAZs/DUPs) are well-formed and
that the copy bottoms out correctly at boundary SUBs (the doc's "this could go
off the rails" part).

## Step 3: Strong normalization

This is the hard lemma, and **naive size measures won't work**: DUP/LAM
*grows* the net (bulk copy), so no simple node/edge-count decreases. Two
viable routes:

- **Route A (recommended): embed into a known SN system.** Lafont proved
  interaction combinators themselves are SN and confluent, and the standard
  proof technique is a translation of the net dynamics into cut-elimination in
  multiplicative-linear/exponential-time λ-calculus, where Girard's
  reducibility candidates give SN. Define a map from the nets to λ-terms (or
  proof-nets), show each of the rules corresponds to a (sequence of)
  β/cut-elimination step(s), and inherit SN. The APP/SUP + LAZ thunking is
  essentially call-by-need sharing — that maps cleanly onto λ-calculus with
  let/sharing, which is exactly where the classical call-by-need termination
  proofs (e.g., via λY or explicit-substitution + size-change) live.
- **Route B: explicit measure.** Find a well-founded measure on nets that
  *all* rules strictly decrease — typically a multiset weight where the
  DUP/LAM duplication is charged against a "potential" that strictly drops
  (size-change / recursive path order style). Doable but fragile with
  bulk-copy rules.

Either way, SUB/LAZ deferred redexes need the finiteness argument: expansion
happens only finitely often per redex (each deferred pair fires at most once,
and the thunk structures are acyclic), so the extension doesn't reintroduce
non-termination.

## Step 4: Confluence

With SN in hand, **Newman's lemma** reduces CR to **local confluence**: check
every critical pair, i.e., every situation where two rules overlap on the same
redex or on shared substructure. Overlap candidates:

- A node with ERAs on multiple aux ports (order of ERA rules — likely
  commutes trivially).
- SUB/ERA vs. SUB/(LAM/SUP) (should be disjoint — different node at the
  principal port).
- Two LAZ forcing orders: LAZ-DUP vs LAZ-APP variants meeting the same `a`/`x`
  terminals (the ERA/LAZ DUP rule explicitly branches on this — prove both
  branches converge).
- DUP/LAM's bulk copy vs. interactions occurring *inside* the network being
  copied (a redex inside the body fires during/after the copy — the copy must
  be defined to preserve or resolve these consistently).

Each pair: show both orders reach a common reduct (usually "they don't
actually interfere, edges are disjoint" or "both give the same graph up to
equivalence"). Finite rules, finite cases — this is the part most amenable to
mechanization (see below).

## Step 5: The positive-root characterization

Prove: if a net is in normal form and satisfies the groundness/typing
invariant (e.g., it's the unfolding of a closed term), then it has no
principal↔principal edge and its structure is a network whose root is
positive. This is usually a short induction on the net's shape rather than a
dynamics argument — but it's where you must state precisely what "rooted at a
positive node" means, because an arbitrary *open* net need not reduce to a
single root; the claim only closes under the ground/closedness hypothesis on
the input net.

## Practical suggestions

- **Mechanize what's mechanizable.** The rule set is finite and nets are finite
  terms, so critical-pair analysis and invariant preservation can be checked
  mechanically (Maude can do finite-terminating-system confluence checks; a
  Coq/Agda formalization of the net syntax + per-rule lemmas is the gold
  standard). Even a small Python "net model" that enumerates overlaps in small
  test nets would catch mistakes in the hand analysis before investing in the
  SN proof.
- **Do the proof search first**: before proving anything, run the reducer (or
  a small model) on adversarial nets — mutually-recursive LAZ thunks,
  DUP/LAM over cyclic-looking bodies, SUBs pointing at themselves — because
  the bulk-copy rule is where docs/calculus.md flags danger.
- The doc's one acknowledged exception (lazy-DUP back edges) must be handled
  in Step 1's formalism, not patched later — every polarity argument depends
  on that rule being stated exactly once, explicitly.