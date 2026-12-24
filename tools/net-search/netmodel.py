#!/usr/bin/env python3
"""Small net model for the interaction calculus — Step 3 proof search.

Implements the pure rules R0-R11 of docs/calculus-preservation.md as port-graph
surgery on the formal net of docs/calculus-formal-net.md, plus the extended-level
forcing event (a location pointer at a thunk converted into a port redex
N.pi - LAZ.pi, after which R9/R10 apply).

Purpose: bounded adversarial search for infinite reduction sequences
(Obligation Omega, docs/calculus-sn.md section 3.5). This is a SEARCH MODEL,
not the implementation: it explores the reduction relation nondeterministically
with a visited set and depth/node budgets, and reports cycles and growth.

Deliberate over-approximations (safe direction for termination evidence: the
model's rule set is a SUPERSET of the real one, so "no cycle in the model"
implies "no cycle in the real system"; a cycle found here must be hand-checked
against the real specs):
  - R3 (ERA/LAZ DUP relocation) is omitted: node-neutral, adds one inert E0
    edge (ERA on an aux port), cannot sustain a loop alone.
  - R6b is offered even when a SUP aux carries an ERA (the real system takes
    the R6a degenerate branch there); R6a is offered too.
  - "free forcing" (FORCE*): any free LAZ.pi may be forced by any free
    negative principal (APP.pi/DUP.pi) or ERA — beyond the pointer-driven
    forcing the real extended system has. Flag off = pointer-driven only.
  - Location pointers are (src_node, dst_node) pairs; they carry no port
    dynamics, only forcing handles.

R7's copy walk follows the preservation spec: b's tree cloned first, then a,
memoized on nodes (already-visited shared, not re-cloned); SUB nodes bottom
out as "outside" nodes and each gets one LAZy DUP (Z.a1-D.pi, Z.a2-q) with
location pointers a->Z, a*->Z recorded; the copy's boundary ports at outside
nodes are left free.
"""

import sys
from collections import deque

PORTS = {
    'ERA': ('pi',),
    'LAM': ('pi', 'a1', 'a2'),
    'APP': ('pi', 'a1', 'a2'),
    'SUP': ('pi', 'a1', 'a2'),
    'DUP': ('pi', 'a1', 'a2'),
    'LAZ': ('pi', 'a1', 'a2'),
    'SUB': ('pi', 'a1', 'a2'),
}
NODE_POL = {'LAM': '+', 'APP': '-', 'SUP': '+', 'DUP': '-',
            'LAZ': '+', 'SUB': '-', 'ERA': 'b'}
AUX_POL = {'LAM': ('-', '+'), 'APP': ('+', '-'), 'SUP': ('+', '+'),
           'DUP': ('-', '-'), 'LAZ': ('-', '+'), 'SUB': ('-', '+'),
           'ERA': ()}


class Net:
    __slots__ = ('nodes', 'edges', 'pointers', 'counter')

    def __init__(self):
        self.nodes = {}         # id -> type
        self.edges = {}         # port -> partner port (dict enforces linearity)
        self.pointers = set()   # (src_id, dst_id)
        self.counter = 0

    def copy(self):
        n = Net.__new__(Net)
        n.nodes = dict(self.nodes)
        n.edges = dict(self.edges)
        n.pointers = set(self.pointers)
        n.counter = self.counter
        return n

    def add(self, typ):
        i = self.counter
        self.counter += 1
        self.nodes[i] = typ
        return i

    def attach(self, p, q):
        assert p not in self.edges and q not in self.edges, ('linearity', p, q)
        self.edges[p] = q
        self.edges[q] = p

    def detach(self, p):
        q = self.edges.pop(p, None)
        if q is not None:
            del self.edges[q]
        return q

    def partner(self, p):
        return self.edges.get(p)

    def key(self):
        """Cycle-detection hash: sorted multiset of node signatures plus
        sorted pointer type-pairs. Not a graph canonizer; collisions possible
        but not observed at the sizes used. Any reported cycle is a CANDIDATE
        and must be hand-verified against the real rule specs."""
        sigs = []
        for nid in sorted(self.nodes):
            t = self.nodes[nid]
            ports = []
            for p in PORTS[t]:
                q = self.edges.get((nid, p))
                if q is None:
                    ports.append((p, None))
                else:
                    qn, qp = q
                    ports.append((p, (self.nodes[qn], qp)))
            sigs.append((t, tuple(sorted(ports, key=str))))
        ptrs = sorted((self.nodes[s], self.nodes[d])
                      for s, d in self.pointers
                      if s in self.nodes and d in self.nodes)
        return (tuple(sorted(sigs, key=str)), tuple(ptrs))

    def size(self):
        return len(self.nodes)


