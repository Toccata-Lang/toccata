# Formal Nets: the Formal Object of the Interaction Calculus

Step 1 of the validity proof plan (docs/calculus-validity-proof.md): fix a
decidable formal object on which the remaining steps can be stated and proved.
This document defines the syntax of nets, the well-formedness conditions,
groundness, reduction, normal forms, structural equivalence, and the
expansion map for deferred redexes. It deliberately proves nothing and
prescribes no rules — preservation, SN, CR, and the root characterization are
Steps 2–5.

Sources of truth: docs/calculus.md (node table, edge model, interaction
rules) and docs/interactions/ (diagrams). Where this document elaborates, the
elaboration is marked **[decision]**.

## 1. Polarity and node signatures

A **polarity** is an element of {`+`, `-`, `b`}, where `b` ("both") is borne
only by ERA.

Every node type has a fixed signature: a principal port `π` and (except ERA)
two auxiliary ports `α₁`, `α₂`, with fixed polarities:

| Type | π      | α₁     | α₂     | ports |
|------|--------|--------|--------|-------|
| LAM  | `+`    | `-`    | `+`    | 3     |
| APP  | `-`    | `+`    | `-`    | 3     |
| SUP  | `+`    | `+`    | `+`    | 3     |
| DUP  | `-`    | `-`    | `-`    | 3     |
| LAZ  | `+`    | `-`    | `+`    | 3     |
| SUB  | `-`    | `-`    | `+`    | 3     |
| ERA  | `b`    | —      | —      | 1     |

This is exactly the node table of docs/calculus.md, read so that the node's
own polarity is the polarity of its principal port, and each aux port's
polarity is the polarity of the node it may connect to.

A **port** is a pair (node identity, port name) with name ∈ {π, α₁, α₂}.
The polarity of a port is inherited from its node type's signature. Ports of
the same node are pairwise distinct.

## 2. Nets

**[decision]** A net is a finite, undirected graph with uniquely identified
nodes and edges between *ports* (not nodes):

> A **net** N = (V, E) where V is a finite set of nodes, each decorated with
> a type from the table above, and E is a finite set of unordered pairs
> {u, v} of distinct ports, subject to:
>
> - **Linearity:** every port occurs in at most one edge of E.
> - **Well-formedness:** every edge of E satisfies §3.
>
> A port not occurring in any edge is **free**.

Nodes are abstract identities (natural numbers suffice); nets are compared
only up to renaming of node identities (§7). Reduction is a relation on nets,
so any renaming of a net reduces iff the original does.

## 3. Edge legality

Let u, v be the endpoints of an edge {u, v}, with polarities pol(u), pol(v)
and port roles (principal or aux). The edge is **legal** iff one of:

- **E0 (ERA):** either endpoint is an ERA port. ERA is an atom of both
  polarities and may connect to any port.
- **E1 (principal ↔ principal):** both endpoints are principal ports and
  pol(u) ≠ pol(v). These are the interaction edges — the redexes.
- **E2 (aux ↔ principal):** exactly one endpoint is principal and
  pol(u) = pol(v).
- **E3 (aux ↔ aux):** both endpoints are aux ports and pol(u) ≠ pol(v).
- **X1 (lazy-DUP back edge, the single declared exception):** u is an aux
  port of a DUP node and v is the principal port of a LAZ node. Structural
  to the deferred-DUP thunk layout (docs/calculus.md, LAZ Structure and
  Semantics); not an ordinary connection and exempt from E2.

No edge may join two ports of the same node, and no edge is legal outside
{E0–E3, X1}. Note X1 is the only case where an aux↔principal pair of
*unequal* polarity is legal; every other exception-free edge obeys the
three connection kinds of docs/calculus.md.

## 4. Well-formedness is decidable

A net is **well-formed** (written ⊢ N) iff it satisfies linearity and every
edge is legal per §3.

The check is a linear pass: for each edge, classify both endpoints by
(node type, port role), consult the signature table, and test the five
conditions. Pseudocode:

