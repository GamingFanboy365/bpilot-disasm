"""articles.py [glowbos | champions]
Checks the Glowbo and Champion Challenge articles (tools/wiki.py) in the running USA game: which Glowbo is on each course,
which unlock flags show it in which kind of race, how many hits each champion takes and what the honeycombs give.
Unlock flags, items, energy and the random numbers are written to memory; the game does the rest. Each half takes
about a minute."""
import sys, random, collections
from concurrent.futures import ThreadPoolExecutor
from rules import A, G, T, TMP, OBJ, INFO, emu, ver, rom, s32
import ingame                                                                # noqa: E402
import wiki                                                                  # noqa: E402
from compare_dkp import load                                                 # noqa: E402
FLAGS = (A['gUnlockFlags'] & ~3) + 20                                        # the word of the flags 144-175
POOL = [OBJ[0] + 0xA4 * i for i in range(8, 400)]
BOSS, CHAMPION = A['gPlayerBossAi'], A['gBossAi']
ITEMS = {1: 'Ice Egg', 2: 'Triple Ice Egg', 3: 'Fire Egg', 4: 'Triple Fire Egg', 6: 'Golden Feather', 7: "Mumbo's Head"}


def glowbos(job):
    """course, mode of gRaceParams, bought flags -> [(kind, laps)]"""
    c, mode, ids = job
    s = ingame.race(ver, rom, c)
    s = s[:-2] + ['poke %d %d' % (FLAGS, sum(1 << i - 144 for i in ids)), 'poke %d %d' % (A['gRaceParams'] + 0x50, mode)] + s[-2:] + ['run 420']
    found = [x[40] for x in emu(s + ['peek %d 41' % o for o in POOL]) if x[0] >> 16 & 255 == 44 and 0x02018000 <= x[40] < 0x02030000]
    return job, [(x[0], x[1]) for x in (emu(s + ['peek %d 2' % (p + 0x50) for p in found]) if found else [])]


def heads(c):
    """hits with Mumbo's Head until the champion of course c has no energy left"""
    s = ingame.race(ver, rom, c) + ['run 400']
    for k in range(24):
        s += ['poke %d 65536' % (INFO[0] + 0x84), 'poke %d %d' % (INFO[0] + 0x68, 7 << 16), 'run 2', 'run 4 B'] + ['run 20', 'peek %d 1' % (INFO[1] + 0x84)] * 13
    e = [s32(x[0]) for x in emu(s)]
    n = next(k for k, x in enumerate(e) if x <= 0)
    return c, sum(y < x for x, y in zip([65536] + e, e[:n + 1]))


def honeycomb(c, n=300):
    """the first honeycomb is collected n times, each time with other random numbers"""
    fly = ['poke %d %d' % (BOSS + o, v) for o, v in ((0x60, 0x900), (0x6C, 0x900), (0x74, 0), (0x14, 0))] + ['poke %d 65536' % (INFO[0] + 0x84), 'run 2']
    s, f = ingame.race(ver, rom, c) + ['run 880'], '%s/honeycomb%d' % (TMP, c)
    r = emu(s + (fly + ['peek %d 1' % (INFO[0] + 0x68)]) * 200)
    k = next(k for k in range(200) if r[k][0] >> 16) - 10
    emu(s + fly * k + ['save ' + f])
    rng, s = random.Random(c), []
    for _ in range(n):
        s += ['load ' + f, 'poke %d %d' % (A['gRngB'], rng.getrandbits(32))] + fly * 16 + ['peek %d 1' % (INFO[0] + 0x68)]
    return c, collections.Counter(x[0] >> 16 for x in emu(s))


def test_glowbos(ex):
    w, bad = load('usa'), 0
    for (c, _, _), found in ex.map(glowbos, [(c, 1, (155, 156)) for c in range(32)]):
        article = [(x[0], sum(1 << i for i, y in enumerate(x[2]) if y)) for x in wiki.glowbos(w, rom.u32(rom.t['courses'] + 0x1C * c + 4)) if x[1] == c // 16]
        if sorted(found) != sorted(article):
            bad += 1
            print('course %d: game %s, article %s' % (c, found, article))
    print('Glowbos: %d of 32 courses as in the article' % (32 - bad))
    jobs = [(c, m, ids) for c in (0, 3) for m, ids in ((1, ()), (1, (155,)), (1, (156,)), (2, (155, 156)), (2, (157, 158)), (3, (157, 158)), (3, (159, 160)))]
    for (c, m, ids), found in ex.map(glowbos, jobs):
        print('  course %d, mode %d, flags %s: %s' % (c, m, ids, ' '.join(('purple', 'green')[x[0]] for x in found) or 'none'))


def test_champions(ex):
    combs = [ex.submit(honeycomb, c) for c in (32, 34, 37)]
    for c, n in ex.map(heads, range(32, 40)):
        print("%s: %d hits with Mumbo's Head" % (wiki.BOSSES[c - 32][1], n))
    for c, n in (x.result() for x in combs):
        print('%s, first honeycomb: %s' % (wiki.BOSSES[c - 32][1], ', '.join('%s %.0f%%' % (ITEMS.get(k, k), 100 * v / sum(n.values())) for k, v in sorted(n.items()))))


if __name__ == '__main__':
    with ThreadPoolExecutor(4) as pool:
        for name in sys.argv[1:] or ('glowbos', 'champions'):
            {'glowbos': test_glowbos, 'champions': test_champions}[name](pool)