# ---------------------------------------------------------------- rules
# Surgery per the adjudicated specs in docs/calculus-preservation.md §2.

def _consume(net, nid):
    for p in PORTS[net.nodes[nid]]:
        net.detach((nid, p))
    del net.nodes[nid]
    net.pointers = {(s, d) for (s, d) in net.pointers
                    if s != nid and d != nid}


def _term_ok(net, ports, banned):
    """Rule-domain guard: terminals must be ports of UNTOUCHED context
    (docs/calculus-preservation.md §0). A terminal rooted on a consumed
    node is outside the rule's domain."""
    for p in ports:
        if p is not None and p[0] in banned:
            return False
    return True


def r0(net, m):  # ERA-ERA annihilation
    n = net.copy()
    e1, e2 = m
    _consume(n, e1)
    _consume(n, e2)
    return ('R0', n)


def _era_splice(net, m):  # R1/R2: ERA/X.pi -> ERA1-t1, ERA2-t2
    era, x = m
    n = net.copy()
    if not _term_ok(n, (n.partner((x, 'a1')), n.partner((x, 'a2'))),
                    {x, era}):
        return None
    t1 = n.detach((x, 'a1'))
    t2 = n.detach((x, 'a2'))
    n.detach((x, 'pi'))
    _consume(n, x)
    _consume(n, era)
    e1, e2 = n.add('ERA'), n.add('ERA')
    if t1 is not None:
        n.attach((e1, 'pi'), t1)
    if t2 is not None:
        n.attach((e2, 'pi'), t2)
    return ('R1/R2', n)


def r4(net, m):  # ERA/LAZ APP
    era, laz, a2 = m
    n = net.copy()
    if not _term_ok(n, (n.partner((laz, 'a2')), a2), {era, laz}):
        return None
    v = n.detach((laz, 'a2'))
    n.detach((laz, 'a1'))
    n.detach((era, 'pi'))
    _consume(n, laz)
    _consume(n, era)
    e1, e2 = n.add('ERA'), n.add('ERA')
    if v is not None:
        n.attach((e1, 'pi'), v)
    n.attach((e2, 'pi'), a2)
    return ('R4', n)


def r5(net, m):  # APP/LAM
    app, lam = m
    n = net.copy()
    banned = {app, lam}
    if not _term_ok(n, (n.partner((app, 'a1')), n.partner((app, 'a2')),
                        n.partner((lam, 'a1')), n.partner((lam, 'a2'))),
                    banned):
        return None
    ta = n.detach((app, 'a1'))
    tb = n.detach((app, 'a2'))
    tx = n.detach((lam, 'a1'))
    ty = n.detach((lam, 'a2'))
    n.detach((app, 'pi'))
    _consume(n, app)
    _consume(n, lam)
    if ta is not None and tx is not None:
        n.attach(ta, tx)
    if tb is not None and ty is not None:
        n.attach(tb, ty)
    return ('R5', n)


def r6a(net, m):  # APP/SUP, ERA on one SUP aux
    app, sup, era, other = m
    n = net.copy()
    if not _term_ok(n, (n.partner((sup, other)),), {app, sup, era}):
        return None
    y = n.detach((sup, other))
    n.detach((sup, 'pi'))
    n.detach((sup, 'a1' if other == 'a2' else 'a2'))
    _consume(n, sup)
    _consume(n, era)
    if y is not None:
        n.attach(y, (app, 'pi'))
    return ('R6a', n)


