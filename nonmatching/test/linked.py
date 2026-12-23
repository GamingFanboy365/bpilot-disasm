"""linked.py
Two to four consoles on one link cable (build/emu/bplink, tools/emu), taken through the real menus of the USA game into a race.
Each console has bought other Glowbos. Which ones are on the course of each console, who can shoot them, and do the consoles agree?
Only the unlock flags and the highest course are written to memory, before the consoles are linked; and to shoot a Glowbo, one plane is moved
behind it, on all consoles alike. Takes about two minutes."""
import sys, os, math, subprocess
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ingame                                                                # noqa: E402
import cbuild, bptables                                                      # noqa: E402,E401
T, A, rom = ingame.T, cbuild.Version('usa').addr, bptables.Rom('usa')
FLAGS, G = (A['gUnlockFlags'] & ~3) + 20, A['gGameSetup']                    # the word of the flags 144-175
NAMES = {155: 'GP green', 156: 'GP purple', 157: 'TT green', 158: 'TT purple', 159: 'JC green', 160: 'JC purple'}


class Link:
    """linked consoles that keep running between the calls"""
    def __init__(self, consoles):
        self.p = subprocess.Popen([T + '/build/emu/bplink', T + '/baserom_usa.gba', str(consoles)], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, text=True)

    def __call__(self, script):
        self.p.stdin.write('\n'.join(script) + '\n')
        self.p.stdin.flush()
        r = [self.p.stdout.readline() for x in script if x.startswith('peek')]
        return [[int(x, 16) for x in y.split(':')[1].split()] for y in r]

    def close(self):
        self.p.stdin.close()
        self.p.wait()


def race(bought, alone, track):
    """into the first lap of a track of the Honeycomb Cup, with computer racers or alone; bought: a set of flags for each console"""
    n = len(bought)
    everyone = lambda key: 'tap' + (' ' + key) * n                           # noqa: E731
    s = ['run 600'] + [everyone('A'), 'run 66'] * 7
    s += ['poke %d %d %d' % (i, FLAGS, sum(1 << f - 144 for f in b)) for i, b in enumerate(bought)]
    s += ['poke %d %d 3' % (i, A['gSave'] + 0x234) for i in range(n)]        # the highest course: the tracks of this cup are open
    s += [everyone('DOWN'), 'run 40', everyone('A'), 'run 240', 'tap A', 'run 200']                # Multiplayer; the master starts
    s += (['tap RIGHT', 'run 40'] if alone else []) + [everyone('A'), 'run 100'] * 6
    s += ['run 200'] + ['tap DOWN', 'run 30'] * track + [everyone('A'), 'run 100'] * 5 + ['run 100']
    return s


def objects(link, n):
    """for each console: its gGameSetup.mode, and the class, address, position and data of its objects"""
    start = link(['peek %d %d 8' % (i, A['gRacerObjects']) for i in range(n)])
    pool = [[start[i][0] + 0xA4 * k for k in range(8, 400)] for i in range(n)]
    r = link(['peek %d %d 1' % (i, G) for i in range(n)] + ['peek %d %d 41' % (i, o) for i in range(n) for o in pool[i]])
    out = []
    for i in range(n):
        x = r[n + 392 * i:n + 392 * (i + 1)]
        out.append((r[i][0], start[i], [(y[0] >> 16 & 255, o, y) for o, y in zip(pool[i], x) if 0x02018000 <= y[40] < 0x02040000]))
    return out


def highest(n):
    """new saves: the highest course the consoles agree on, and what they got for each player (0 is a new save)"""
    link = Link(n)
    s = race([()] * n, 1, 0)
    link([x for x in s[:next(i for i, x in enumerate(s) if x == 'tap RIGHT')] if x.split()[2:3] != [str(A['gSave'] + 0x234)]])
    r = link(['peek %d %d 4' % (i, A['gSave'] + 0x238) for i in range(n)])
    link.close()
    return n, ['%X' % x[0] for x in r]


