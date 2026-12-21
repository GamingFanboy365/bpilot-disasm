#!/usr/bin/env python3
"""
Match functions between the builds by their code, with everything a relink
changes masked out (branch targets outside the function, literal words that
are addresses).

Usage: match.py <version A> <version B>      prints  <addr A> <addr B> <how>

  exact   same masked code, unique on both sides
  order   same masked code several times; paired by position
  place   the only ones left between two matched neighbours, sizes agree
  near    not identical: between two matched neighbours, similar mnemonics
"""
import sys, os, json, struct, bisect, difflib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyze import parse_cfg, ROM   # noqa: E402

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


class Build:
    def __init__(self, v):
        self.v = v
        d = open('%s/baserom_%s.gba' % (TOP, v), 'rb').read()
        self.rom = ROM(d, parse_cfg('%s/config/%s/rom.cfg' % (TOP, v)))
        db = json.load(open('%s/build/%s/db.json' % (TOP, v)))
        self.insns = {int(k): x for k, x in db['insns'].items()}
        self.pools = {int(k): x for k, x in db['pools'].items()}
        self.funcs = sorted(int(k) for k in db['funcs'])
        self.thumb = {int(k): x['thumb'] for k, x in db['funcs'].items()}
        self.order = sorted(self.insns)
        self.sig = {}
        self.ops = {}
        self.calls = {}
        self.lits = {}
        for n, f in enumerate(self.funcs):
            end = self.funcs[n + 1] if n + 1 < len(self.funcs) else self.rom.seg_of_rom(f).rom_end
            self.one(f, min(end, self.rom.seg_of_rom(f).rom_end))

    def one(self, f, end):
        d = self.rom.d
        i = bisect.bisect_left(self.order, f)
        sig, ops, calls, lits = [], [], [], []
        while i < len(self.order) and self.order[i] < end:
            o = self.order[i]
            size, th = self.insns[o]
            if th:
                h = self.rom.u16(o)
                if size == 4:
                    h2 = self.rom.u16(o + 2)
                    t = (h & 0x7ff) << 12 | (h2 & 0x7ff) << 1
                    t = o + 4 + (t - 0x800000 if t & 0x400000 else t)
                    if f <= t < end:
                        sig.append(('l', t - f))
                    else:
                        sig.append('bl')
                        calls.append(t)
                    ops.append(0xf0)
                elif (h & 0xf800) == 0x4800:
                    w = self.pools.get(((o + 4) & ~3) + (h & 255) * 4)
                    lits.append(w)
                    a = w is not None and (w >> 24) in (2, 3, 8)
                    sig.append(('p', h >> 8 & 7, None if a else w))
                    ops.append(0x48)
                else:
                    sig.append(h)
                    ops.append(h >> 8)
            else:
                w = self.rom.u32(o)
                if (w & 0x0e000000) == 0x0a000000:
                    t = w & 0xffffff
                    t = o + 8 + 4 * (t - 0x1000000 if t & 0x800000 else t)
                    if f <= t < end:
                        sig.append(w)
                    else:
                        sig.append(('B', w >> 24))
                        calls.append(t)
                elif (w & 0x0f7f0000) == 0x051f0000:
                    x = o + 8 + ((w & 0xfff) if w & 0x800000 else -(w & 0xfff))
                    v = self.pools.get(x)
                    lits.append(v)
                    a = v is not None and (v >> 24) in (2, 3, 8)
                    sig.append(('P', w >> 12 & 15, None if a else v))
                else:
                    sig.append(w)
                ops.append(w >> 20)
            i += 1
        self.sig[f], self.ops[f], self.calls[f], self.lits[f] = tuple(sig), ops, calls, lits

    def vma(self, o):
        s = self.rom.seg_of_rom(o)
        return (s.name + ':' if s.name.startswith('ovl') else '') + '0x%08X' % s.to_vma(o)


def match(A, B):
    m, how = {}, {}
    ia, ib = {}, {}
    for X, idx in ((A, ia), (B, ib)):
        for f in X.funcs:
            idx.setdefault(X.sig[f], []).append(f)
    for s, fa in ia.items():
        fb = ib.get(s, [])
        if len(fa) == len(fb) == 1 and len(s) >= 3:
            m[fa[0]] = fb[0]
            how[fa[0]] = 'exact'
    # the same code more than once: pair those in the same place between
    # already matched neighbours
    for s, fa in ia.items():
        fb = ib.get(s, [])
        if fa[0] not in m and len(fa) == len(fb):
            for x, y in zip(fa, fb):
                m[x] = y
                how[x] = 'order'
    # between matched neighbours: the most similar
    used = set(m.values())
    fa = A.funcs
    anchors = [None] + [f for f in fa if f in m and how[f] == 'exact'] + [None]
    for x, y in zip(anchors, anchors[1:]):
        a = [f for f in fa if (x is None or f > x) and (y is None or f < y) and f not in m]
        lo, hi = m[x] if x is not None else -1, m[y] if y is not None else 1 << 40
        b = [f for f in B.funcs if lo < f < hi and f not in used]
        if not a or not b or lo > hi or len(a) * len(b) > 4000:
            continue
        j0 = 0
        for f in a:
            best = (0.6, None)
            for j in range(j0, len(b)):
                p, q = A.ops[f], B.ops[b[j]]
                if not p or not q or max(len(p), len(q)) > 3 * min(len(p), len(q)) or A.thumb[f] != B.thumb[b[j]]:
                    continue
                r = difflib.SequenceMatcher(None, p, q, False).ratio()
                if r > best[0]:
                    best = (r, j)
            if best[1] is not None and min(len(A.ops[f]), len(B.ops[b[best[1]]])) >= 6:
                m[f], how[f] = b[best[1]], 'near %.2f' % best[0]
                used.add(b[best[1]])
                j0 = best[1] + 1
    # what is left between two matched neighbours, when both sides have the
    # same number of functions: by place, if the sizes and some code agree
    ks = sorted(m)
    for x, y in zip([None] + ks, ks + [None]):
        lo, hi = -1 if x is None else m[x], 1 << 40 if y is None else m[y]
        a = [f for f in fa if (x is None or f > x) and (y is None or f < y)]
        used = set(m.values())
        b = [f for f in B.funcs if lo < f < hi and f not in used]
        if not a or len(a) != len(b) or len(a) > 12:
            continue
        for f, g in zip(a, b):
            p, q = A.ops[f], B.ops[g]
            if not p or not q or A.thumb[f] != B.thumb[g] or max(len(p), len(q)) > 1.6 * min(len(p), len(q)) + 2:
                continue
            r = difflib.SequenceMatcher(None, p, q, False).ratio()
            if r >= .5:
                m[f], how[f] = g, 'place %.2f' % r
    return m, how


if __name__ == '__main__':
    A, B = Build(sys.argv[1]), Build(sys.argv[2])
    m, how = match(A, B)
    for f in A.funcs:
        if f in m:
            print(A.vma(f), B.vma(m[f]), how[f])
    k = [h.split()[0] for h in how.values()]
    print('%s %d, %s %d functions: exact %d, order %d, near %d, place %d' % (
        A.v, len(A.funcs), B.v, len(B.funcs), k.count('exact'), k.count('order'), k.count('near'), k.count('place')), file=sys.stderr)
