"""articles.py [glowbos | champions | items | boosts | multiplayer]
Checks the Glowbo, Champion Challenge and Items articles (tools/wiki.py) in the running USA game: which Glowbo is on each course,
which unlock flags show it in which kind of race, how many hits each champion takes and what the honeycombs give.
Unlock flags, items, energy and the random numbers are written to memory; the game does the rest. The parts take
one, one, four, one and one minute."""
import sys, math, random, collections
from concurrent.futures import ThreadPoolExecutor
from rules import A, G, R, T, TMP, OBJ, INFO, emu, ver, rom, s32, zipper
import ingame                                                                # noqa: E402
import wiki                                                                  # noqa: E402
from compare_dkp import load                                                 # noqa: E402
FLAGS = (A['gUnlockFlags'] & ~3) + 20                                        # the word of the flags 144-175
POOL = [OBJ[0] + 0xA4 * i for i in range(8, 400)]
BOSS, CHAMPION = A['gPlayerBossAi'], A['gBossAi']
ITEMS = {1: 'Ice Egg', 2: 'Triple Ice Egg', 3: 'Fire Egg', 4: 'Triple Fire Egg', 5: 'Turbo Trainers', 8: 'Saucer of Peril', 6: 'Golden Feather', 7: "Mumbo's Head"}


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


TABLES = {('race', 8): 'gItemOddsGrandPrix', ('Jiggy Challenge', 2): 'gItemOddsQuickRace', ('dogfight', 2): 'gItemOddsMode6Players2',
          ('dogfight', 3): 'gItemOddsMode6Players3', ('dogfight', 4): 'gItemOddsMode6Players4',
          ('multiplayer', 8): 'gItemOddsMode4', ('linked', 2): 'gItemOddsMode5Players2', ('linked', 3): 'gItemOddsMode5Players3',
          ('linked', 4): 'gItemOddsMode5Players4'}
MODES = {'race': 0, 'Jiggy Challenge': 2, 'multiplayer': 4, 'linked': 5}     # of gGameSetup; linked: a race without the computer
# a race of linked players looks at the distance to the leader as well: (place, track nodes behind), the column is place + nodes / 2
LINKED = [(2, 0, 0), (2, 1, 0), (2, 1, 1), (2, 1, 4), (2, 1, 20), (3, 2, 0), (3, 2, 3), (4, 3, 0), (4, 3, 5)]


def item_race(kind, racers):
    """bprun commands into a race of this kind; its item odds have to be the ones the article names"""
    c = 40 if kind == 'dogfight' else 0
    s = ingame.race(ver, rom, c)
    k = next(i for i, x in enumerate(s) if x.startswith('poke %d ' % (G + 0x20)))
    s[k] = 'poke %d %d' % (G + 0x20, racers << 16 | rom.u32(rom.t['courses'] + 0x1C * c + 4))
    if kind != 'dogfight':
        s.insert(k, 'poke %d %d' % (G, MODES[kind]))
    else:
        s = s[:-3] + ['poke %d %d' % (A['gRacePlayerCount'], racers)] + s[-2:]
    return s + ['run 420']


def lead_by(s, place, behind):
    """pokes that keep the player this many track nodes behind racer 1"""
    (own,), (other,) = emu(s + ['peek %d 1' % (d + 0x74) for d in INFO[:2]])
    return ['poke %d %d' % (INFO[1] + 0x74, other & 0xffff0000 | (own & 0xffff) + behind & 0xffff),
            'poke %d %d' % (G + 0x40, 0x03020001 if not place else 0x02000100)]


def boost(job):
    """frames of full power of the Turbo Trainers and of the first zipper, of the Golden Feather: (seen, by the rule)"""
    kind, racers, place, behind = job
    s = item_race(kind, racers)
    keep = ['poke %d %d' % (G + 0x30, 0x07060500 & ~255 | place)] + (lead_by(s, place, behind) if kind == 'linked' else [])
    column, out = min(7, place + (behind >> 1 if kind == 'linked' else 0)), []
    extra = lambda n: (column * 0x2492 * n) >> 16                            # noqa: E731
    full = lambda r: next(x[1] for x in r if x[0] == 3)                      # the timer: a crash can end a boost early  # noqa: E731
    for item in (5, 6):
        use = keep + ['poke %d %d' % (INFO[0] + 0x68, item << 16), 'poke %d 2' % INFO[0]]
        r = emu(s + use + (keep + ['run 2 A', 'peek %d 2' % (R + 0x24), 'peek %d 1' % INFO[0]]) * 330)
        out.append((full(r[::2]), 60 + extra(60)) if item == 5 else (2 * sum(x[0] >> 12 & 1 for x in r[1::2]), 300 + extra(300)))
    (x, _, z), h, (base, more) = zipper()
    a = h / 32768 * math.pi
    at = ((0, (x << 8) - int(30000 * math.sin(a))), (4, 0x800), (8, (z << 8) - int(30000 * math.cos(a))))
    s = s + ['poke %d %d' % (OBJ[0] + o + d, v & 0xffffffff) for o in (0x24, 0x30, 0x84) for d, v in at] + ['poke %d %d' % (INFO[0] + 0xC, h << 16)]
    r = emu(s + (keep + ['run 2 A', 'peek %d 2' % (R + 0x24)]) * 200)
    out.append((full(r), (base + extra(more)) * 0xCCCC >> 16))   # A is held: 80 percent
    return job, out


