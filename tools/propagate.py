#!/usr/bin/env python3
"""
Carry the names of the USA build over to Europe and the September prototype.

Functions come from tools/match.py ("near" pairs need a score of 0.8); RAM and
data names from the literal pools of functions that pair up exactly.  Rewrites
config/{eur,proto}/{symbols,ram_symbols}.txt.  Entries whose note starts with
"own:" in those files are kept.
"""
import sys, os, re, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import Build, match                          # noqa: E402

LINE = re.compile(r'(0x[0-9A-Fa-f]+)\s+(\w+)\s*(?:#\s*(.*))?$')


def read(path):
    out = []
    for l in open(path):
        m = LINE.match(l.rstrip())
        if m:
            out.append((int(m[1], 16), m[2], m[3] or ''))
    return out


def rom(b, a):
    return b.rom.seg_of_vma(a).to_rom(a)


def main():
    U = Build('usa')
    funcs, data = {}, {}
    names = read('config/usa/symbols.txt')
    for a, n, _ in names:
        try:
            o = rom(U, a)
        except Exception:
            o = None
        if o in U.funcs:
            funcs[o] = n
        else:
            data[a] = n
    ram = {a: n for a, n, _ in read('config/usa/ram_symbols.txt')}
    for v in ('eur', 'proto'):
        b = Build(v)
        path = 'config/%s/' % v
        own = [x for x in read(path + 'symbols.txt') if x[2].startswith('own:')]
        olddata = {n: a for a, n, _ in read(path + 'symbols.txt') if re.match('g[A-Z]', n)}
        m, how = match(U, b)
        got, used = {}, {n for _, n, _ in own}
        for x, y in sorted(m.items()):
            if x in funcs and funcs[x] not in used and (not how[x].startswith('near') or float(how[x].split()[1]) >= .8):
                got[y] = (funcs[x], 'usa, ' + how[x])
                used.add(funcs[x])
        vote = collections.defaultdict(collections.Counter)
        for x, y in m.items():
            if how[x].startswith('near'):
                continue
            p, q = U.lits[x], b.lits[y]
            if len(p) == len(q):
                for i, j in zip(p, q):
                    if i and j:
                        vote[i][j] += 1

        def carry(src):
            out, seen = {}, set()
            for a, n in src.items():
                if a in vote:
                    t, k = vote[a].most_common(1)[0]
                    if k * 2 > sum(vote[a].values()) and t not in out:
                        out[t] = (n, 'usa 0x%08X' % a)
            return out
        r, d = carry(ram), carry(data)
        have = {n for n, _ in d.values()}
        for n, a in olddata.items():
            if n not in have and a not in d:
                d[a] = (n, '')
        with open(path + 'symbols.txt', 'w') as f:
            f.write('# Function names: <address> <name>   # how it was matched to the USA build (tools/propagate.py)\n\n')
            for o in sorted(got):
                f.write('%-22s %-32s # %s\n' % (b.vma(o), got[o][0], got[o][1]))
            for a, n, c in own:
                f.write('0x%08X             %-32s # %s\n' % (a, n, c))
            f.write('\n# data\n')
            for a in sorted(d):
                f.write(('0x%08X             %-32s # %s' % (a, d[a][0], d[a][1])).rstrip(' #') + '\n')
        with open(path + 'ram_symbols.txt', 'w') as f:
            f.write('# RAM variables: <address> <name>\n')
            for a in sorted(r):
                f.write('0x%08X %-28s # %s\n' % (a, r[a][0], r[a][1]))
        print('%s: %d functions, %d data, %d RAM names' % (v, len(got), len(d), len(r)))


if __name__ == '__main__':
    main()
