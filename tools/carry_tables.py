#!/usr/bin/env python3
"""
Carry the named tables of the USA build over to Europe and the September
prototype, with their sizes ("[16] ..." in the note of config/*/symbols.txt).

A table is placed where the same bytes are (words that are ROM or RAM addresses
only have to be addresses in both), next to where the table before it was found;
or, when its contents changed, where tools/propagate.py put its name, or where it
must be because everything between two tables found has kept its size.  The
rest by use: a function that both builds have and that reads as many tables not
found here as unexplained ones there reads them in the same order (the size is
the one config/<build>/data_map.txt has).  Run after propagate.py and
find_data.py.
"""
import sys, os, re, struct, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from propagate import read                              # noqa: E402
from match import Build                                 # noqa: E402

BASE = 0x08000000


def tables_read(v):
    """function name -> addresses in its literal pools, in order"""
    b = Build(v)
    n = {}
    for a, x, _ in read('config/%s/symbols.txt' % v):
        if isinstance(a, int) and (a >> 24) == 8:
            n[a - BASE] = x
    out = {}
    for k in sorted(b.pools):
        x = b.pools[k]
        if isinstance(x, int) and x >> 24 == 8:
            f = n.get(b.funcs[bisect.bisect_right(b.funcs, k) - 1])
            q = out.setdefault(f, [])
            if x - BASE not in q:
                q.append(x - BASE)
    return out


def main():
    uses = tables_read('usa')
    U = open('baserom_usa.gba', 'rb').read()
    tabs = {}
    names = {a - BASE: n for a, n, _ in read('config/usa/symbols.txt') if isinstance(a, int)}
    for l in open('config/usa/data_map.txt'):
        w = l.split()
        if l[0] == '0' and w[2] == 'constants' and int(w[0], 16) in names:
            tabs[int(w[0], 16)] = int(w[1], 16)
    tabs = sorted((o, n, names[o]) for o, n in tabs.items())
    for v in ('eur', 'proto'):
        d = open('baserom_%s.gba' % v, 'rb').read()
        path = 'config/%s/symbols.txt' % v
        have = {n: a - BASE for a, n, c in read(path) if isinstance(a, int)}
        own = {n for a, n, c in read(path) if c.startswith('own:')}
        known = {n: a - BASE for a, n, c in read('config/usa/symbols.txt') if isinstance(a, int) and re.match('g[A-Z]', n)}
        shift = sorted((a, have[n] - a) for n, a in known.items() if n in have)

        starts = sorted({x - BASE for x in Build(v).pools.values() if isinstance(x, int) and x >> 24 == 8} | set(have.values()))

        def room(p, n):                     # up to the next address the code holds
            k = bisect.bisect_right(starts, p)
            return min(n, starts[k] - p if k < len(starts) else n)

        def same(o, p, n):
            if o % 4 or p % 4 or n % 4:
                return U[o:o + n] == d[p:p + n]
            for i in range(0, n, 4):
                x, = struct.unpack_from('<I', U, o + i)
                y, = struct.unpack_from('<I', d, p + i)
                if x != y and not (x >> 24 == y >> 24 and x >> 24 in (2, 3, 8)):
                    return False
            return True
        out, lost, last = {}, [], None
        for o, n, name in tabs:
            if name in own:
                continue
            near = min(shift, key=lambda s: abs(s[0] - o))[1] if last is None or min(abs(s[0] - o) for s in shift) < o - last[0] else last[1]
            p = have.get(name)
            how = 'same bytes'
            if p is None or not same(o, p, n):
                q = [o + near + k for k in sorted(range(-0x400, 0x404, 4 if o % 4 == 0 else 1), key=abs) if same(o, o + near + k, n)]
                rich = len(set(U[o:o + n])) > 3 and n >= 12
                if q and p is None and (q[0] == o + near or rich and len(q) == 1):
                    p = q[0]
                elif p is not None:
                    how, n = 'other contents', room(p, n)
                else:
                    lost.append((hex(o), n, name))
                    continue
            if any(a < p + n and p < a + x[1] for a, x in out.items()):
                lost.append((hex(o), n, name, 'overlap'))
                continue
            out[p] = (name, n, how, o)
            last = (o, p - o)
        # tables between two found ones whose distance is unchanged
        fixed = sorted([(x[3], p, x[1]) for p, x in out.items()] + [(a, a + k, 0) for a, k in shift])
        for t in list(lost):
            o, n = int(t[0], 16), t[1]
            lo = max((x for x in fixed if x[0] + x[2] <= o), default=None)
            hi = min((x for x in fixed if x[0] >= o + n), default=None)
            if lo and hi and lo[1] - lo[0] == hi[1] - hi[0] and hi[0] - lo[0] < 0x800 and len(t) == 3:
                out[o + lo[1] - lo[0]] = (t[2], n, 'same place, other contents', o)
                lost.remove(t)
        blank = {}
        for l in open('config/%s/data_map.txt' % v):
            w = l.split()
            if l[0] == '0' and w[2] == 'unnamed':
                blank[int(w[0], 16)] = int(w[1], 16)
        for f, q in tables_read(v).items():
            q = [p for p in q if p in blank and p not in out]
            here = [t for t in lost if int(t[0], 16) in uses.get(f, ())]
            here.sort(key=lambda t: uses[f].index(int(t[0], 16)))
            if f and q and len(q) == len(here):
                for p, t in zip(q, here):
                    n = blank[p]
                    if n % 4 == 0 and n >= t[1] / 2 and not any(a < p + n and p < a + x[1] for a, x in out.items()):
                        out[p] = (t[2], room(p, min(n, t[1])), 'same use in ' + f, int(t[0], 16))
                        lost.remove(t)
        names = {x[0] for x in out.values()}
        lines = [l for l in open(path).read().rstrip('\n').split('\n') if not (len(l.split()) > 1 and l.split()[1] in names)]
        k = lines.index('# data')
        new = ['0x%08X             %-32s # [%d] usa 0x%08X, %s' % (BASE + p, x[0], x[1], BASE + x[3], x[2]) for p, x in out.items()]
        open(path, 'w').write('\n'.join(lines[:k + 1] + sorted(lines[k + 1:] + new)) + '\n')
        print('%s: %d (and own ones) of %d tables, %d with other contents; not found: %s' % (
            v, len(out), len(tabs), sum(x[2] != 'same bytes' for x in out.values()), lost))


if __name__ == '__main__':
    main()