def odds(job, n=300):
    """the player collects the same honeycomb n times in this place, this many track nodes behind the leader"""
    kind, racers, place, behind = job
    column = min(7, place + (behind >> 1))
    s, table = item_race(kind, racers), A[TABLES[kind, racers]]
    used = emu(s + ['peek %d 1' % A['gItemOdds']])[0][0]
    assert used == table, '%s: the game uses the table %08x' % (job, used)
    combs = [x for x in emu(s + ['peek %d 41' % o for o in POOL]) if x[0] >> 16 & 255 == 15 and 0x02018000 <= x[40] < 0x02030000]
    there = emu(s + ['peek %d 1' % x[40] for x in combs])                    # state 0: nobody has just taken it
    comb = next(x for x, state in zip(combs, there) if not state[0] & 0xffff)
    save = '%s/odds%s%d%d%d' % (TMP, kind[0], racers, place, behind)
    rng, want = random.Random(place), [rom.u32(table + 4 * (i * 8 + column)) for i in range(9)]
    lead = lead_by(s, place, behind) if kind == 'linked' else []
    s += ['save ' + save]
    for _ in range(n):
        s += ['load ' + save, 'poke %d %d' % (A['gRngB'], rng.getrandbits(32)), 'poke %d 0' % (INFO[0] + 0xC)]
        s += ['poke %d %d' % (OBJ[0] + o + d, v) for o in (0x24, 0x30, 0x84) for d, v in ((0, comb[9]), (4, comb[10]), (8, comb[11] - 6000))]
        s += ['poke %d %d' % (G + 0x30, 0x07060500 & ~255 | place), *lead, 'run 2 A'] * 8 + ['peek %d 1' % (INFO[0] + 0x68)]
        s += ['peek %d 1' % INFO[0]]
    r = emu(s)
    assert all(x[0] & 9 for x in r[1::2]), '%s: a honeycomb was missed' % (job,)       # the icon is spinning
    got = collections.Counter(x[0] >> 16 for x in r[::2])
    return job, want, [100 * got[i] / n for i in range(9)]


def linked_glowbos(job):
    """Glowbos on course c with these bought, by the mode of gRaceParams (5 multiplayer with computer racers, 7 without)"""
    c, mode, racers, ids = job
    s = ingame.race(ver, rom, c)
    k = next(i for i, x in enumerate(s) if x.startswith('poke %d ' % (G + 0x20)))
    s[k:k + 1] = ['poke %d %d' % (G, {5: 4, 7: 5}[mode]), 'poke %d %d' % (G + 0x20, racers << 16 | rom.u32(rom.t['courses'] + 0x1C * c + 4)),
                  'poke %d %d' % (FLAGS, sum(1 << i - 144 for i in ids)), 'poke %d %d' % (A['gRaceParams'] + 0x50, mode)]
    s += ['run 420']
    found = [x[40] for x in emu(s + ['peek %d 41' % o for o in POOL]) if x[0] >> 16 & 255 == 44 and 0x02018000 <= x[40] < 0x02030000]
    return job, [('purple', 'green')[x[1]] for x in (emu(s + ['peek %d 2' % (p + 0x4C) for p in found]) if found else [])]


