#!/usr/bin/env python3
"""
Write the data-driven wiki articles (wiki/*.md, MediaWiki wikitext): courses,
boss stages, battle maps, cups, characters, items.  The other articles
(builds, unused content, ...) are written by hand and not touched.

Needs baserom_usa.gba, baserom_proto.gba and baserom_dkp2003.gba.
"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from compare_dkp import load, level_blobs, objects   # noqa: E402

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(TOP, 'wiki')
B = 0x08000000
GAME = "''[[Banjo-Pilot]]''"
DKP = "''Diddy Kong Pilot'' (2003 build)"
TECH = ("== Technical details ==\n''Addresses are for the USA release (SHA-1 "
        "<code>58551d404c46b14ce3611dbfb70848e05bec2dac</code>).''\n\n")

# course order (gCourses) -> name, DKP 2003 course, its reverse
COURSES = ['Spiral Mountain', "Jinxy's Dunes", 'Freezeezy Peak', 'Hailfire Peaks', 'Treasure Trove Cove', "Clanker's River",
           'Grunty Industries', "Gobi's Valley", 'Freezing Furnace', 'Mayahem Temple', 'Steamy Vents', "J. Roger's Lagoon",
           'Witchyworld', 'Breegull Beach', 'Terrydactyland', 'Cauldron Keep']
DKP_COURSE = {5: ('Steamy Swoop', 'Monkey Rift'), 10: ('Plain Pursuit', 'Plateau Patrol'), 7: ('Chilly Length', 'Arctic Rumble'),
              12: ('Magma Spurt', 'Ember Trouble'), 6: ('Shore Strife', 'Rapid Sands'), 2: ('Jungle Jostle', 'Simian Field'),
              13: ('Temple Heat', 'Cinder Slam'), 4: ('Wild Wilderness', 'Savannah Air'), 9: ('Frosty Feud', 'Snow Business'),
              8: ('Vine Rush', 'Gibbons Gate'), 14: ('Speedy Show', 'Fiery Divide'), 11: ('Reef Encounter', 'Monkey Bay'),
              15: ('Lava Dispute', 'Sanctum Shoot'), 16: ('Frantic Beach', 'Coastal Chaos'), 3: ('Prairie Dash', 'Sunset Shindig'),
              1: ('Icy Passage', 'Tundra Tumble')}
CUPS = ['Honeycomb', 'Jiggy', 'Beehive', 'Feather', 'Pumpkin', 'Cauldron', 'Skull', 'Broomstick']
BOSSES = [('Kazooie Klash', 'Kazooie'), ('Humba Horror', 'Humba Wumba'), ('Banjo Brawl', 'Banjo'), ('Bottles Bother', 'Bottles'),
          ('Jolly Roger Joust', 'Jolly Roger'), ('Mumbo Maul', 'Mumbo Jumbo'), ('Klungo Karnage', 'Klungo'), ('Grunty Gallop', 'Gruntilda')]
MAPS = ["Mumbo's Mountain", 'Temple Tussle', 'Arctic Blast', 'Rusty Bucket Bay']
# character slot -> name, DKP 2003 character in the same slot
CHARS = [('Humba Wumba', 'Klap Trap'), ('Jinjo', 'Dixie Kong'), ('Kazooie', 'Diddy Kong'), ('Jolly Roger', 'Kritter'),
         ('Mumbo Jumbo', 'Funky Kong'), ('Banjo', 'Donkey Kong'), ('Klungo', 'Klump'), ('Gruntilda', 'K. Rool'), ('Bottles', 'Cranky Kong')]
START = ('Banjo', 'Kazooie', 'Mumbo Jumbo', 'Jinjo')
FIELDS = {9: 'Turning rate', 10: 'Turning response', 13: 'Top speed', 17: 'Top climbing speed', 20: 'Top diving speed'}
CLASSES = [(15, "Item honeycombs (''powerup'')"), (20, "Zippers (''booster'')"), (45, "Blue boosters (''booster_blue'')"),
           (46, "Autopilot boosters (''booster_autopilot'')"), (24, "Musical notes (''kong'')"), (27, "Jiggies (''silvercoin'')"),
           (44, "Balloon objects (''balloon'')"), (4, "Scenery (''static'')"), (8, "Starting positions (''start_pos'')")]
ITEMS = [('Ice Egg', 1, 'Zinger', 'dropped behind the plane; a racer that hits it crashes', '0x0801ECF8'),
         ('Triple Ice Egg', 2, 'three Zingers', 'three Ice Eggs', '0x0801ECF8'),
         ('Fire Egg', 3, 'Pink Buzz', 'flies at the next racer ahead', '0x0801CFBC'),
         ('Triple Fire Egg', 4, 'three Pink Buzzes', 'three Fire Eggs', '0x0801CFBC'),
         ('Turbo Trainers', 5, 'TNT Barrel', 'a short burst of speed (60 frames)', '0x0801F1CC'),
         ('Golden Feather', 6, 'Rambi', 'temporary invincibility', '0x0800C1C4'),
         ("Mumbo's Head", 7, 'Wrench Barrel', 'strikes the other racers with lightning', '0x0801F560'),
         ('Saucer of Peril', 8, 'Blue Buzz', 'hunts down the racer in first place', '0x0801DFC8')]
ODDS = [(0x7164A8, 'single-player races (byte-identical to Diddy Kong Pilot 2003)'), (0x716388, 'Jiggy Challenge'), (0x715DE8, '2-player dogfight'),
        (0x715CC8, '3-player dogfight'), (0x715BA8, '4-player dogfight')]


def write(name, text, cats):
    text = text.rstrip() + '\n\n' + '\n'.join('[[Category:%s]]' % c for c in ['Banjo-Pilot'] + cats) + '\n'
    open(os.path.join(OUT, name.replace(' ', '_') + '.md'), 'w', encoding='utf-8').write(text)


def table(head, rows):
    return '{| class="wikitable"\n! ' + ' !! '.join(head) + '\n' + ''.join('|-\n| ' + ' || '.join(map(str, r)) + '\n' for r in rows) + '|}\n'


def main():
    os.makedirs(OUT, exist_ok=True)
    u, p, a = load('usa'), load('proto'), load('dkp2003')
    d = u.d
    bu, bp, ba = level_blobs(u, 30), level_blobs(p, 30), level_blobs(a, 34)
    rec = [struct.unpack_from('<7I', d, 0x59A4C + 28 * k) for k in range(45)]
    lv = lambda L: u.sym['gLevelHeaders'] - B + 0x94 * L   # noqa: E731

    def pieces(L, other, n=30):
        ks = [nm for (l, nm) in bu if l == L]
        return [nm for nm in ks if other.get((L, nm)) == bu[L, nm]], ks

    for k, name in enumerate(COURSES):
        L = rec[k][1]
        cup, cup2 = CUPS[k // 4], CUPS[4 + k // 4]
        c, pos = objects(u, L)
        dc, dpos = objects(a, L)
        same, allp = pieces(L, ba)
        psame, _ = pieces(L, bp)
        dn, dr = DKP_COURSE[L]
        np_ = struct.unpack_from('<Hh', d, u.ptr(lv(L) + 0x38))[1]
        cp = u.u32(u.ptr(lv(L) + 0x5C))
        ordn = ('first', 'second', 'third', 'fourth')[k % 4]
        t = "'''%s''' is a race course in %s. It is the %s course of the [[Cups in Banjo-Pilot|%s Cup]].\n\n== In the game ==\n" % (name, GAME, ordn, cup)
        t += ("Races last three laps. Flown in the opposite direction, the course returns as '''%s R''', the %s course of the %s Cup in the Grunty GP. "
              "In [[Jiggy Challenge (Banjo-Pilot)|Jiggy Challenge]] six Jiggies are placed on the course.\n\n" % (name, ordn, cup2))
        t += "== Origin ==\nThe course is ''%s'' from the unreleased %s, whose reverse version is called ''%s''. " % (dn, DKP, dr)
        t += "Both games keep it in level slot %d. Of its %d objects, %d are of the same kind and at exactly the same place as in the older game" % (
            L, sum(c.values()), len(pos & dpos))
        lab = {'hits': 'terrain polygons', 'checkpoints': 'lap checkpoints', 'flyby': 'intro flyby', 'camera': 'camera path', 'autopilot': 'autopilot path', 'bg_a': 'ground tiles', 'bg_c': 'a background tileset', 'bg_d': 'a background tileset'}
        s = []
        for nm in same:
            q = lab.get(nm.replace('_rev', ''))
            if q and q not in s:
                s.append(q)
        t += ', and these pieces of data are byte-identical: %s.\n\n' % ', '.join(s)
        t += TECH + table(['Property', 'Value'], [
            ('Course records (<code>gCourses</code>)', '%d, and %d for the reverse' % (k, k + 16)), ('Level slot', L),
            ('Level header', '<code>0x%08X</code>' % (lv(L) + B))] +
            [(n, c[q]) for q, n in CLASSES if c[q]] + [('Lap checkpoints', cp), ("Computer racers' path (nodes)", np_)])
        t += '\nThe [[Banjo-Pilot (September 29, 2004 prototype)|September 29, 2004 prototype]] has %d of the course\'s %d data pieces in identical form.\n' % (len(psame), len(allp))
        t += '\n== See also ==\n* [[Courses in Banjo-Pilot]]\n* [[Banjo-Pilot and Diddy Kong Pilot]]'
        write('%s (Banjo-Pilot)' % name, t, ['Banjo-Pilot courses'])

    # overview
    rows = [('[[%s (Banjo-Pilot)|%s]]' % (n, n), CUPS[k // 4], CUPS[4 + k // 4] + ' (reverse)', rec[k][1], '%s / %s' % DKP_COURSE[rec[k][1]]) for k, n in enumerate(COURSES)]
    t = "%s has '''16 race courses''', each also raced in reverse, plus eight stages for the [[Champion Challenge|champion duels]] and four [[Battle maps in Banjo-Pilot|dogfight maps]].\n\n" % GAME
    t += table(['Course', 'Bottles GP cup', 'Grunty GP cup', 'Level slot', 'In Diddy Kong Pilot (2003), forward / reverse'], rows)
    t += '\nAll sixteen are the courses of the unreleased %s in the same level slots; see [[Banjo-Pilot and Diddy Kong Pilot]].\n' % DKP
    write('Courses in Banjo-Pilot', t, ['Banjo-Pilot courses'])

    rows = [('%s Cup' % c, 'Bottles GP' if i < 4 else 'Grunty GP', ', '.join('[[%s (Banjo-Pilot)|%s]]' % (n, n + (' R' if i > 3 else '')) for n in COURSES[4 * (i % 4):4 * (i % 4) + 4]),
             BOSSES[i][0], '[[%s (Banjo-Pilot)|%s]]' % (BOSSES[i][1], BOSSES[i][1])) for i, c in enumerate(CUPS)]
    t = "'''Cups''' are the stages of the Grand Prix modes of %s. A cup is four races with 10, 8, 6, 4, 3, 2, 1 and 0 points for first to eighth place; a placing in the top three earns a duel against the reigning champion (the [[Champion Challenge]]).\n\n" % GAME
    t += table(['Cup', 'Mode', 'Courses', 'Champion stage', 'Champion'], rows)
    t += ('\nThe Grunty GP uses the same courses in reverse. Two more Grand Prix have no fixed cups: the Endurance GP runs all sixteen courses, and the Jinjo GP picks six at random. '
          "Winning is rewarded with a bronze, silver, gold or platinum trophy; platinum needs first place in every race.\n\n''Source: the game's own text and its course table at <code>0x08059A4C</code>.''\n")
    write('Cups in Banjo-Pilot', t, ['Banjo-Pilot modes'])

    rows = [(i + 1, s, '[[%s (Banjo-Pilot)|%s]]' % (w, w), CUPS[i] + ' Cup', rec[32 + i][1]) for i, (s, w) in enumerate(BOSSES)]
    t = "The '''Champion Challenge''' is the duel at the end of each cup in %s: a one-on-one fight in the sky against the cup's champion.\n\n== In the game ==\nThe player and the champion shoot at each other. Each has an energy bar, and the first whose bar runs out loses. A place in the top three of the cup is needed to enter.\n\n" % GAME
    t += table(['#', 'Stage', 'Champion', 'Cup', 'Level slot'], rows)
    t += "\n" + TECH + ("The stages are levels 18 to 25. All share the same checkpoint, edge, flyby and camera data, which is byte-identical to the boss levels of the %s. "
         "Level 17 is a ninth stage of the same kind that no course record uses (see [[Unused content in Banjo-Pilot]]). The fights are run by the object classes <code>player_boss</code> (50), <code>boss_monitor</code> (51), <code>boss_marker</code> (52) and <code>comp_boss</code> (53).\n" % DKP)
    write('Champion Challenge', t, ['Banjo-Pilot modes'])

    rows = []
    for i, n in enumerate(MAPS):
        L = rec[40 + i][1]
        c, pos = objects(u, L)
        _, pp = objects(p, L)
        rows.append((n, L, c[15], c[8], sum(c.values()), len(pos ^ pp) and '%d of %d objects moved' % (len(pos - pp), sum(c.values())) or 'none'))
    t = "The '''battle maps''' are the four arenas of the multiplayer dogfight mode in %s. Each is unlocked at [[Cheato (Banjo-Pilot)|Cheato's]] shop.\n\n" % GAME
    t += table(['Map', 'Level slot', 'Item honeycombs', 'Starting positions', 'Objects', 'Changed since the September 29, 2004 prototype'], rows)
    t += '\nUnlike the race courses, these maps have little in common with the battle levels of the %s. They are the newest levels in the game, and the ones still being changed most between the September prototype and release.\n' % DKP
    write('Battle maps in Banjo-Pilot', t, ['Banjo-Pilot courses'])

    # characters
    ct = u.sym['gCharInfo'] - B
    r = [struct.unpack_from('<27i', d, u.ptr(ct + 4 * k)) for k in range(9)]
    at = 0x84DF24
    ra = [struct.unpack_from('<29i', a.d, struct.unpack_from('<I', a.d, at + 4 * k)[0] - B) for k in range(9)]
    old = [[x[0], x[1]] + list(x[4:]) for x in ra]          # DKP records have two fields more, at +0x08/+0x0C
    rows = []
    for k, (n, o) in enumerate(CHARS):
        rows.append(('[[%s (Banjo-Pilot)|%s]]' % (n, n), 'from the start' if n in START else 'unlocked', r[k][13], r[k][9], r[k][10], o))
        cup = [CUPS[i] for i, b in enumerate(BOSSES) if b[1] == n]
        t = "'''%s''' is a playable character in %s, %s.\n\n== In the game ==\n" % (n, GAME, 'available from the start' if n in START else "unlocked during the game")
        if cup:
            t += "%s is the reigning champion of the %s Cup and is met in the [[Champion Challenge]] ''%s''.\n" % (n, cup[0], [b[0] for b in BOSSES if b[1] == n][0])
        t += "\n" + TECH + "Character slot %d (record <code>0x%08X</code>, sprite %d).\n\n" % (k, struct.unpack_from('<I', d, ct + 4 * k)[0], r[k][1])
        t += table(['Property', n, '%s, same slot in Diddy Kong Pilot (2003)' % o], [(f, r[k][i], ra[k][i + 2]) for i, f in FIELDS.items()])
        diff = [f for i, f in FIELDS.items() if r[k][i] != ra[k][i + 2]]
        t += '\n%s took over the slot of %s, %s.\n' % (n, o, 'with ' + ' and '.join(x.lower() for x in diff) + ' changed' if diff else 'with the same handling')
        t += '\n== See also ==\n* [[Characters in Banjo-Pilot]]'
        write('%s (Banjo-Pilot)' % n, t, ['Banjo-Pilot characters'])
    rows.sort(key=lambda x: -x[2])
    t = "%s has '''nine playable characters'''. [[Banjo (Banjo-Pilot)|Banjo]], [[Kazooie (Banjo-Pilot)|Kazooie]], [[Mumbo Jumbo (Banjo-Pilot)|Mumbo Jumbo]] and a purple [[Jinjo (Banjo-Pilot)|Jinjo]] can be picked from the start.\n\n" % GAME
    t += table(['Character', 'Available', 'Top speed', 'Turning rate', 'Turning response', 'Same slot in Diddy Kong Pilot (2003)'], rows)
    t += "\nThe numbers are the values in each character's record. The records did not change at all between the September 29, 2004 prototype, the USA and the European release.\n"
    write('Characters in Banjo-Pilot', t, ['Banjo-Pilot characters'])

    # items
    t = "'''Items''' in %s come from the honeycombs on the courses. Which one a racer gets is random and depends on the race position.\n\n" % GAME
    t += table(['Item', 'Effect', 'Type', 'Fired by', 'Same type in Diddy Kong Pilot (2003)'], [(n, e, ty, '<code>%s</code>' % f, o) for n, ty, o, e, f in ITEMS])
    t += "\nTypes 9 and 10 are the pairs left after using one egg of a triple.\n\n== Odds ==\nChance in percent, by race position. <code>weaponInit</code> (<code>0x0801F9D8</code>) picks the table for the mode.\n"
    for o, what in ODDS:
        v = [struct.unpack_from('<8i', d, o + 32 * i) for i in range(9)]
        n = max(i + 1 for i in range(8) if any(x[i] for x in v))
        t += '\n=== %s ===\n' % (what[0].upper() + what[1:]) + 'Table <code>0x%08X</code>.\n' % (o + B)
        t += table(['Item'] + ['%d%s' % (i + 1, ('st', 'nd', 'rd')[i] if i < 3 else 'th') for i in range(n)],
                   [(ITEMS[i][0],) + v[i + 1][:n] for i in range(8)] + [("''Total''",) + tuple(sum(x[i] for x in v) for i in range(n))])
    t += ("\nMultiplayer races use four more tables (<code>0x08715F08</code>, <code>0x08716028</code>, <code>0x08716148</code>, <code>0x08716268</code>), all alike: "
          "the single-player table with one change, 4th place gets Mumbo's Head 5 and the Golden Feather 25 instead of 0 and 30.\n")
    t += ("\nThe last column of the 4-player dogfight table adds up to only 95. In the [[Banjo-Pilot (September 29, 2004 prototype)|September 29, 2004 prototype]] the 3-player table had the same kind of mistake "
          "(90 in third place), which was corrected for the release.\n")
    write('Items in Banjo-Pilot', t, ['Banjo-Pilot items'])
    print(len(os.listdir(OUT)), 'articles')


if __name__ == '__main__':
    main()
