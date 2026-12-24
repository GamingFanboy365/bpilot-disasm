# Banjo-Pilot and Diddy Kong Pilot (2003 build)

*Banjo-Pilot* started as *Diddy Kong Pilot*. This compares the ROMs directly: `tools/compare_dkp.py <version>` for data, `tools/match_dkp.py` for code. The Diddy Kong Pilot ROM is the 2003 build, SHA-1 `0cb385781742c25bf9d4cbeae8e83f7750af48db`.

The short version: under the new characters and scenery, the released game is the 2003 Diddy Kong Pilot. The voxel prototype is not; it is a separate engine, though two of its courses have the layouts of Chilly Length and Icy Passage (see [voxel_prototype.md](voxel_prototype.md)).

## Courses

All sixteen race courses are Diddy Kong Pilot courses, in the same level slots. The lap checkpoints (all but one course), intro flybys and camera paths are byte-identical, and most objects stand at the same coordinates. New are the ground, the horizon, the paths of the computer racers and the course edges.

| Banjo-Pilot | Slot | Diddy Kong Pilot 2003 (forward / reverse) | Objects in the same place |
|---|--:|---|--:|
| Spiral Mountain | 5 | Steamy Swoop / Monkey Rift | 76 of 87 |
| Jinxy's Dunes | 10 | Plain Pursuit / Plateau Patrol | 84 of 93 |
| Freezeezy Peak | 7 | Chilly Length / Arctic Rumble | 75 of 81 |
| Hailfire Peaks | 12 | Magma Spurt / Ember Trouble | 100 of 106 |
| Treasure Trove Cove | 6 | Shore Strife / Rapid Sands | 68 of 77 |
| Clanker's River | 2 | Jungle Jostle / Simian Field | 87 of 132 |
| Grunty Industries | 13 | Temple Heat / Cinder Slam | 146 of 173 |
| Gobi's Valley | 4 | Wild Wilderness / Savannah Air | 77 of 100 |
| Freezing Furnace | 9 | Frosty Feud / Snow Business | 77 of 86 |
| Mayahem Temple | 8 | Vine Rush / Gibbons Gate | 63 of 126 |
| Steamy Vents | 14 | Speedy Show / Fiery Divide | 102 of 103 |
| J. Roger's Lagoon | 11 | Reef Encounter / Monkey Bay | 87 of 96 |
| Witchyworld | 15 | Lava Dispute / Sanctum Shoot | 68 of 96 |
| Breegull Beach | 16 | Frantic Beach / Coastal Chaos | 77 of 81 |
| Terrydactyland | 3 | Prairie Dash / Sunset Shindig | 91 of 110 |
| Cauldron Keep | 1 | Icy Passage / Tundra Tumble | 69 of 81 |

The eight champion stages (slots 18–25) and the unused slot 17 reuse the boss level data of Diddy Kong Pilot. The four battle maps (26–29) are mostly new work: Mumbo's Mountain and Arctic Blast still share 13% and 26% of their terrain polygon data with the older game's battle levels 21 and 23, the other two almost nothing.

### The walls moved in

The lap gates stayed, but the walls of all sixteen courses were redrawn, and every course leaves less room to fly. The painted ground did not change: on fifteen courses the ground map has the same layout, tile for tile, and at least 99.8% of its pixels have the same colour number. *Diddy Kong Pilot*'s walls stand loosely around the track and let a plane cut across the ground beside it, while those of *Banjo-Pilot* follow the edge of the track closely, step by step on courses such as Witchyworld and Grunty Industries. Only Cauldron Keep was painted again, with a narrower track (7% of its ground differs) *(computed; the walls were drawn over the ground maps of both games)*. Width between the walls, measured across each lap gate of the USA build (median, forward direction) *(computed)*:

| Course | DKP 2003 | September 2004 | USA | Narrower by | Gates that are narrower |
|---|--:|--:|--:|--:|--:|
| Spiral Mountain | 256 | 195 | 195 | 24% | 21 of 22 |
| Jinxy's Dunes | 290 | 210 | 210 | 28% | 13 of 15 |
| Freezeezy Peak | 230 | 171 | 171 | 25% | 23 of 24 |
| Hailfire Peaks | 294 | 177 | 183 | 38% | 32 of 32 |
| Treasure Trove Cove | 327 | 190 | 190 | 42% | 21 of 22 |
| Clanker's River | 222 | 185 | 185 | 17% | 24 of 25 |
| Grunty Industries | 337 | 197 | 197 | 41% | 28 of 28 |
| Gobi's Valley | 271 | 211 | 211 | 22% | 24 of 28 |
| Freezing Furnace | 255 | 212 | 212 | 17% | 15 of 16 |
| Mayahem Temple | 261 | 206 | 206 | 21% | 22 of 22 |
| Steamy Vents | 226 | 166 | 168 | 25% | 23 of 24 |
| J. Roger's Lagoon | 312 | 215 | 224 | 28% | 42 of 47 |
| Witchyworld | 268 | 151 | 151 | 44% | 15 of 15 |
| Breegull Beach | 282 | 198 | 200 | 29% | 18 of 18 |
| Terrydactyland | 298 | 207 | 207 | 31% | 32 of 32 |
| Cauldron Keep | 263 | 151 | 155 | 41% | 46 of 46 |

