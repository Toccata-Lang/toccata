# Interaction Calculus

## Formalism

This calculus is based on **interaction nets**. Each node has a polarity (positive or negative). Interactions only occur between one positive node and one negative node at their **principal ports**. When two nodes interact, both nodes are consumed — in particular, ERA is consumed whenever it interacts with anything. An ERA sitting in an aux port is inert until the node holding it is reduced; when the parent is reduced, that ERA interacts with whatever is attached to the port. A concrete implementation will have a number of different node types. For this discussion we'll limit ourselves to the minimum needed: LAM, APP, DUP, SUP, ERA, LAZ, SUB

### Port structure

- **Triangles** (LAM, APP, SUP, DUP, LAZ) have 3 ports:
  - One **principal port** at the vertex — used for inter-node interactions
  - Two **auxiliary ports** on the same edge (the base) — connect to other nodes
- **Non-triangles** (ERA) have a single port
- **Aux port polarity** indicates the polarity of the node type it connects to

### Edge model

Edges connect ports. There are three kinds of connection:

- **Principal ↔ principal:** opposite polarity. These are the interaction edges — the redexes of the calculus.
- **Aux ↔ principal:** same polarity. An aux port of polarity P connects to a node of polarity P. This is the rule the aux polarity column of the node table states. Example: LAZ's negative aux port connects to the negative DUP or APP.
- **Aux ↔ aux:** opposite polarity. Each aux port's polarity matches the polarity of the node at the other end of the connection, so the two aux ports that meet are always of opposite polarity. Example: in APP/LAM, LAM's negative aux port meets APP's positive aux port.

ERA is an atom with both polarities and may connect to any port.

The single exception to this model is the lazy-DUP back edge (see LAZ Structure and Semantics): a DUP's negative aux ports point back at the positive LAZ.

## Node types

| Node | Polarity | Aux port 1 | Aux port 2 |
|------|----------|-----------|-----------|
| **LAM** | positive | negative | positive |
| **APP** | negative | positive | negative |
| **SUP** | positive | positive | positive |
| **DUP** | negative | negative | negative |
| **LAZ** | positive | negative | positive |
| **SUB** | negative | negative | positive |
| **ERA** | both | — | — |

### SUB Structure and Semantics