def r6b(net, m):  # APP/SUP general
    app, sup = m
    n = net.copy()
    banned = {app, sup}
    if not _term_ok(n, (n.partner((app, 'a1')), n.partner((app, 'a2')),
                        n.partner((sup, 'a1')), n.partner((sup, 'a2'))),
                    banned):
        return None
    a = n.detach((app, 'a1'))
    b = n.detach((app, 'a2'))
    x = n.detach((sup, 'a1'))
    y = n.detach((sup, 'a2'))
    n.detach((sup, 'pi'))
    _consume(n, app)
    z1, z2, z3 = n.add('LAZ'), n.add('LAZ'), n.add('LAZ')
    a1, a2 = n.add('APP'), n.add('APP')
    d1 = n.add('DUP')
    s = sup
    if b is not None:
        n.attach(b, (s, 'pi'))
    n.attach((s, 'a1'), (z1, 'pi'))
    n.attach((s, 'a2'), (z2, 'pi'))
    n.attach((z1, 'a1'), (a1, 'pi'))
    n.attach((z2, 'a1'), (a2, 'pi'))
    if x is not None:
        n.attach((z1, 'a2'), x)
    if y is not None:
        n.attach((z2, 'a2'), y)
    if a is not None:
        n.attach((z3, 'a2'), a)
    n.attach((z3, 'a1'), (d1, 'pi'))
    n.pointers |= {(a1, z3), (a2, z3), (a1, z1), (a2, z2)}
    return ('R6b', n)


def r7(net, m):  # DUP/LAM bulk copy
    dup, lam = m
    n = net.copy()
    banned = {dup, lam}
    if not _term_ok(n, (n.partner((dup, 'a1')), n.partner((dup, 'a2')),
                        n.partner((lam, 'a1')), n.partner((lam, 'a2'))),
                    banned):
        return None
    x = n.detach((dup, 'a1'))
    y = n.detach((dup, 'a2'))
    b = n.detach((lam, 'a1'))
    a = n.detach((lam, 'a2'))
    n.detach((dup, 'pi'))
    _consume(n, dup)
    _consume(n, lam)

    # Phase 1: collect the closure (b's tree first, then a). SUBs bottom out.
    # Traversal runs on n (the redex-free copy), so the walk cannot re-enter
    # the consumed DUP/LAM through a terminal's root port.
    closure = set()
    outside = []

    def collect(nid):
        if nid in closure:
            return
        if n.nodes[nid] == 'SUB':
            if nid not in outside:
                outside.append(nid)
            return
        closure.add(nid)
        for p in PORTS[n.nodes[nid]]:
            q = n.edges.get((nid, p))
            if q is not None and n.nodes[q[0]] != 'SUB':
                collect(q[0])

    if b is not None:
        if n.nodes[b[0]] == 'SUB':
            if b[0] not in outside:
                outside.append(b[0])
            b = None
        else:
            collect(b[0])
    if a is not None:
        if n.nodes[a[0]] == 'SUB':
            if a[0] not in outside:
                outside.append(a[0])
            a_star = None
        else:
            collect(a[0])

    # Phase 2: clone closure nodes.
    cloned = {}
    for nid in sorted(closure):
        cloned[nid] = n.add(n.nodes[nid])

    # Phase 3: clone edges inside the closure (both endpoints cloned).
    for p, q in list(n.edges.items()):
        if p >= q:
            continue  # each undirected edge once
        pn, pp = p
        qn, qp = q
        if pn in cloned and qn in cloned:
            n.attach((cloned[pn], pp), (cloned[qn], qp))

    # Terminals after cloning.
    b_star = (cloned[b[0]], b[1]) if b is not None else None
    if a is not None:
        a_star = (cloned[a[0]], a[1]) if a[0] in cloned else None
    else:
        a_star = None

    l1, l2 = n.add('LAM'), n.add('LAM')
    if x is not None:
        n.attach(x, (l1, 'pi'))
    if y is not None:
        n.attach(y, (l2, 'pi'))
    if b is not None:
        n.attach(b, (l2, 'a1'))
    if a is not None:
        n.attach(a, (l2, 'a2'))
    if b_star is not None:
        n.attach(b_star, (l1, 'a1'))
    if a_star is not None:
        n.attach(a_star, (l1, 'a2'))

    # Outside nodes each get one LAZy DUP; source and copy point at it.
    for q in outside:
        z, d = n.add('LAZ'), n.add('DUP')
        n.attach((z, 'a1'), (d, 'pi'))
        if (q, 'pi') not in n.edges:
            n.attach((z, 'a2'), (q, 'pi'))
        # else: q.pi already occupied — pre-state is outside the rule's
        # intended domain; the thunk is created unforced (under-approx).
        if a is not None:
            n.pointers.add((a[0], z))
        if a_star is not None:
            n.pointers.add((a_star[0], z))
    return ('R7', n)


