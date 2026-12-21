#!/usr/bin/env python3
"""
Match Banjo-Pilot functions against Diddy Kong Pilot (2003 build).

The two games were built with different compiler versions, so match.py finds
few identical functions.  This compares what survives a compiler change:
constants, struct offsets, the call graph, shared RAM variables and the order
of the functions.  Known pairs (identical code, and the handlers in the two
object class tables) start it off; it then repeats, each round using the
pairs of the round before.

Usage: match_dkp.py <version> [--check]
Prints  <dkp addr> <addr> <score> <how>.  --check hides a third of the known
pairs in turn and reports how many of them are found again.
"""
import sys, os, re, struct, collections
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import Build, match   # noqa: E402

CLASS_TABLE = {'dkp2003': (0x713FD0, 57), 'usa': (0x28ED60, 57), 'eur': (None, 57), 'proto': (0x28A400, 57)}


def handlers(b):
    o, n = CLASS_TABLE[b.v]
    out = {}
    fs = set(b.funcs)
    for i in range(4 * n):
        w = b.rom.u32(o + 4 * i)
        if w >> 24 == 8 and (w & 0xfffffe) in fs:
            out[i] = w & 0xfffffe
    return out


def features(b, f, end):
    """compiler independent: load/store kind+offset, compare/move immediates, plain constants"""
    c = collections.Counter()
    import bisect
    i = bisect.bisect_left(b.order, f)
    while i < len(b.order) and b.order[i] < end:
        o = b.order[i]
        size, th = b.insns[o]
        if th and size == 2:
            h = b.rom.u16(o)
            t = h >> 12
            if t in (6, 7, 8):
                sz = {6: 4, 7: 1, 8: 2}[t]
                off = (h >> 6 & 31) * sz
                c['m', sz, h >> 11 & 1, off] += 1
            elif h >> 11 == 5:
                c['cmp', h & 255] += 1
            elif h >> 11 == 4 and h & 255 > 1:
                c['mov', h & 255] += 1
            elif h >> 11 in (6, 7) and h & 255 > 3:
                c['add', h & 255] += 1
            elif h >> 11 in (0, 1, 2) and h >> 6 & 31:
                c['sh', h >> 11, h >> 6 & 31] += .5
            elif (h & 0xffc0) == 0x4340:
                c['mul'] += 1
        elif not th:
            c['arm', b.rom.u32(o) >> 20, b.rom.u32(o) & 0xfff] += 1
        i += 1
    for w in b.lits[f]:
        if w is not None and w >> 24 not in (2, 3, 8):
            c['k', w] += 2
    c['calls'] = min(len(b.calls[f]), 20) * .5
    return c


def prep(b):
    b.feat = {}
    for n, f in enumerate(b.funcs):
        e = min(b.funcs[n + 1] if n + 1 < len(b.funcs) else 1 << 40, b.rom.seg_of_rom(f).rom_end)
        b.feat[f] = features(b, f, e)
    b.idx = {f: i for i, f in enumerate(b.funcs)}
    b.out = []     # callee indexes
    for f in b.funcs:
        x = collections.Counter()
        for t in b.calls[f]:
            t &= ~1
            if t in b.idx:
                x[b.idx[t]] += 1
        for w in b.lits[f]:           # function pointers (IWRAM calls, callbacks)
            if w is None or w >> 24 not in (3, 8):
                continue
            try:
                o = b.rom.seg_of_vma(w & ~1).to_rom(w & ~1)
            except Exception:
                continue
            if o in b.idx:
                x[b.idx[o]] += 1
        b.out.append(x)
    b.ram = [[w for w in b.lits[f] if w is not None and w >> 24 in (2, 3)] for f in b.funcs]