def autopilot(job, c=3):
    """the player flies through the yellow booster of Hailfire Peaks: (speed on autopilot, by the rule), in top speeds"""
    kind, racers, place, behind = job
    s = ingame.race(ver, rom, c)
    k = next(i for i, x in enumerate(s) if x.startswith('poke %d ' % (G + 0x20)))
    s[k:k + 1] = ['poke %d %d' % (G, MODES[kind]), 'poke %d %d' % (G + 0x20, racers << 16 | rom.u32(rom.t['courses'] + 0x1C * c + 4))]
    s += ['run 420']
    keep = ['poke %d %d' % (G + 0x30, 0x07060500 & ~255 | place)] + (lead_by(s, place, behind) if kind == 'linked' else [])
    b = next(x for x in emu(s + ['peek %d 41' % o for o in POOL]) if x[0] >> 16 & 255 == 46 and 0x02018000 <= x[40] < 0x02030000)
    h = b[0x15] >> 16
    a = h / 32768 * math.pi
    at = ((0, b[9] - int(12000 * math.sin(a))), (4, 0x800), (8, b[11] - int(12000 * math.cos(a))))
    ident = emu(s + ['peek %d 1' % b[40]])[0][0]                             # as if its Glowbo had been shot
    s += ['poke %d %d' % (A['gBoosterAutopilotNext'], ident), 'poke %d 0' % A['gBoosterAutopilotOwner'], 'run 4']
    s += ['poke %d %d' % (OBJ[0] + o + d, v & 0xffffffff) for o in (0x24, 0x30, 0x84) for d, v in at] + ['poke %d %d' % (INFO[0] + 0xC, h << 16)]
    r = emu(s + (keep + ['run 2 A', 'peek %d 1' % INFO[0], 'peek %d 1' % (INFO[0] + 0x48)]) * 260)
    fast = [s32(y[0]) for x, y in zip(r[::2], r[1::2]) if x[0] & 0x800000]
    column = min(7, place + (behind >> 1 if kind == 'linked' else 0))
    return job, max(fast, default=0) / 65536, (((0x8000 // 7 * column * 0xE000) >> 15) + 0x16000) / 65536


def lightning(who):
    s = ingame.race(ver, rom, 0) + ['run 330', 'poke %d %d' % (INFO[who] + 0x68, 7 << 16), 'poke %d 2' % INFO[who]]
    r = emu(s + (['run 2 A'] + ['peek %d 1' % d for d in INFO]) * 180)
    return who, {i: 2 * sum(bool(r[8 * k + i][0] & 0x2000) for k in range(180)) for i in range(8) if any(r[8 * k + i][0] & 0x2000 for k in range(180))}


def saucer(job):
    """launched from the last place on course c: the place at launch and at the catch of the racer that it catches"""
    c, wait = job
    s = ingame.race(ver, rom, c) + ['run %d' % (420 + wait), 'poke %d %d' % (INFO[0] + 0x68, 8 << 16), 'poke %d 2' % INFO[0], 'run 4 A']
    data = next((x[40] for x in emu(s + ['peek %d 41' % o for o in POOL]) if x[0] >> 16 & 255 == 0x17 and 0x02018000 <= x[40] < 0x02030000), None)
    if data is None:
        return None
    r = emu(s + ['peek %d 2' % (G + 0x30)] + ['run 4', 'peek %d 4' % data, 'peek %d 2' % (G + 0x30)] * 700)
    k = next((k for k in range(700) if r[2 * k + 1][0] == 3 and r[2 * k + 1][2] == 0), None)
    return k and tuple((x[r[2 * k + 1][3] // 4] >> r[2 * k + 1][3] % 4 * 8 & 255) + 1 for x in (r[0], r[2 * k + 2]))


def test_items(ex):
    for (kind, racers, place, behind), want, got in ex.map(odds, [(k, n, p, 0) for k, n in TABLES if k != 'linked' for p in range(n)] + [('linked', *x) for x in LINKED]):
        print('%s, %d racers, place %d%s: %s' % (kind, racers, place + 1, ', %d nodes behind' % behind if behind else '', ', '.join(
            '%s %.0f%% (%d)' % (ITEMS.get(i, 'nothing'), got[i], want[i]) for i in range(9) if want[i] or got[i])))
    for who, slow in ex.map(lightning, (0, 6)):
        print("Mumbo's Head of racer %d: frames slowed down %s" % (who, slow or 'none'))
    got = list(ex.map(saucer, [(c, wait) for c in (0, 2, 4, 9) for wait in (0, 300, 600, 900)]))
    print('Saucer of Peril, 16 launches: (place at launch, place at the catch) of the racer it catches: %s' % got)


def test_boosts(ex):
    jobs = [('race', 8, p, 0) for p in (0, 3, 7)] + [('linked', *x) for x in ((2, 0, 0), (2, 1, 0), (2, 1, 1), (2, 1, 4), (2, 1, 9), (2, 1, 20), (3, 2, 4), (4, 3, 0), (4, 3, 6))]
    for (kind, racers, place, behind), got in ex.map(boost, jobs):
        print('%s, %d racers, place %d, %d nodes behind: frames (by the rule) %s' % (kind, racers, place + 1, behind, ', '.join(
            '%s %d (%d)' % (n, *x) for n, x in zip(('Turbo Trainers', 'Golden Feather', 'zipper'), got))))


def test_multiplayer(ex):
    jobs = [(c, m, n, ids) for c in (0, 3) for m, n in ((5, 8), (7, 2)) for ids in ((155, 156), (157, 158), (159, 160))]
    for (c, m, n, ids), found in ex.map(linked_glowbos, jobs):
        print('course %d, mode %d, %d racers, flags %s: %s' % (c, m, n, ids, ' '.join(found) or 'none'))
    jobs = [('race', 8, 0, 0), ('race', 8, 7, 0), ('multiplayer', 8, 3, 0)] + [
        ('linked', *x) for x in ((2, 0, 0), (2, 1, 0), (2, 1, 4), (2, 1, 9), (2, 1, 20), (3, 2, 4), (4, 3, 0), (4, 3, 6))]
    for (kind, racers, place, behind), got, want in ex.map(autopilot, jobs):
        print('%s, %d racers, place %d, %d nodes behind: autopilot at %.2f of the top speed (%.2f)' % (kind, racers, place + 1, behind, got, want))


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
        for name in sys.argv[1:] or ('glowbos', 'champions', 'items', 'boosts', 'multiplayer'):
            {'glowbos': test_glowbos, 'champions': test_champions, 'items': test_items, 'boosts': test_boosts, 'multiplayer': test_multiplayer}[name](pool)