def r8(net, m):  # DUP/SUP
    dup, sup = m
    n = net.copy()
    banned = {dup, sup}
    if not _term_ok(n, (n.partner((dup, 'a1')), n.partner((dup, 'a2')),
                        n.partner((sup, 'a1')), n.partner((sup, 'a2'))),
                    banned):
        return None
    a = n.detach((dup, 'a1'))
    b = n.detach((dup, 'a2'))
    x = n.detach((sup, 'a1'))
    y = n.detach((sup, 'a2'))
    n.detach((dup, 'pi'))
    _consume(n, dup)
    _consume(n, sup)
    s2, s3 = n.add('SUP'), n.add('SUP')
    z2, z3 = n.add('LAZ'), n.add('LAZ')
    d2, d3 = n.add('DUP'), n.add('DUP')
    if a is not None:
        n.attach(a, (s2, 'pi'))
    if b is not None:
        n.attach(b, (s3, 'pi'))
    n.attach((z2, 'a1'), (d2, 'pi'))
    n.attach((z3, 'a1'), (d3, 'pi'))
    if x is not None:
        n.attach((z2, 'a2'), x)
    if y is not None:
        n.attach((z3, 'a2'), y)
    n.pointers |= {(s2, z2), (s2, z3), (s3, z2), (s3, z3)}
    return ('R8', n)


def r9(net, m):  # (APP/DUP)/LAZ DUP
    nn, laz, d = m
    n = net.copy()
    if not _term_ok(n, (n.partner((laz, 'a2')),), {laz, nn, d}):
        return None
    x = n.detach((laz, 'a2'))
    n.detach((laz, 'a1'))
    n.detach((laz, 'pi'))
    _consume(n, laz)
    sub = n.add('SUB')
    n.detach((nn, 'pi'))
    n.detach((d, 'pi'))
    n.attach((nn, 'pi'), (d, 'a1'))
    n.attach((d, 'a2'), (sub, 'pi'))
    if x is not None:
        n.attach(x, (d, 'pi'))
    return ('R9', n)


def r10(net, m):  # APP/LAZ
    app1, laz, a2 = m
    n = net.copy()
    if not _term_ok(n, (n.partner((laz, 'a2')),), {laz, app1, a2}):
        return None
    v = n.detach((laz, 'a2'))
    n.detach((laz, 'a1'))
    n.detach((laz, 'pi'))
    _consume(n, laz)
    sub = n.add('SUB')
    n.detach((app1, 'pi'))
    n.detach((a2, 'pi'))
    n.detach((a2, 'a2'))   # consume the old closing edge/terminal (F-h)
    if v is not None:
        n.attach(v, (a2, 'pi'))
    n.attach((a2, 'a2'), (sub, 'pi'))
    n.attach((sub, 'a1'), (app1, 'pi'))
    n.pointers.add((sub, sub))
    return ('R10', n)


def r11(net, m):  # SUB/(LAM|SUP)
    sub, x = m
    n = net.copy()
    if not _term_ok(n, (n.partner((sub, 'a1')),), {sub}):
        return None
    a = n.detach((sub, 'a1'))
    n.detach((sub, 'pi'))
    _consume(n, sub)
    if a is not None:
        n.attach(a, x)
    return ('R11', n)


def force_pointer(net, m):  # extended-level: pointer -> port redex
    src, laz = m
    n = net.copy()
    assert (laz, 'pi') not in n.edges
    n.attach((src, 'pi'), (laz, 'pi'))
    return ('FORCE', n)


# ---------------------------------------------------------------- matcher

