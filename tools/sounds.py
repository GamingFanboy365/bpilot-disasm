#!/usr/bin/env python3
"""
List the sound effect table of a build and match it with other builds.

Usage: sounds.py <version> [other ...]

The table (the ids of snd_play) follows the song table; like Diddy Kong
Pilot's gSfxTable it is a list of pointers to 0x44-byte records whose word 0
is 0x20 (one sample): +4 mode, +8 rate, +0xC base note, +0x10 start, +0x14
length, +0x18 last byte.  Samples are compared by their bytes.
"""
import sys, os, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bptables import load, BASE                        # noqa: E402

DKP_SFX = 0x088502A8


def table(r):
    """-> (address, [record pointers])"""
    a = DKP_SFX if r.version == 'dkp2003' else r.t['songs'] + 4 * r.t['nsongs']
    out = []
    while len(out) < 512:
        p = r.u32(a + 4 * len(out))
        if not (r.isptr(p) and not p & 3 and r.u32(p) in (0x20, 0x22, 0x23)):
            break
        out.append(p)
        if r.version == 'dkp2003' and len(out) == 256:
            break
    return a, out


def sample(r, p):
    """-> (type, mode, rate, note, start, length, bytes)"""
    t, mode, rate, note, start, length, end = r.words(p, 7)
    if t != 0x20 or not r.isptr(start) or not r.isptr(end) or end < start:
        return t, mode, rate, note, start, length, b''
    return t, mode, rate, note, start, length, r.d[start - BASE:end + 1 - BASE]


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    r = load(sys.argv[1])
    a, t = table(r)
    idx = []
    for o in sys.argv[2:]:
        q = load(o)
        h = {}
        for k, p in enumerate(table(q)[1]):
            s = sample(q, p)[6]
            if s:
                h.setdefault(hashlib.sha1(s).digest(), []).append(k)
        idx.append((o, h))
    print('table 0x%08X, %d entries' % (a, len(t)))
    for k, p in enumerate(t):
        ty, mode, rate, note, start, length, s = sample(r, p)
        eq = ['%s:%s' % (o, ','.join(map(str, h.get(hashlib.sha1(s).digest(), []))) or '-') for o, h in idx] if s else []
        print('%3d %08X type %02X mode %d rate %5d note %2d sample %08X %6d bytes  %s' % (k, p, ty, mode, rate, note, start, len(s), ' '.join(eq)))


if __name__ == '__main__':
    main()