def content(A, B):
    df = collections.Counter()
    for X in (A, B):
        for f in X.funcs:
            df.update(X.feat[f].keys())
    keys = {k: i for i, k in enumerate(k for k in df if df[k] > 1)}
    N = len(A.funcs) + len(B.funcs)

    def mat(X):
        m = np.zeros((len(X.funcs), len(keys)), 'f4')
        for i, f in enumerate(X.funcs):
            for k, v in X.feat[f].items():
                if k in keys:
                    m[i, keys[k]] = np.log1p(v) * np.log(N / df[k])
        size = np.array([1 + len(X.sig[f]) for f in X.funcs], 'f4')
        return m / (np.linalg.norm(m, axis=1, keepdims=True) + 1e-6), size
    (a, sa), (b, sb) = mat(A), mat(B)
    r = np.minimum(sa[:, None], sb[None]) / np.maximum(sa[:, None], sb[None])
    return a @ b.T * (.6 + .4 * r)


def assign(outs, pairs, na, nb):
    """agreement of the neighbours (callees, callers) already paired"""
    a2b = np.full(na, -1)
    for x, y in pairs.items():
        a2b[x] = y
    P = np.zeros((na, nb), 'f4')
    Q = np.zeros((nb, nb), 'f4')
    for i, x in enumerate(outs[0]):
        for j in x:
            if a2b[j] >= 0:
                P[i, a2b[j]] = 1
    for i, x in enumerate(outs[1]):
        for j in x:
            Q[i, j] = 1
    paired = np.zeros(nb, 'f4')
    paired[list(pairs.values())] = 1
    Q = Q * paired
    w = 1 / np.sqrt(1 + Q.sum(0))      # a rare callee says more than a common one
    Pw, Qw = P * np.sqrt(w), Q * np.sqrt(w)
    n = np.linalg.norm(Pw, axis=1)[:, None] * np.linalg.norm(Qw, axis=1)[None]
    have = (P.sum(1)[:, None] + Q.sum(1)[None]) > 0
    return np.where(have, Pw @ Qw.T / (n + 1e-6), np.nan)


def invert(outs):
    inv = [collections.Counter() for _ in outs]
    for i, x in enumerate(outs):
        for j, v in x.items():
            inv[j][i] += v
    return inv


def ramvote(A, B, pairs):
    v = collections.defaultdict(collections.Counter)
    na, nb = collections.Counter(), collections.Counter()
    for x, y in pairs.items():
        a, b = list(dict.fromkeys(A.ram[x])), list(dict.fromkeys(B.ram[y]))
        for w in a:
            na[w] += 1
        for w in b:
            nb[w] += 1
        for i, p in enumerate(a):
            for j, q in enumerate(b):
                v[p][q] += 1 / (1 + abs(i - j)) / max(len(a), len(b)) ** .5
    s = sorted(((c / (na[p] * nb[q]) ** .5 * min(1, .4 + .2 * na[p]), p, q) for p, x in v.items() for q, c in x.items()), reverse=True)
    m, used = {}, set()
    for c, p, q in s:
        if p in m or q in used or c < .25:
            continue
        m[p] = q
        used.add(q)
    return m, v, na