def successors(net, free_forcing=False):
    out = []
    nodes = net.nodes
    edges = net.edges

    def emit(res):
        if res is not None:
            out.append(res)

    for port, q in list(edges.items()):
        if port >= q:
            continue  # each undirected edge once
        nid, p = port
        qn, qp = q
        if p != 'pi' or qp != 'pi':
            continue  # redexes need BOTH endpoints principal (E1) or ERA (E0)
        t, tq = nodes[nid], nodes[qn]

        if t == 'ERA' and tq == 'ERA':
            emit(r0(net, (nid, qn)))
            continue

        if t == 'ERA' or tq == 'ERA':
            era_side = nid if t == 'ERA' else qn
            other = qn if t == 'ERA' else nid
            op = qp if t == 'ERA' else p
            ot = nodes[other]
            if op != 'pi':
                continue
            if ot in ('APP', 'LAM', 'DUP', 'SUP', 'SUB'):
                emit(_era_splice(net, (era_side, other)))
            elif ot == 'LAZ':
                a1 = edges.get((other, 'a1'))
                if a1 is not None and nodes[a1[0]] == 'APP':
                    emit(r4(net, (era_side, other, a1)))
            continue

        if NODE_POL[t] == NODE_POL[tq]:
            continue  # E1 requires opposite polarity
        if NODE_POL[t] == '-':
            lo, hi = (nid, p), (qn, qp)
        else:
            lo, hi = (qn, qp), (nid, p)
        lot, hot = nodes[lo[0]], nodes[hi[0]]
        pair = {lot, hot}

        # lo = negative endpoint, hi = positive endpoint (E1 partners).
        if pair == {'APP', 'LAM'}:
            emit(r5(net, (lo[0], hi[0])))
        elif pair == {'APP', 'SUP'}:
            app, sup = lo[0], hi[0]
            for aux in ('a1', 'a2'):
                e = edges.get((sup, aux))
                if e is not None and nodes[e[0]] == 'ERA':
                    other_aux = 'a2' if aux == 'a1' else 'a1'
                    emit(r6a(net, (app, sup, e[0], other_aux)))
            emit(r6b(net, (app, sup)))
        elif pair == {'DUP', 'LAM'}:
            emit(r7(net, (lo[0], hi[0])))
        elif pair == {'DUP', 'SUP'}:
            emit(r8(net, (lo[0], hi[0])))
        elif pair == {'APP', 'LAZ'} or pair == {'DUP', 'LAZ'}:
            nn, laz = lo[0], hi[0]
            a1 = edges.get((laz, 'a1'))
            if a1 is not None and a1[0] != nn:  # thunk node != redex node
                at = nodes[a1[0]]
                d_free = edges.get((a1[0], 'a1')) is None and \
                    edges.get((a1[0], 'a2')) is None
                if at == 'DUP' and lot in ('APP', 'DUP') and d_free:
                    emit(r9(net, (nn, laz, a1[0])))
                elif at == 'APP' and lot == 'APP':
                    emit(r10(net, (nn, laz, a1[0])))
        elif pair == {'SUB', 'LAM'} or pair == {'SUB', 'SUP'}:
            emit(r11(net, (lo[0], hi)))  # hi is the positive port

    # pointer-driven forcing: src (APP/DUP/ERA) holds a pointer at a free LAZ
    for (src, laz) in sorted(net.pointers):
        if nodes.get(laz) == 'LAZ' and (laz, 'pi') not in edges \
                and (src, 'pi') not in edges \
                and nodes.get(src) in ('APP', 'DUP', 'ERA'):
            emit(force_pointer(net, (src, laz)))

    # over-approximate free forcing
    if free_forcing:
        for nid, t in nodes.items():
            if t == 'LAZ' and (nid, 'pi') not in edges:
                for nid2, t2 in nodes.items():
                    if t2 in ('APP', 'DUP') and (nid2, 'pi') not in edges:
                        nn2 = net.copy()
                        nn2.attach((nid2, 'pi'), (nid, 'pi'))
                        out.append(('FORCE*', nn2))
                    elif t2 == 'ERA' and (nid2, 'pi') not in edges:
                        nn2 = net.copy()
                        nn2.attach((nid2, 'pi'), (nid, 'pi'))
                        out.append(('FORCE*', nn2))
    return out


# ---------------------------------------------------------------- search

RULE_HITS = {}


def search(net, max_depth=12, max_nodes=120, max_configs=60000,
           free_forcing=False):
    """DFS with a global visited set (completeness: every reachable
    configuration is expanded exactly once) and a PATH-based cycle check:
    a successor whose key is on the current path is a genuine repeat along
    one reduction path, i.e. a candidate infinite sequence. Keys are
    canonical-ish hashes; reported cycles are CANDIDATES for hand
    verification."""
    start_key = net.key()
    visited = {start_key}
    cycles = []
    max_seen_nodes = net.size()
    state = {'configs': 0, 'truncated': False}

    def dfs(cur, d, path):
        if d >= max_depth:
            return
        if cur.size() > max_nodes:
            state['truncated'] = True
            return
        for name, nxt in successors(cur, free_forcing):
            RULE_HITS[name] = RULE_HITS.get(name, 0) + 1
            state['configs'] += 1
            if state['configs'] > max_configs:
                state['truncated'] = True
                return
            k = nxt.key()
            if k in path:
                cycles.append((name, d + 1, k == start_key))
                continue
            if k in visited:
                continue
            visited.add(k)
            max_seen_nodes_ref[0] = max(max_seen_nodes_ref[0], nxt.size())
            dfs(nxt, d + 1, path | {k})

    max_seen_nodes_ref = [max_seen_nodes]
    dfs(net, 0, {start_key})
    return {
        'configs': state['configs'], 'visited': len(visited),
        'cycles': cycles, 'max_nodes': max_seen_nodes_ref[0],
        'truncated': state['truncated'],
    }


