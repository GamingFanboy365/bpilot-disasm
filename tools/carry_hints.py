#!/usr/bin/env python3
"""
Carry the thumb_func, arm_func and not_func hints below the line "# boundaries"
of config/usa/rom.cfg to Europe and the September prototype: same distance from
the nearest matched function before it, with the same code there.
"""
import sys, os, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import Build, match                          # noqa: E402

MARK = '# boundaries: starts the analysis misses, and labels that are no functions\n'


def code(b, o):
    """eight halfwords, the ones of a bl masked"""
    w = [b.rom.u16(o + i) for i in range(0, 16, 2)]
    return [0xF000 if x >= 0xF000 else x for x in w]


def main():
    U = Build('usa')
    hints = [l.split('#')[0].split() for l in open('config/usa/rom.cfg').read().split(MARK)[1].splitlines()]
    hints = [(h[0], int(h[1], 16)) for h in hints if h]
    for v in ('eur', 'proto'):
        b = Build(v)
        m, _ = match(U, b)
        ks = sorted(m)
        lines, lost = [], []
        for kind, a in hints:
            o = U.rom.seg_of_vma(a & ~1).to_rom(a & ~1)
            i = bisect.bisect_right(ks, o) - 1
            t = None
            for k in ks[max(i - 2, 0):i + 3][::-1]:
                x = m[k] + o - k
                for dx in sorted(range(-32, 33, 2), key=abs):
                    if code(b, x + dx) == code(U, o):
                        t = x + dx
                        break
                if t is not None:
                    break
            if t is None:
                lost.append('%08X' % a)
                continue
            lines.append('%s 0x%08X\n' % (kind, b.rom.seg_of_rom(t).to_vma(t) | (a & 1)))
        p = 'config/%s/rom.cfg' % v
        s = open(p).read().split(MARK)[0]
        open(p, 'w').write(s + MARK + ''.join(dict.fromkeys(lines)))
        print(v, len(lines), 'carried; not found:', *lost)


if __name__ == '__main__':
    main()