SUB deserves a special note. In [HVM](https://github.com/HigherOrderCO/HVM4/tree/main), a SUB node is just an empty location for a positive value to be moved into in the future. In this scheme, a SUB node may be empty, but it may also be a deferred redex — it stores a pair of terms waiting to be reduced. One or both of the terms in the deferred redex will eventually circle back and point to the SUB node. Or rather the location that holds it. This breaks the "rules" of Interaction Combinators because two nodes point to a single location. In a sense, SUB nodes like this are not part of the network being reduced. They're a trick to efficiently store redex pairs that are waiting for data before they can be reduced.

### LAZ Structure and Semantics

In a sense, LAZ nodes are a dual to SUB nodes in that they also defer a redex. In this case, until the result of that redex is needed. A LAZ node will appear in a location where the value produced by the reduction will appear. Where a SUB node is negative, the LAZ node is positive. It will have two nodes pointing to it. A LAZ node may appear in one of two forms; a deferred DUP or a deferred APP. In the APP case, the negative port of the LAZ points to an APP node. That node might be the head of a spine of APP nodes where the final one will point back at the LAZ node. In this case, there will be a single incoming edge from another node also pointing to the LAZ node. In the DUP variant, The negative port of the LAZ will point to a DUP and then each port of the DUP will point back to the LAZ node. These back edges are a declared exception to the aux port polarity rule: the DUP's aux ports are negative, but the LAZ node is positive. They are structural to the deferred-DUP layout — they give the thunk its self-referential shape — and are not treated as ordinary network connections subject to that rule. In the graphs below, these back edges are eliminated and the two edges coming from the nodes expecting the copies will point directly to the LAZ node.

## Interaction rules

Each rule is a subgraph with a **Before** case (the redex) and an **After** case (the reduct). We'll cover the standard Interaction Combinator rules first before the ones added for this scheme.

### ERA/(APP/LAM/DUP/SUP)

![ERALAM](interactions/ERALAM.svg)

- **Before:** ERA connects to LAM principal. LAM aux ports carry `x`, `y`.
- **After:** ERA → `x`, ERA → `y`.

### SUB/ERA

![SUBNUL](interactions/SUBNUL.svg)

- **Before:** SUB principal connects to ERA. SUB aux ports carry `a`, `b`.
- **After:** `a → ERA`, `b → ERA`.

### ERA/LAZ DUP

![ERALAZDUP1](interactions/ERALAZDUP1.svg)

- **Before:** ERA and `a` each connect to the LAZ principal — as two location pointers (a LAZ/DUP thunk can have two location pointers to it). The LAZ aux ports connect to the DUP and `x`.
- **After:** ERA's connection becomes a port edge to one of the DUP's aux ports — either aux works, since ERA is polarity-blind (E0 is legal on any port). The LAZ, DUP, `x`, and `a`'s pointer at the LAZ all survive. If 'a' is then also interacted with ERA, then the LAZ and DUP nodes are erased and ERA is interacted with 'x'. If instead, 'a' forces the DUP, then 'x' is just interacted with 'a' and no DUP operation takes place.

### ERA/LAZ APP

![ERALAZOP](interactions/ERALAZOP.svg)

- **Before:** ERA connects to LAZ principal. LAZ aux ports connect to APP and `v` (looping back to LAZ through APP).
- **After:** ERA connects to `v`. ERA connects to APP. The port holding the LAZ term has been updated to hold the ERA term.
Note that the APP could actually be a spine of APP nodes with the last one linking back to the LAZ.

### APP/LAM

![APPLAM](interactions/APPLAM.svg)

- **Before:** APP principal connects to LAM principal. APP aux ports carry `a`, `b`. LAM aux ports carry `x`, `y`.
- **After:** Direct `a → x`, `b → y` passthrough.
This is the standard elimination interaction.

### `APP/SUP`

![NEGSUP1](interactions/NEGSUP1.svg)
![NEGSUP](interactions/NEGSUP.svg)

- **Before:** APP principal connects to SUP principal. APP aux ports carry `a`, `b`. SUP aux ports carry `x`, `y`.
- **After (x=ERA):** the SUP and the ERA on its aux port are consumed; the other aux terminal `y` rewires to the APP principal.
- **After:** The only live edge is SUP principal ↔ `b`. SUP aux ports connect to two LAZ nodes; each LAZ's negative aux port points at its own thunk APP (`Z.α₁ → A.π` — a thunk edge, not a live redex), and each LAZ's other aux port connects to `x`/`y`. Each thunk APP's back-port points back at the LAZ that points at it, and its remaining aux port points at the LAZ of the shared LAZy DUP — both are location pointers, not port edges — and the LAZy DUP (one LAZ plus one DUP that is not forced) connects to `a`.
If one of the ports of the SUP node has an ERA, this just becomes an interaction betweent the APP node and the other port. Otherwise, we see the first introduction of a LAZy DUP node and LAZy APP nodes. The DUP is not forced until one of the values is needed. And the neither of APPs is forced until their values are needed. When they're forced, they'll in turn force the DUP. The forcing of a chain of LAZ interactions will be covered later.


### DUP/LAM

![DUPLAM](interactions/DUPLAM.svg)

- **Before:** DUP principal connects to LAM principal. DUP aux ports carry `x` (α₁), `y` (α₂). LAM aux ports carry `b` (α₁, the binder side), `a` (α₂, the body side).
- **After:** `x` connects to the principal of a new LAM (the copy side) and `y` to the principal of a second new LAM (the source side). The new LAMs' aux ports carry the closure's terminals: the copy side holds `a*` (α₂) and `b*` (α₁), the source side holds `a` (α₂) and `b` (α₁) — the same port indices as in the Before. The closure was copied in bulk: `b`'s subtree first, then `a`, with already-visited nodes shared, not re-copied. Each node encountered outside the copied closure gets its own LAZy DUP (a LAZ plus one DUP that is not forced, joined by the thunk edge `Z.α₁—D.π`): the outside node itself survives and rides the LAZ's other aux port, while the source side and the copy side reference the shared thunk through location pointers (in the implementation these route through the DUP's aux ports, which hold location pointers to the LAZ). Multiple outside nodes each get the same treatment, one LAZy DUP each.
This is the interaction that enables the elimination of labels. Instead of copying the "body" of the LAM (the network rooted at its positive port) incrementally, it is copied in bulk. This is done by recursively walking the network and creating a duplicate. The recursion bottoms out when a node it's already visited is encountered again, or when a SUB node is encountered that is "outside" the network. In other words, hasn't been visited yet. Notice that the negative port of the LAM is considered to be "inside" the network. When a SUB node outside the network is encountered, a LAZ DUP is created and the source network is modified to point to one of new DUP's ports, while the new network points to the other. There may be multiple SUB nodes like this encountered in the copy and all get the same treatment. (Naturally, this is the part where things could go off the rails, so this needs to be proven very carefully.)

#### DUP/SUP

![DUPSUP](interactions/DUPSUP.svg)

- **Before:** DUP principal connects to SUP principal. DUP aux ports carry `a`, `b`. SUP aux ports carry `x`, `y`.
- **After:** `a` connects to a new SUP. `b` connects to a new SUP. Each new SUP's aux ports are location pointers — not port edges — to the two LAZ nodes (`α₁` to the first LAZ, `α₂` to the second), whose chains route to `x`, `y`: each LAZ's negative aux port connects to its DUP, and its other aux port connects to the respective `x`/`y` terminal. The DUP's aux ports are left free — the DUPs are not forced.

### (APP/DUP)/LAZ DUP

![NEGLAZDUP](interactions/NEGLAZDUP.svg)

- **Before:** APP/DUP principal connects to LAZ. `a`, `b` connect to APP/DUP aux ports. LAZ aux ports connect to DUP and `x`.
- **After:** `x` connects to DUP principal. DUP aux ports connect to an empty SUB and the APP/DUP principal.

### APP/LAZ

![NEGLAZOP](interactions/NEGLAZOP.svg)

- **Before:** APP 1 principal connects to LAZ. LAZ aux ports connect to APP 2 and `v`.
- **After:** APP 2 principal connects to `v` and its aux ports connect to `c` and a new SUB. The new SUB is not bare: its α₁ port connects to APP 1's principal (APP 1 survives, its aux ports still carrying `a`, `b`), and its α₂ port holds a location pointer back to the SUB node. When APP 2—`v` reduces, the resulting positive value is placed in the location holding the SUB term, and the deferred redex the SUB pointed to — APP 1 and the value — is queued up to be reduced (see SUB/(LAM/SUP)).

### SUB/(LAM/SUP)

![SUBPOS](interactions/SUBPOS.svg)

- **Before:** 'a' is waiting for 'x' to interact with.
- **After:** 'a' and 'x' interact