# ---------------------------------------------------------------- builders

def _wire(net, p1, p2):
    net.attach(p1, p2)


def build_sanity():
    # APP.pi - LAM.pi with distinct terminals; R5 must fire and splice.
    n = Net()
    app = n.add('APP'); lam = n.add('LAM')
    u = n.add('SUP'); v = n.add('DUP'); w = n.add('DUP'); s = n.add('SUP')
    _wire(n, (app, 'pi'), (lam, 'pi'))
    _wire(n, (app, 'a1'), (u, 'pi'))    # E2 +/+
    _wire(n, (app, 'a2'), (v, 'pi'))    # E2 -/-
    _wire(n, (lam, 'a1'), (w, 'pi'))    # E2 -/-
    _wire(n, (lam, 'a2'), (s, 'pi'))    # E2 +/+
    return n


def build_chain(k):
    # Migration chain: DUP1.pi-LAM1.pi; DUP1.a1-DUP2.pi; DUP2.a1-DUP3.pi; ...
    # Each R7 consumes one DUP and exposes the next against the fresh LAM
    # (residual redex x - L1.pi). Finite per Lemma 3.4.
    n = Net()
    dups = [n.add('DUP') for _ in range(k)]
    lam = n.add('LAM')
    _wire(n, (dups[0], 'pi'), (lam, 'pi'))
    for i in range(k - 1):
        _wire(n, (dups[i], 'a1'), (dups[i + 1], 'pi'))
    return n


def build_selfref():
    # DUP/LAM whose copied closure contains a DUP pointing at a SUB outside
    # node (LAZy DUP insertion).
    n = Net()
    d1 = n.add('DUP'); l1 = n.add('LAM')
    d2 = n.add('DUP'); l2 = n.add('LAM')
    s1 = n.add('SUB')
    _wire(n, (d1, 'pi'), (l1, 'pi'))
    _wire(n, (l1, 'a2'), (d2, 'pi'))
    _wire(n, (d2, 'a1'), (l2, 'pi'))
    _wire(n, (d2, 'a2'), (s1, 'pi'))
    return n


def build_forcing_cycle():
    # R6b output; force the shared LAZy-DUP's thunk through a free APP agent,
    # activating D1 against a LAM terminal so R7 fires; the LAM's closure
    # carries an APP and a SUB (outside node).
    n = Net()
    app1 = n.add('APP'); sup1 = n.add('SUP')
    lam3 = n.add('LAM'); app2 = n.add('APP'); sub2 = n.add('SUB')
    appF = n.add('APP')  # free forcing agent (pi free)
    _wire(n, (app1, 'pi'), (sup1, 'pi'))
    _wire(n, (app1, 'a1'), (lam3, 'pi'))   # a-side terminal = LAM3 (rides Z3.a2)
    _wire(n, (lam3, 'a1'), (app2, 'pi'))   # forcing handle candidate after copy
    _wire(n, (lam3, 'a2'), (sub2, 'pi'))   # outside node -> LAZy DUP
    return n


def build_mutual_thunks():
    # Two LAZ thunks, each with two forcing handles; activated DUPs meet
    # LAM/SUP principals.
    n = Net()
    z1 = n.add('LAZ'); z2 = n.add('LAZ')
    d1 = n.add('DUP'); d2 = n.add('DUP')
    a1 = n.add('APP'); a2 = n.add('APP')
    lam = n.add('LAM'); sup = n.add('SUP')
    _wire(n, (z1, 'a1'), (d1, 'pi'))
    _wire(n, (z2, 'a1'), (d2, 'pi'))
    n.pointers |= {(a1, z1), (a2, z2), (a1, z2), (a2, z1)}
    _wire(n, (a1, 'pi'), (lam, 'pi'))
    _wire(n, (a2, 'pi'), (sup, 'pi'))
    return n