def shown(job):
    bought, alone, track = job
    n = len(bought)
    link = Link(n)
    link(race(bought, alone, track))
    con = objects(link, n)
    assert all(x[0] >> 16 == track for x in link(['peek %d %d 1' % (i, G + 0x1C) for i in range(n)])), 'wrong course'
    found = [[y[40] for c, o, y in x[2] if c == 44] for x in con]
    r = link(['peek %d %d 24' % (i, d) for i in range(n) for d in found[i]] + ['peek %d %d 1' % (i, FLAGS) for i in range(n)])
    link.close()
    kinds, k = [], 0
    for f in found:
        kinds.append(' '.join(('purple', 'green')[x[20]] for x in r[k:k + len(f)]) or 'none')
        k += len(f)
    kept = all(x[0] & 0x1F800 == sum(1 << f - 144 for f in b) for x, b in zip(r[k:], bought))
    return job, [x[0] for x in con], kinds, kept


def shoot(job):
    """console `who` shoots the Glowbo: gBooster...Next and ...Owner on every console afterwards"""
    bought, alone, track, who = job
    n = len(bought)
    link = Link(n)
    link(race(bought, alone, track))
    con = objects(link, n)
    assert all(x[0] >> 16 == track for x in link(['peek %d %d 1' % (i, G + 0x1C) for i in range(n)])), 'wrong course'
    boost = A['gBoosterAutopilotNext' if track == 3 else 'gBoosterBlueNext']
    info = link(['peek %d %d 41' % (i, x[1][who]) for i, x in enumerate(con)])
    for h in range(0, 65536, 8192):
        t, a = [], h / 32768 * math.pi
        for i, x in enumerate(con):
            y = next(y for c, o, y in x[2] if c == 44)
            at = ((0, y[9] - int(9000 * math.sin(a))), (4, 0x800), (8, y[11] - int(9000 * math.cos(a))))
            t += ['poke %d %d %d' % (i, x[1][who] + o + d, v & 0xffffffff) for o in (0x24, 0x30, 0x84) for d, v in at]
            t += ['poke %d %d %d' % (i, info[i][40] + 0xC, h << 16)]
        keys = lambda k: ' '.join(k if i == who else '-' for i in range(n))  # noqa: E731
        for _ in range(4):
            t += ['run 4 ' + keys('B'), 'run 8'] + ['peek %d %d 2' % (i, boost) for i in range(n)]
        r = link(t)
        for k in range(0, len(r), n):
            if all(x[0] != 0xffffffff for x in r[k:k + n]):
                return job, [(x[0], x[1] + 1) for x in r[k:k + n]]
    return job, None


def text(bought):
    return ' | '.join('+'.join(NAMES[f] for f in b) or 'nothing' for b in bought)


if __name__ == '__main__':
    # an argument k/n: only every nth job from the kth on
    jobs = [(b, alone, track) for alone in (0, 1) for track in (0, 3) for g, p in [((155, 156), (157, 158))[alone]]
            for b in (((), ()), ((g, p), ()), ((), (g, p)), ((g,), (p,)))]
    jobs += [(((157, 158), ()), 0, 0), (((155, 156), ()), 1, 0), (((), (), (156,)), 0, 0), (((), (), (), (157,)), 1, 3)]
    shots = [(((156,), ()), 0, 0, 1), (((), (157,)), 1, 3, 0)]
    if len(sys.argv) > 1:
        k, n = map(int, sys.argv[1].split('/'))
        jobs, shots = jobs[k::n], shots[k::n]
    with ThreadPoolExecutor(4) as ex:
        a = [ex.submit(shown, j) for j in jobs]
        b = [ex.submit(shoot, j) for j in shots]
        for n, r in ex.map(highest, (2, 3, 4)[k::n] if len(sys.argv) > 1 else (2, 3, 4)):
            print('%d new saves: highest course in link mode %s' % (n, ' | '.join(r)), flush=True)
        for f in a:
            (bought, alone, track), mode, kinds, kept = f.result()
            print('%s, mode %s, %s; bought: %s; on the course: %s%s' % (('Spiral Mountain', '', '', 'Hailfire Peaks')[track], mode,
                  'linked players alone' if alone else 'with computer racers', text(bought), ' | '.join(kinds), '' if kept else '; own flags CHANGED'), flush=True)
        for f in b:
            (bought, alone, track, who), r = f.result()
            print('bought: %s; player %d shoots it: booster and owner on each console %s' % (text(bought), who + 1, r))