```
check_edge(u, v):
  if is_era(u) or is_era(v):        return E0
  if role(u) = principal and role(v) = principal:
      return pol(u) != pol(v)                    # E1
  if role(u) != role(v):
      if type(u_node) = DUP and role(v) = principal
         and type(v_node) = LAZ: return X1       # exception first
      return pol(u) = pol(v)                     # E2
  return pol(u) != pol(v)                        # E3
```

Well-formedness of a net is therefore decidable in O(|N|).

**[decision]** The formal net carries **no payload fields**. In particular a
SUB node in the formal object is just the three-port node of the table; it
never stores a deferred redex pair, and a LAZ node never stores a deferred
DUP/APP. Deferred redexes belong to the *extended* (implementation-level)
system and are eliminated by the expansion map §6 before any theorem about
the formal calculus is stated.

## 5. Groundness, redexes, reduction

- N is **ground** iff it has no free ports (every aux port is connected).
  N is **open** otherwise. (docs/calculus.md does not use these terms; the
  root characterization of Step 5 requires groundness as a hypothesis —
  an arbitrary open net need not reduce to a single root.)
- A **redex** of N is an edge satisfying E1 (principal ↔ principal,
  opposite polarity, neither endpoint ERA-free per E0 — an E0 edge with an
  ERA endpoint is also a redex, since ERA interacts with anything; so:
  a redex is any edge {u, v} with pol-compatibility E1 or E0 where at least
  one side is a principal port).

  **[decision]** Reduces to the clean statement: a **redex** is an edge
  {u, v} where at least one endpoint is a principal port and the edge is
  legal by E0 or E1. (E0 edges are redexes whenever they touch a principal
  port; E0 edges between two aux ports are inert ERA-in-aux placements —
  inert until the holding node is reduced, per docs/calculus.md.)
- A **reduction step** N → N' holds iff there is a redex {u, v} in N and an
  instance of one of the rules of docs/calculus.md whose *Before* pattern
  matches at {u, v} and whose *After* pattern yields N' — i.e., the step
  rewires exactly the ports incident to the matched subgraph, consumes both
  matched nodes (in particular ERA when it participates), and leaves every
  other port and edge untouched. The relation is **nondeterministic**:
  distinct redexes, or several applicable rule instances at one redex (e.g.,
  a rule whose After side branches), give distinct steps. Nondeterminism is
  harmless once Step 3 (SN) and Step 4 (CR) are proved.
- **Size** |N| = |V| + |E| (nodes + edges), the eventual subject of the Step
  3 termination measure. Note it is *not* monotone under reduction: the
  DUP/LAM and APP/SUP rules grow the net (bulk copy, thunk creation).

## 6. The expansion map E (deferred redexes)

docs/calculus.md grants that SUB nodes holding deferred redex pairs
("two nodes point to a single location") and the LAZ thunk layouts are
implementation devices outside the strict network. We formalize that grant:

- The **extended system** is the implementation-level object: formal nets
  plus SUB payloads (a pair of deferred terms) and LAZ deferred forms.
- An **expansion** of an extended net M is a formal net E(M) obtained by
  replacing each deferred structure with its pure-net unfolding, exactly the
  layouts drawn in docs/interactions/ with back edges eliminated: the edges
  that in the implementation point at the thunk's storage location point at
  the unfolded node instead.

**Simulation obligation** (to be discharged in Step 2/3, stated here so the
formalism is complete): for every extended-system step M → M' there exist a
formal net N̂ and k ≥ 0 such that

```
E(N̂) = M,   N̂ ⇒ᵏ N̂′ (pure formal steps, k ≥ 0),   E(N̂′) = M′.
```

and, for the SN argument only, expansion fires finitely often per deferred
pair: each deferred pair fires at most once and thunk structures are acyclic.

**[decision]** All theorems (Steps 2–5) are stated about the *formal* net of
§2–§5. The extended system inherits the results through the simulation
obligation above; nothing else in the proof plan touches payloads.

## 7. Structural equivalence