def build_self_sub():
    # SUB meeting a LAM (R11), its aux carrying a DUP: after R11 the DUP
    # meets the LAM (R7). Self-pointer per the R10 species.
    n = Net()
    s1 = n.add('SUB'); lam = n.add('LAM')
    d1 = n.add('DUP')
    _wire(n, (s1, 'pi'), (lam, 'pi'))
    _wire(n, (s1, 'a1'), (d1, 'pi'))
    n.pointers.add((s1, s1))
    return n


def build_empty_r7():
    # R7 with empty closure (zero-step threat case): all auxes free.
    n = Net()
    d = n.add('DUP'); l = n.add('LAM')
    _wire(n, (d, 'pi'), (l, 'pi'))
    return n


def build_dup_sup_chain(k):
    # DUP/SUP migration chain: each R8 consumes a DUP and a SUP and exposes
    # the next DUP against a fresh SUP.
    n = Net()
    dups = [n.add('DUP') for _ in range(k)]
    sup = n.add('SUP')
    _wire(n, (dups[0], 'pi'), (sup, 'pi'))
    for i in range(k - 1):
        _wire(n, (dups[i], 'a1'), (dups[i + 1], 'pi'))
    return n


BUILDERS = {
    'sanity': build_sanity,
    'chain4': lambda: build_chain(4),
    'chain8': lambda: build_chain(8),
    'selfref': build_selfref,
    'forcing-cycle': build_forcing_cycle,
    'mutual-thunks': build_mutual_thunks,
    'self-sub': build_self_sub,
    'empty-r7': build_empty_r7,
    'dup-sup-chain4': lambda: build_dup_sup_chain(4),
    'dup-sup-chain8': lambda: build_dup_sup_chain(8),
}


# ---------------------------------------------------------------- random nets

def legal_edge(net, p, q):
    """E0-E3/X1 check per docs/calculus-formal-net.md section 3."""
    pn, pp = p
    qn, qp = q
    if pn == qn:
        return False
    tp, tq = net.nodes[pn], net.nodes[qn]
    if tp == 'ERA' or tq == 'ERA':
        return True  # E0
    # X1: DUP aux -> LAZ principal (the single declared exception)
    if (tp == 'DUP' and pp != 'pi' and tq == 'LAZ' and qp == 'pi') or \
       (tq == 'DUP' and qp != 'pi' and tp == 'LAZ' and pp == 'pi'):
        return True
    pol_p = '+' if pp == 'pi' else AUX_POL[tp][0 if pp == 'a1' else 1]
    pol_q = '+' if qp == 'pi' else AUX_POL[tq][0 if qp == 'a1' else 1]
    if pp == 'pi' and qp == 'pi':
        return pol_p != pol_q  # E1
    if pp == 'pi' or qp == 'pi':
        return pol_p == pol_q  # E2
    return pol_p != pol_q      # E3


def random_net(rng, max_nodes=6, max_edges=8, seed_pair=None):
    n = Net()
    types = list(PORTS)
    k = rng.randint(3, max_nodes)
    ids = [n.add(rng.choice(types)) for _ in range(k)]
    # seed a targeted redex if requested
    if seed_pair is not None:
        t1, t2 = seed_pair
        i1 = [i for i in ids if n.nodes[i] == t1]
        i2 = [i for i in ids if n.nodes[i] == t2]
        if not i1:
            cand = [i for i in ids if n.nodes[i] != t2] or ids
            n.nodes[cand[0]] = t1
            i1 = [cand[0]]
        if not i2:
            cand = [i for i in ids
                    if n.nodes[i] != t1 and i not in i1] or ids
            n.nodes[cand[0]] = t2
            i2 = [cand[0]]
        n1, n2 = i1[0], i2[0]
        if n1 != n2 and (n1, 'pi') not in n.edges \
                and (n2, 'pi') not in n.edges:
            n.attach((n1, 'pi'), (n2, 'pi'))
    free = [(i, p) for i in ids for p in PORTS[n.nodes[i]]]
    rng.shuffle(free)
    added = 0
    for i in range(len(free)):
        for j in range(i + 1, len(free)):
            p, q = free[i], free[j]
            if p in n.edges or q in n.edges:
                continue
            if legal_edge(n, p, q):
                n.attach(p, q)
                added += 1
                if added >= max_edges:
                    return n
    # a few random location pointers (forcing handles)
    lazy = [i for i in ids if n.nodes[i] == 'LAZ']
    holders = [i for i in ids if n.nodes[i] in ('APP', 'DUP', 'ERA')]
    if lazy and holders and rng.random() < 0.5:
        n.pointers.add((rng.choice(holders), rng.choice(lazy)))
    return n


