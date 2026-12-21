#!/usr/bin/env python3
"""
Compare a Banjo-Pilot build with Diddy Kong Pilot (2003 build) piece by piece:
course data, item odds, character records, sprites, samples, object classes.

Usage: compare_dkp.py <version>       (needs baserom_dkp2003.gba)
"""
import sys, os, struct, hashlib, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import find_data   # noqa: E402

DKP = {'gLevelHeaders': 0x087146C0, 'gSpriteTable': 0x08713650, 'gObjClassTable': 0x08713FD0, 'gCharInfo': 0x0884DF24}
B = 0x08000000


def load(v):
    if v == 'dkp2003':
        old = find_data.symbols
        find_data.symbols = lambda _: dict(DKP)
        m = find_data.Map(v)
        find_data.symbols = old
    else:
        m = find_data.Map(v)
    return m


def level_blobs(m, n):
    t = m.sym['gLevelHeaders'] - B
    out = {}
    for k in range(1, n):
        for f, (nm, typ) in find_data.LEVEL_FIELDS.items():
            p = m.ptr(t + k * 0x94 + f)
            if p is None:
                continue
            try:
                s = 0x200 if typ == 'pal' else m.size(typ, p)
            except Exception:
                continue
            if 8 < s < 0x40000:
                out[k, nm] = m.d[p:p + s]
    return out


def objects(m, k):
    p = m.ptr(m.sym['gLevelHeaders'] - B + k * 0x94 + 0x34)
    c = collections.Counter()
    pos = set()
    i = 0
    while p and m.ptr(p + 16 * i + 12) is not None and 1 <= m.d[m.ptr(p + 16 * i + 12)] < 64:
        x, y, z, q = struct.unpack_from('<4i', m.d, p + 16 * i)
        c[m.d[q - B]] += 1
        pos.add((m.d[q - B], x, z))
        i += 1
    return c, pos


def main():
    A, X = load('dkp2003'), load(sys.argv[1])
    a, b = level_blobs(A, 34), level_blobs(X, 30)
    idx = collections.defaultdict(list)
    for (k, nm), d in a.items():
        idx[nm.replace('_rev', ''), d].append(k)
    print('== course data identical to DKP 2003 (level: same pieces -> DKP level)')
    for k in range(1, 30):
        same = collections.defaultdict(list)
        n = 0
        for (l, nm), d in b.items():
            if l == k:
                n += 1
                for j in set(idx.get((nm.replace('_rev', ''), d), [])):
                    same[j].append(nm)
        c, pos = objects(X, k)
        best = max(range(1, 34), key=lambda j: len(pos & objects(A, j)[1]))
        o = len(pos & objects(A, best)[1])
        s = '; '.join('L%d: %s' % (j, ','.join(v)) for j, v in sorted(same.items(), key=lambda x: -len(x[1]))[:2])
        print('%2d (%d pieces, %d objects): %s | objects in the same place as DKP level %d: %d' % (k, n, sum(c.values()), s or '-', best, o))
    print('== identical pieces of other data')
    for name, meth in (('sprites', 'sprites'), ('samples', 'samples')):
        for m in (A, X):
            m.a = {}
            getattr(m, meth)()
        typ = {'sprites': 'rsprite', 'samples': 'sample'}[name]
        sets = []
        for m in (A, X):
            s = {}
            for o, (n, t, nm) in m.a.items():
                if t == typ:
                    s.setdefault(hashlib.md5(m.d[o:o + n]).digest(), nm)
            sets.append(s)
        com = set(sets[0]) & set(sets[1])
        print('%s: DKP %d, this build %d, identical %d' % (name, len(sets[0]), len(sets[1]), len(com)))
        print('  ', sorted((sets[1][h].split('/')[-1], sets[0][h].split('/')[-1]) for h in com))
    print('== character records')
    for m in (A, X):
        t = m.sym['gCharInfo'] - B
        for k in range(12):
            p = m.ptr(t + 4 * k)
            if p is None or m.ptr(p + 0x74) is None:
                break
            print(k, hex(p), struct.unpack_from('<29i', m.d, p))
        print()


if __name__ == '__main__':
    main()