def solve(A, B, C, seeds, rounds=9):
    na, nb = len(A.funcs), len(B.funcs)
    pairs = dict(seeds)
    ia, ib = invert(A.out), invert(B.out)
    score = {k: 2.0 for k in seeds}
    for r in range(rounds):
        S1 = assign((A.out, B.out), pairs, na, nb)
        S2 = assign((ia, ib), pairs, na, nb)
        rm, _, _ = ramvote(A, B, pairs)
        ids = {q: n for n, q in enumerate(rm.values())}
        ro = [[collections.Counter(ids[rm[w]] for w in x if w in rm) for x in A.ram],
              [collections.Counter(ids[w] for w in x if w in ids) for x in B.ram]]
        n = max(nb, len(ids))
        S3 = np.full((na, nb), np.nan, 'f4')
        Pa, Pb = np.zeros((na, n), 'f4'), np.zeros((nb, n), 'f4')
        for i, x in enumerate(ro[0]):
            for j in x:
                Pa[i, j] = 1
        for i, x in enumerate(ro[1]):
            for j in x:
                Pb[i, j] = 1
        w = 1 / np.sqrt(1 + Pb.sum(0)) ** .5
        Pa, Pb = Pa * w, Pb * w
        d = np.linalg.norm(Pa, axis=1)[:, None] * np.linalg.norm(Pb, axis=1)[None]
        S3 = np.where((Pa.sum(1)[:, None] + Pb.sum(1)[None]) > 0, Pa @ Pb.T / (d + 1e-6), np.nan)
        # place: distance from where the nearest pairs on both sides put it
        S4 = np.zeros((na, nb), 'f4')
        ks = sorted(pairs)
        for i in range(na):
            for k in near_keys(ks, i):
                y = pairs[k] + (i - k)
                lo, hi = max(0, y - 12), min(nb, y + 13)
                if lo < hi:
                    S4[i, lo:hi] += .5 / (1 + np.abs(np.arange(lo, hi) - y)) ** .7
        num, den = 1.0 * C, np.full_like(C, 1.0)
        for S, wt in ((S1, .7), (S2, .5), (S3, .7)):
            ok = ~np.isnan(S)
            num = num + np.where(ok, S, 0) * wt
            den = den + ok * wt
        T = num / den + .35 * S4
        thr = max(.55, .85 - .06 * r)
        new = dict(seeds)
        T2 = T.copy()
        for x, y in seeds.items():
            T2[x, :] = -1
            T2[:, y] = -1
        ba, bb = T2.argmax(1), T2.argmax(0)
        for i in range(na):
            j = ba[i]
            if T2[i, j] < thr or bb[j] != i:
                continue
            row = T2[i].copy(); row[j] = -1
            col = T2[:, j].copy(); col[i] = -1
            m = T2[i, j] - max(row.max(), col.max())
            if m < .04:
                continue
            new[i] = int(j)
            score[i] = float(T2[i, j])
        pairs = new
    return pairs, score


def near_keys(ks, i):
    import bisect
    p = bisect.bisect_left(ks, i)
    if p < len(ks) and ks[p] == i:
        p2 = p + 1
    else:
        p2 = p
    return [ks[q] for q in (p - 1, p2) if 0 <= q < len(ks)]


def setup(v):
    A, B = Build('dkp2003'), Build(v)
    prep(A), prep(B)
    m, how = match(A, B)
    seeds, src = {}, {}
    for f, g in m.items():
        if how[f] == 'exact' and len(A.sig[f]) >= 8:
            seeds[A.idx[f]] = B.idx[g]
            src[A.idx[f]] = 'exact'
    if v in CLASS_TABLE and CLASS_TABLE[v][0]:
        ha, hb = handlers(A), handlers(B)
        ca, cb = collections.Counter(ha.values()), collections.Counter(hb.values())
        for i in ha:
            if i in hb and ca[ha[i]] == cb[hb[i]] == 1:
                x, y = A.idx[ha[i]], B.idx[hb[i]]
                if x not in seeds and y not in seeds.values():
                    seeds[x] = y
                    src[x] = 'class%d.%d' % (i >> 2, i & 3)
    return A, B, content(A, B), seeds, src


def main():
    v = sys.argv[1]
    A, B, C, seeds, src = setup(v)
    if '--check' in sys.argv:
        ks = sorted(seeds)
        good = bad = miss = 0
        for k in range(3):
            hide = set(ks[k::3])
            p, s = solve(A, B, C, {a: b for a, b in seeds.items() if a not in hide})
            for h in hide:
                if h not in p:
                    miss += 1
                elif p[h] == seeds[h]:
                    good += 1
                else:
                    bad += 1
        print('hidden pairs: %d found, %d wrong, %d not matched' % (good, bad, miss))
        return
    p, s = solve(A, B, C, seeds)
    for i in sorted(p):
        print(A.vma(A.funcs[i]), B.vma(B.funcs[p[i]]), '%.2f' % s[i], src.get(i, 'similar'))
    rm, votes, n = ramvote(A, B, p)
    with open('build/%s/dkp_ram.txt' % v, 'w') as f:
        for a in sorted(rm):
            f.write('0x%08X 0x%08X %.2f %d\n' % (a, rm[a], votes[a][rm[a]], n[a]))
    print('%d seeds, %d pairs of %d DKP / %d functions' % (len(seeds), len(p), len(A.funcs), len(B.funcs)), file=sys.stderr)


if __name__ == '__main__':
    main()
