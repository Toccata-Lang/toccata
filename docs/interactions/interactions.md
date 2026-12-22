# Interaction Calculus

## Formalism

This calculus is based on **interaction nets**. Each node has a polarity (positive or negative). Interactions only occur between one positive node and one negative node at their **principal ports**.

### Port structure

- **Triangles** (LAM, APP, SUP, DUP, LAZ) have 3 ports:
  - One **principal port** at the vertex — used for inter-node interactions
  - Two **auxiliary ports** on the same edge (the base) — connect to other nodes
- **Non-triangles** (NUL, ERA, #) have a single port
- **Aux port polarity** indicates the polarity of the node type it connects to

### Wildcards

| Wildcard | Resolves to |
| -------- | ----------- |
| `*`      | OPX, OPY, or APP |
| `op`     | OPX or OPY |
| empty triangle | APP, OPX, OPY, or DUP |

## Node types

| Node | Polarity | Aux port 1 | Aux port 2 |
| ---- | -------- | ---------- | ---------- |
| **LAM** | positive | negative | positive |
| **APP** | negative | positive | negative |
| **SUP** | positive | positive | positive |
| **DUP** | negative | negative | negative |
| **LAZ** | positive | negative | positive |
| **OPX** | negative | positive | negative |
| **OPY** | negative | positive | negative |
| **NUL** | positive | — | — |
| **ERA** | negative | — | — |
| **#** | positive | — | — |

## Interaction rules

Each rule is a subgraph with cases (numeric subscripts). Within a subgraph, cases are independent configurations — the subscripts are arbitrary labels with no implied ordering.

### Rules

- [APP/LAM](#app-lam)
- [ERA/LAM](#era-lam)
- [APP/NUL](#app-nul)
- [APP/VAL](#app-val)
- [SUB/NUL](#sub-nul)
- [SUB/POS](#sub-pos)
- [OP/NUL](#op-nul)
- [OPX/NUM](#opx-num)
- [OPY/NUM](#opy-num)
- [*/SUP](#neg-sup)
- [ERA/SUP](#era-sup)
- [DUP/NUL](#dup-nul)
- [DUP/NUM](#dup-num)
- [DUP/LAM](#dup-lam)
- [DUP/SUP](#dup-sup)
- [ERA/LAZ DUP](#era-laz-dup)
- [(APP/OPX/OPY/DUP)/LAZ DUP](#neg-laz-dup)
- [ERA/LAZ (APP/OP)](#era-laz-op)
- [(APP/OP)/LAZ (APP/OP)](#neg-laz-op)

<a id="app-lam"></a>
### APP/LAM

![APPLAM.svg](APPLAM.svg)

- **Before:** APP principal connects to LAM principal. APP aux ports carry `a`, `b`. LAM aux ports carry `x`, `y`.
- **After:** Direct `a → x`, `b → y` passthrough.

<a id="era-lam"></a>
### ERA/LAM

![ERALAM.svg](ERALAM.svg)

- **Before:** ERA connects to LAM principal. LAM aux ports carry `x`, `y`.
- **After:** ERA → `x`, NUL → `y`.

<a id="app-nul"></a>
### APP/NUL

![APPNUL.svg](APPNUL.svg)

- **Before:** APP principal connects to NUL. APP aux ports carry `a`, `b`.
- **After:** `a → NUL`, `b → ERA`.

<a id="app-val"></a>
### APP/VAL

![APPVAL.svg](APPVAL.svg)

- **Before (refs=1):** APP principal connects to a VAL box solely owned by this redex (`refs=1`); the box's `trmLoc` cell holds the closure term `t`. APP aux ports carry `a`, `b`. The single-reference path swaps the boxed term out and re-dispatches the APP against it.

![APPVAL2.svg](APPVAL2.svg)

- **Before (refs>1):** APP principal connects to a VAL box shared with other holders (shown as `refs=2`); the box's `trmLoc` cell holds the closure term `t`. APP aux ports carry `a`, `b`. The multi-reference path gives this application a structural copy of the boxed network; the original stays for the other holders.

<a id="sub-nul"></a>
### SUB/NUL

![SUBNUL.svg](SUBNUL.svg)

- **Before:** Unnamed circle node connects to NUL. Circle aux ports carry `a`, `b`.
- **After:** `a → NUL`, `b → ERA`.

<a id="sub-pos"></a>
### SUB/POS

![SUBPOS.svg](SUBPOS.svg)

- **Before:** SUB principal connects to POS (leaf `x`). SUB aux ports carry `a`, `b`.
- **After:** `a → NUL`, `b → ERA`.

<a id="op-nul"></a>
### OP/NUL

![OPNUL.svg](OPNUL.svg)

- **Before:** `op` wildcard principal connects to NUL. `op` aux ports carry `a`, `b`.
- **After:** `a → NUL`, `b → ERA`.

<a id="opx-num"></a>
### OPX/NUM

![OPXNUM.svg](OPXNUM.svg)

- **Before:** OPX principal connects to `#`. OPX aux ports carry `a`, `b`.
- **After:** `#` connects to OPY. OPY aux ports carry `#`, `b`. OPY principal connects to `a`.

<a id="opy-num"></a>
### OPY/NUM

![OPYNUM.svg](OPYNUM.svg)

- **Before:** OPY principal connects to `#2`. OPY aux ports carry `#1`, `b`.
- **After:** `b` connects to result `#1 op #2`.

<a id="neg-sup"></a>
### */SUP

![NEGSUP.svg](NEGSUP.svg)
![NEGSUP1.svg](NEGSUP1.svg)
![NEGSUP2.svg](NEGSUP2.svg)

- **Before:** `*` wildcard principal connects to SUP principal. `*` aux ports carry `a`, `b`. SUP aux ports carry `x`, `y`.
- **After:** SUP principal connects to `b`. SUP aux ports connect to two `*` wildcards. Each `*` aux port connects to LAZ principal. LAZ aux ports connect to DUP and `a`/`b`. `*` other aux ports connect to `x`/`y`.
- **After (x=NUL):** SUP aux port carries NUL. `*` principal connects directly to `y`.
- **After (y=NUL):** SUP aux port carries NUL. `*` principal connects directly to `x`.

<a id="era-sup"></a>
### ERA/SUP

![ERASUP.svg](ERASUP.svg)

- **Before:** ERA connects to SUP principal. SUP aux ports carry `x`, `y`.
- **After:** Two ERAs connect to `x` and `y`.

<a id="dup-nul"></a>
### DUP/NUL

![DUPNUL.svg](DUPNUL.svg)

- **Before:** DUP principal connects to NUL. DUP aux ports carry `a`, `b`.
- **After:** `a → NUL`, `b → NUL`.

<a id="dup-num"></a>
### DUP/NUM

![DUPNUM.svg](DUPNUM.svg)

- **Before:** DUP principal connects to `#`. DUP aux ports carry `a`, `b`.
- **After:** `a → #`, `b → #`.

<a id="dup-lam"></a>
### DUP/LAM

![DUPLAM.svg](DUPLAM.svg)

- **Before:** DUP principal connects to LAM principal. DUP aux ports carry `a`, `b`. LAM aux ports carry `x`, `y`.
- **After:** `a`, `b` each connect to a LAM. LAM aux ports connect to SUP. SUP principal connects to `x`. LAZ aux ports connect to DUP and `y`.

<a id="dup-sup"></a>
### DUP/SUP

![DUPSUP.svg](DUPSUP.svg)

- **Before (n):** `D_n` principal connects to `S_n` principal. DUP aux ports carry `a`, `b`. SUP aux ports carry `x`, `y`.
- **After (m,n):** `D_m` principal connects to `S_n` principal. DUP aux ports carry `a`, `b`. SUP aux ports carry `x`, `y`.
- **After (cont, m,n):** `a`, `b` each connect to an `S_n`. Each `S_n` aux ports connect to LAZ and DUP chains routing to `x`, `y`.

<a id="era-laz-dup"></a>
### ERA/LAZ DUP

![ERALAZDUP1.svg](ERALAZDUP1.svg)

- **Before:** ERA connects to LAZ principal. `a` connects to LAZ principal. LAZ aux ports connect to `D` and `x`.
- **After:** Empty triangle principal connects to LAZ. `a`, `b` connect to empty triangle aux ports. `c` connects to LAZ principal. LAZ aux ports connect to `D` and `x`.

<a id="neg-laz-dup"></a>
### (APP/OPX/OPY/DUP)/LAZ DUP

![NEGLAZDUP.svg](NEGLAZDUP.svg)

- **Before:** Empty triangle principal connects to LAZ. `a`, `b` connect to empty triangle aux ports. `c` connects to LAZ principal. LAZ aux ports connect to `D` and `x`.
- **After:** `x` connects to DUP principal. DUP aux ports connect to `c` and empty triangle principal. Empty triangle aux ports connect to `a`, `b`.

<a id="era-laz-op"></a>
### ERA/LAZ (APP/OP)

![ERALAZOP.svg](ERALAZOP.svg)

- **Before:** ERA connects to LAZ principal. LAZ aux ports connect to `*` wildcard and `x`. `*` aux ports carry `a`, `b` with a loop back to LAZ principal.
- **After:** Two ERAs connect to `x` and ERA. NUL connects to `*` wildcard principal. `*` aux ports carry `a`, `b`. `a` connects to ERA.

<a id="neg-laz-op"></a>
### (APP/OP)/LAZ (APP/OP)

![NEGLAZOP.svg](NEGLAZOP.svg)

- **Before:** Empty triangle principal connects to LAZ. LAZ aux ports connect to `*` wildcard and `x`. `*` aux ports carry `c`, `d` with `d` looping back to LAZ principal.
- **After:** `x` connects to `*` wildcard principal. `*` aux ports carry `c`, `d`. Empty triangle principal connects to `d`. Empty triangle aux ports carry `a`, `b`.