Two nets N₁, N₂ are **structurally equivalent** (N₁ ≅ N₂) iff there is a
bijection f : V₁ → V₂ mapping nodes to nodes of the same type and ports to
ports of the same role, such that {u, v} ∈ E₁ iff {f(u), f(v)} ∈ E₂.
≅ is an equivalence relation; all later notions (normal form, confluence)
are understood modulo ≅. Reduction is ≅-closed: N ≅ N₁ → N₂ ≅ N′ implies
N → N′ (by renaming).

**Adjudication (CP-2, owner ruling 2026-12-24; docs/calculus-confluence.md
§4):** "ports of the same role" means **same node type + same polarity** —
the two aux ports α₁/α₂ of a node type are interchangeable (aux-swap ≅;
index-insensitive on aux ports). Rationale: every edge-legality rule (E2/E3)
treats α₁/α₂ symmetrically for every node type, and the implementation is
indifferent; the reading is required for the owner-adjudicated F-d
nondeterminism (R3's ERA parking on either DUP aux) to be CR-compatible —
under a strict index-sensitive reading, R3's two branches would be non-
≅ and confluence would fail for R3.

## 8. Normal forms

- N is in **normal form** iff it contains no redex: no legal E1 edge and no
  E0 edge touching a principal port. Equivalently: every remaining edge is
  E2, E3, or X1 (an inert ERA-in-aux placement counts as normal — it is
  "inert until the node holding it is reduced," and no rule fires on it
  alone).
- An ERA–ERA edge never survives in a normal form: two connected ERAs
  simply cancel (both are consumed, the edge vanishes), so no rule fires on
  them but they are not normal-form atoms.
- A normal form that is also ground has every aux port connected and no
  principal↔principal edge; whether such a net is necessarily "rooted at a
  positive node" is exactly the content of Step 5 and is *not* assumed here.
  **(Step 5 DONE — docs/calculus-normal-form.md: the ruled reading is the
  graph-level R1–R4 characterization; the tree-shape hypothesis of §9
  decision 5 is retired by owner ruling, F-nf-1.)**

## 9. Record of decisions and open questions

Decisions taken in this document:

1. Nets are finite undirected port graphs with abstract node identities;
   reduction is a nondeterministic relation, results taken modulo ≅ (§2, §7).
2. The formal object is payload-free; deferred SUB/LAZ redexes live only in
   the extended system and are removed by the expansion map E with an
   explicit simulation obligation (§4, §6).
3. The lazy-DUP back edge is the single named exception X1, admitted only
   for DUP-aux → LAZ-principal (§3). All theorems' polarity arguments may
   rely on X1 being exhaustive and explicit.
4. Groundness is a hypothesis, not a theorem, for the root
   characterization (§5, §8).
5. "Rooted at a positive node" means the **graph-level characterization**
   of docs/calculus-normal-form.md Definition 1.3 (R1)–(R4) — rooted
   (exactly one free non-anchor principal r, persisting across every step),
   positive root, principal-terminal (no residual redex at any principal),
   anchored/inert residue (every other free principal a LAZ anchor; every
   free port r, an anchor, or a debt species (ii)–(vi) of sn.md §7.1, each
   dormant) — plus the grant-conditional term reading (R5). **Owner ruling
   (this session, F-nf-1, as recommended):** the former tree-shape working
   hypothesis is **RETIRED** — it is false as a class-level theorem
   (counterexample N_cyc: a rooted, positive, debt-ground, TD-typable
   normal form whose root component contains a 4-cycle; calculus-normal-form.md
   §4, machine-verified by tools/nf-check/nf_check.py). The term reading
   applies wherever the acyclicity grant (embedding §3.5) holds — F-nf-2
   ruled as recommended (closure (b)), same session.
6. ERA–ERA edges can arise, and they simply cancel: both ERAs are consumed
   and the edge vanishes. They are therefore not normal-form atoms (§8).
7. No interaction rule is expected to require an edge kind outside
   E0–E3/X1. This remains to be confirmed by Step 2's case analysis; the
   diagrams in docs/interactions/ are the reference.

No open questions remain for Step 2.