The European walls are those of the USA build. The two games treat a wall alike: a plane is turned away from it from the line on, within about 2 units (`player_track_edges`, compared in the code). A single gate can mislead where the track splits, so the median is given.

**The two directions.** Each course has one pair of walls for each direction. In *Diddy Kong Pilot* the two pairs were drawn separately and differ on every course: 46 to 91% of their length is more than 10 units from the other pair. In *Banjo-Pilot* they are nearly the same line, with 0 to 18%. One wall is missing in *Diddy Kong Pilot*: the inner wall of Tundra Tumble (the reversed Icy Passage, `0x87D2F50`) is a list of length 0, the only empty one of the race courses of the two games. *Banjo-Pilot* has a wall of 51 pieces there (Cauldron Keep, `0x86A4940`) *(computed)*.

Without the wall a plane can fly straight across the middle of Tundra Tumble. In a copy of the ROM with an inner wall put in (that of Icy Passage, turned round), the same steering was held on the track. It is not much of a shortcut: a gate counts when the plane crosses its endless line, so laps through the middle do count, but every line still has to be crossed in order, and flying back over one takes it off again. With a simple autopilot and about 20 tries for each start, the best two laps took 4,821 frames without the wall and 4,959 with it, 3% less; a better line may gain more *(tested in the emulator)*.

## Characters

Nine slots in both games, with almost the same handling values. Two fields of the 2003 record (+0x08, +0x0C) are reduced to one, so the later fields moved by a word or two.

| Slot | Banjo-Pilot | Diddy Kong Pilot 2003 | Top speed (BP / DKP) | Turning (BP / DKP) |
|--:|---|---|---|---|
| 0 | Humba Wumba | Klap Trap | 950 / 950 | 200, 25 / 250, 40 |
| 1 | Jinjo | Dixie Kong | 960 / 960 | 230, 25 / 230, 25 |
| 2 | Kazooie | Diddy Kong | 970 / 960 | 176, 20 / 176, 20 |
| 3 | Jolly Roger | Kritter | 970 / 960 | 176, 30 / 176, 30 |
| 4 | Mumbo Jumbo | Funky Kong | 980 / 980 | 176, 20 / 176, 20 |
| 5 | Banjo | Donkey Kong | 980 / 980 | 176, 20 / 176, 20 |
| 6 | Klungo | Klump | 990 / 990 | 160, 18 / 160, 15 |
| 7 | Gruntilda | K. Rool | 1000 / 1000 | 150, 16 / 150, 12 |
| 8 | Bottles | Cranky Kong | 1326 / 1326 | 281, 22 / 281, 22 |

The roles carry over too. Bottles has Cranky's part: he explains the modes, races you in the challenge mode (Jiggy Challenge was Cranky Challenge) and flies the same far too fast plane.

## Items

The eight item types have the same numbers and jobs:

| Type | Banjo-Pilot | Diddy Kong Pilot 2003 |
|--:|---|---|
| 1, 2 | Ice Egg, Triple Ice Egg | Zinger, three Zingers |
| 3, 4 | Fire Egg, Triple Fire Egg | Pink Buzz, three Pink Buzzes |
| 5 | Turbo Trainers | TNT Barrel |
| 6 | Golden Feather | Rambi |
| 7 | Mumbo's Head | Wrench Barrel |
| 8 | Saucer of Peril | Blue Buzz |

Type 5 changed its effect, from a barrel dropped on the track to a speed boost. The odds table for single-player races is byte-identical; the multiplayer race tables differ only in 4th place, and the battle tables were redone.

## Sound and graphics

* 195 of the 396 audio samples in Banjo-Pilot are in Diddy Kong Pilot as well (which has 343).
* All 28 songs of Diddy Kong Pilot are in Banjo-Pilot, note for note, as songs 0–27. Six more were added (three in the September prototype).
* 27 entries of the sprite table (177 against 136) are identical.
* The sprite container, level header (30 × 0x94 bytes), object class table (64 × 16 bytes), hit polygon and path formats are the same.

## Code

Diddy Kong Pilot was compiled with a different compiler or settings, so few functions are byte-identical (26 with the USA release). Compared by constants, structure offsets, calls and RAM use, 420 of its 903 functions pair with one here. In a hold-out test of known pairs, 114 were found, 1 was wrong and 25 were not matched. Names from these pairs carry the note `like DKP 2003` with a score in `config/<build>/symbols.txt`; treat low scores as suggestions.

## Leftovers that show the way

* The September 2004 prototype still has *Diddy Kong Pilot*'s rivalry table (`gCharBiasTable`, 324 bytes) unchanged, and the functions around it. The release dropped both.
* The release stores the course data of a *Diddy Kong Pilot* boss level eight extra times, two of its course backgrounds and several of its palettes. See [unused_content.md](unused_content.md).
* **The Glowbos are the target balloons.** In *Diddy Kong Pilot* a balloon that opens boosters sways in all three directions by sine and cosine and rises when a player comes near (`act_balloon`, `0x080203BC` there). In *Banjo-Pilot* the same objects (class 44, still `balloon`) are drawn as Glowbos, purple for the blue boosters and green for the autopilot booster, and only appear once Cheato has sold them (`init_balloon`). The code still sets how far and how fast it sways and still works out how near a player is, but the code that moves it is gone (`src/race_big_balloon.c`).