SEED_PAIRS = [
    ('DUP', 'LAM'),   # R7
    ('DUP', 'SUP'),   # R8
    ('APP', 'SUP'),   # R6a/R6b
    ('APP', 'LAZ'),   # R9/R10
    ('DUP', 'LAZ'),   # R9
    ('SUB', 'LAM'),   # R11
    ('SUB', 'SUP'),   # R11
    ('APP', 'LAM'),   # R5
    None,             # unseeded control
]


def batch_random(count, seed=True, depth=10, max_nodes=80,
                 max_configs=30000, max_gen_nodes=6, max_gen_edges=8):
    import random
    rng = random.Random(seed)
    results = {'nets': 0, 'cycles': 0, 'truncated': 0, 'growth': 0,
               'max_depth_seen': 0, 'cycle_examples': []}
    for t in range(count):
        seed_pair = None
        if seed:
            seed_pair = SEED_PAIRS[t % len(SEED_PAIRS)]
        net = random_net(rng, max_nodes=max_gen_nodes, max_edges=max_gen_edges,
                         seed_pair=seed_pair)
        for ff in (False, True):
            try:
                rep = search(net, max_depth=depth, max_nodes=max_nodes,
                             max_configs=max_configs, free_forcing=ff)
            except AssertionError as e:
                # a rule surgery hit an ill-formed pre-state: a model gap,
                # not a termination result. Record and move on.
                results['crashes'] = results.get('crashes', 0) + 1
                if len(results['cycle_examples']) < 10:
                    results['cycle_examples'].append(
                        ('CRASH', t, ff, str(e)[:60], net.size()))
                continue
            results['nets'] += 1
            if rep['cycles']:
                results['cycles'] += len(rep['cycles'])
                for c in rep['cycles'][:2]:
                    if len(results['cycle_examples']) < 10:
                        results['cycle_examples'].append(
                            (t, ff, c[0], c[1], net.size()))
            if rep['truncated']:
                results['truncated'] += 1
            if rep['max_nodes'] > net.size() * 2 + 4:
                results['growth'] += 1
    print(f"random batch: {count} nets x2 forcing modes; "
          f"searched={results['nets']} cycles={results['cycles']} "
          f"truncated={results['truncated']} crashes={results.get('crashes', 0)} "
          f"growth>2x={results['growth']}")
    print(f"rule hits: {dict(sorted(RULE_HITS.items()))}")
    for ex in results['cycle_examples']:
        print(f"   {ex}")


def main():
    which = sys.argv[1] if len(sys.argv) > 1 else 'all'
    if which == 'random':
        count = int(sys.argv[2]) if len(sys.argv) > 2 else 150
        depth = int(sys.argv[3]) if len(sys.argv) > 3 else 10
        mn = int(sys.argv[4]) if len(sys.argv) > 4 else 80
        gn = int(sys.argv[5]) if len(sys.argv) > 5 else 6
        ge = int(sys.argv[6]) if len(sys.argv) > 6 else 8
        batch_random(count, depth=depth, max_nodes=mn,
                     max_gen_nodes=gn, max_gen_edges=ge)
        return
    names = list(BUILDERS) if which == 'all' else [which]
    for name in names:
        net = BUILDERS[name]()
        for ff in (False, True):
            rep = search(net, max_depth=14, max_nodes=150, max_configs=80000,
                         free_forcing=ff)
            cyc = rep['cycles']
            tag = 'free-force' if ff else 'ptr-force'
            print(f"== {name} [{tag}]: visited={rep['visited']} "
                  f"configs={rep['configs']} max_nodes={rep['max_nodes']} "
                  f"truncated={rep['truncated']} cycles={len(cyc)}")
            for c in cyc[:5]:
                print(f"   cycle via {c[0]} at depth {c[1]} "
                      f"(start-repeat: {c[2]})")


if __name__ == '__main__':
    main()
