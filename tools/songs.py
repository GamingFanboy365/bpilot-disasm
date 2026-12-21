#!/usr/bin/env python3
"""
List the songs of a build and match them with another build's by their data.

Usage: songs.py <version> [other ...]

The sequence format is Diddy Kong Pilot's (its docs/audio.md) with one change:
Banjo-Pilot packs the channel into the high nibble of the command byte
(process_tune, 0x0800139C in the USA build), where DKP 2003 has a separate
channel byte.  Both are read into the same event lists before comparing.
"same" = every event of every track is equal; "same notes n/m" = at least 80%
of the notes (tick, key) are, i.e. the same tune with other data around it.
Also lists the levels whose header names the song (+0x74 race, +0x78 last lap).
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bptables import load, BASE                        # noqa: E402

DKP_ARGS = {0: 3, 1: 1, 2: 2, 3: 3, 5: 3, 6: 3, 7: 3, 8: 2, 10: 3, 11: 0}
BP_ARGS = {0: 3, 1: 1, 2: 2, 3: 3, 5: 2, 6: 2, 7: 2, 8: 1, 10: 2, 11: 0}


def song(rom, s):
    """-> (record address, bytes, [event list per track], notes, seconds, end)"""
    p = rom.u32(rom.t['songs'] + 4 * s)
    n, div, tl = rom.words(p, 3)
    dkp = rom.version == 'dkp2003'
    tracks, notes, tempos, size, last, end = [], set(), [], 0, 0, 0
    for t in range(n):
        i = b = rom.u32(tl + 4 * t) - BASE
        tick, ev = 0, []
        while True:
            c = rom.d[i]
            i += 1
            if dkp:
                k = DKP_ARGS[c]
                a = rom.d[i:i + k]
                if c >= 5 and c != 11:
                    a = (a[0], bytes(a[1:]))
            else:
                ch, c = c >> 4, c & 15
                k = BP_ARGS[c]
                a = rom.d[i:i + k]
                if c >= 5 and c != 11:
                    a = (ch, bytes(a))
            i += k
            if c in (1, 2, 3):
                tick += int.from_bytes(a, 'little')
                continue
            ev.append((tick, c, a))
            if c == 5:
                notes.add((tick, a[1][0]))
            elif c == 0:
                tempos.append((tick, int.from_bytes(a, 'little')))
            elif c == 11:
                break
        tracks.append(ev)
        size += i - b
        last = max(last, tick)
        end = max(end, i)
    tempos = sorted(tempos) + [(last, 0)]
    sec = sum((y[0] - x[0]) * x[1] / div / 1e6 for x, y in zip(tempos, tempos[1:]))
    return p, size, tracks, notes, sec, end + BASE


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    rom = load(sys.argv[1])
    others = [(o, [song(load(o), s) for s in range(load(o).t['nsongs'])]) for o in sys.argv[2:]]
    for s in range(rom.t['nsongs']):
        p, size, tracks, notes, sec, end = song(rom, s)
        eq = []
        for o, songs in others:
            for k, x in enumerate(songs):
                if tracks == x[2]:
                    eq.append('%s:%d same' % (o, k))
                elif len(notes & x[3]) >= 0.8 * max(len(notes), len(x[3]), 1):
                    eq.append('%s:%d same notes %d/%d' % (o, k, len(notes & x[3]), max(len(notes), len(x[3]))))
        lv, ll = ([i for i in range(1, rom.t['nlevels']) if rom.level(i)[f] == s] for f in (0x74, 0x78))
        print('%2d %08X tracks %2d bytes %5d notes %4d %6.1f s  race %s last lap %s | %s' % (
            s, p, len(tracks), size, len(notes), sec, lv, ll, '; '.join(eq) or '-'))


if __name__ == '__main__':
    main()
