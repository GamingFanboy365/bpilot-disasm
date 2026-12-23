"""rules.py
Checks the rules in docs/flight_model.md in the running game (USA ROM, build/emu/bprun): the start boost, a zipper, the
catch-up of the computer's planes and the way out of a homing shot. Prints what happened; nothing is patched, but the
kind of race, the player's position and a computer racer's item are written to memory to get there quickly."""
import sys, os, math, struct, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ingame                                                                # noqa: E402
import cbuild, bptables                                                      # noqa: E402,E401
T = ingame.T
ver, rom = cbuild.Version('usa'), bptables.load('usa')
A, TMP = ver.addr, tempfile.mkdtemp()
G, R, AI = A['gGameSetup'], A['gRacerData'], A['gAiRacers']


def emu(s):
    o = subprocess.run([T + '/build/emu/bprun', T + '/baserom_usa.gba'], input='\n'.join(s) + '\n', capture_output=True, text=True).stdout
    return [[int(x, 16) for x in l.split(':')[1].split()] for l in o.split('\n') if l[:2] == '02' and ':' in l]


def start(kind):
    s = ingame.race(ver, rom, 0)
    return s[:-2] + ['poke %d %d' % (G + 0x14, kind | 0x0100 << 16)] + s[-2:]


OBJ = emu(start(0) + ['peek %d 8' % A['gRacerObjects']])[0]
INFO = [x[0] for x in emu(start(0) + ['peek %d 1' % (o + 0xA0) for o in OBJ])]
s32 = lambda x: x - (x >> 31 << 32)                                          # noqa: E731


def catch_up(kind):
    s = start(kind) + ['run 420']
    for k in range(12):
        s += ['peek %d 2' % (G + 0x30), 'peek %d 1' % (INFO[0] + 0x80)] + ['peek %d 1' % (AI + 0x158 * i + 0xBC) for i in range(1, 8)] + ['run 180']
    r = emu(s)
    return ['raceKind %d, nobody flies the player:' % kind] + ['  place %d, last for %4d frames, handicaps %s' % (
        (r[9 * k][0] & 255) + 1, r[9 * k + 1][0], ' '.join('%+.2f' % (s32(x[0]) / 65536) for x in r[9 * k + 2:9 * k + 9])) for k in range(12)]


def start_boost(t, go):
    s = ['load %s/start' % TMP] + (['run %d' % (go - t), 'run %d A' % (t - 2)] if t > 2 else ['run %d' % go])
    return t, any(x[0] for x in emu(s + ['run 2 A', 'peek %d 1' % (R + 0x24)] * 20))


def zipper():
    """the first zipper of the course: (its place, heading, two times)"""
    p, i = rom.u32(A['gLevelHeaders'] + rom.u32(rom.t['courses'] + 4) * 0x94 + 0x34), 0
    while True:
        q = rom.u32(p + 16 * i + 12) - 0x08000000
        if rom.d[q] == 20:
            return struct.unpack_from('<3i', rom.d, p - 0x08000000 + 16 * i), rom.d[q + 1] << 8, struct.unpack_from('<2H', rom.d, q + 4)
        i += 1


def fly_through(seq):
    (x, _, z), h, times = zipper()
    a = h / 32768 * math.pi
    x, z = (x << 8) - int(30000 * math.sin(a)), (z << 8) - int(30000 * math.cos(a))
    at = [(o + d, v) for o in (0x24, 0x30, 0x84) for d, v in ((0, x), (4, 0x800), (8, z))]
    s = ['load %s/fly' % TMP] + ['poke %d %d' % (OBJ[0] + o, v & 0xffffffff) for o, v in at] + ['poke %d %d' % (INFO[0] + 0xC, h << 16)]
    for k in range(200):
        s += ['run 2 ' + ('A' if seq(2 * k) else ''), 'peek %d 4' % (R + 0x24), 'peek %d 2' % (G + 0x30)]
    r = emu(s)
    on = next(2 * k for k in range(200) if r[2 * k][0])
    return on, times, 2 * sum(x[0] == 3 for x in r[::2]), (r[on + 27][0] & 255) + 1


def shot(key=None, t=0, d=0, n=140):
    """computer racer 6 fires a Fire Egg, which is aimed at the player; the keys are pressed d frames after the catch"""
    s = ['load %s/fly' % TMP, 'run 10 A', 'poke %d %d' % (INFO[6] + 0x68, 3 << 16), 'poke %d 2' % INFO[6], 'run 6 A']
    pool = [OBJ[0] + 0xA4 * i for i in range(8, 300)]
    r = emu(s + ['peek %d 41' % o for o in pool])
    z = next(x[40] for x in r if x[0] >> 16 & 255 == 0x16)
    s += ['poke %d 1' % z, 'poke %d 200' % (z + 4), 'poke %d 0' % (z + 12)]
    for k in range(n):
        s += ['run 2 ' + (key if key and t + d <= 2 * k < t + d + 8 else 'A'), 'peek %d 1' % INFO[0], 'peek %d 1' % (R + 0x24)]
    r = emu(s)
    f, b = [x[0] for x in r[::2]], [x[0] for x in r[1::2]]
    t = next(2 * k for k in range(n) if f[k] & 0xC00)
    free = next(2 * k for k in range(t // 2, n) if not f[k] & 0xC00)
    return t, free - t, any(x & 0x180 for x in f[free // 2:free // 2 + 2]), any(b[t // 2:])


def main():
    emu(start(0) + ['save %s/start' % TMP, 'run 330', 'save %s/fly' % TMP])
    r = emu(['load %s/start' % TMP] + ['run 2', 'peek %d 1' % (AI + 0x158)] * 250)
    go = 2 * next(k for k in range(250) if r[k][0] & 0xffff == 2) + 2        # the computer's planes start
    with ThreadPoolExecutor(os.cpu_count()) as ex:
        for x in ex.map(catch_up, (0, 2, 3)):
            print('\n'.join(x))
        ok = [t for t, b in ex.map(lambda t: start_boost(t, go), range(2, 62, 2)) if b]
        print('start boost: A pressed %d to %d frames before the start' % (min(ok), max(ok)))
        on = fly_through(lambda f: True)[0]
        for name, seq in (('A held', lambda f: True), ('no A', lambda f: f < on - 10), ('A let go for 10 frames', lambda f: not on + 4 <= f < on + 14)):
            _, times, full, place = fly_through(seq)
            print('zipper %s, place %d, %s: about %d frames of full power' % (times, place, name, full))
        t, free, hit, _ = shot()
        print('homing shot, nothing done: ends after %d frames, hit %s' % (free, hit))
        jobs = [('loop', 'A+L+DOWN', d) for d in (10, 20, 30, 40, 42, 44, 46, 50, 58)] + [('roll', 'A+L+LEFT', d) for d in (4, 20, 40, 50)]
        for (name, _, d), (_, free, hit, boost) in zip(jobs, ex.map(lambda j: shot(j[1], t, j[2]), jobs)):
            print('  %s after %2d frames: ends after %d, hit %s, boost %s' % (name, d, free, hit, boost))


if __name__ == '__main__':
    main()
