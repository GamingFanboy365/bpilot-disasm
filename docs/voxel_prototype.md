# The voxel prototype

A build with a complete front end and a voxel race engine. The release uses neither this renderer nor this program: it went back to the engine of *Diddy Kong Pilot* (2003), see [dkp2003_comparison.md](dkp2003_comparison.md).

Tested in an emulator unless marked *(code)* or *(text)*.

## Program

`game_loop` (`0x0802872C`) switches on the main mode at `0x03000278`: 0 menus, 1 race, 2 legal screen, 3 debug menu, 4 page viewer. `voxel_level_init` (`0x08015630`) copies one of two ARM renderers to the heap and keeps its address in `0x03000150`: `0x08015E30` for the champion stages, `0x08016970` for every other course.

## Debug menu

Press **L** on any front-end screen. L again returns.

| Keys | |
|---|---|
| Up / Down | LEVEL or SPRITE VIEWER |
| R + Left / Right | previous / next level (0–54) |
| A | start |

Sprite viewer (271 sprites): R + D-pad changes the sprite, Up / Down the animation, Left / Right the speed, A steps a frame, R + A steps back, SELECT + Up / Down scales, SELECT + Left / Right flips, B closes. The code prints numbers beside the labels, but none show up in the emulator.

In a race:

* Hold **SELECT** to fly freely and through walls with the D-pad; with R as well, change height and strafe (`debug_free_move`, `0x0803F874`).
* On the pause menu, **L** wins the race at once (`0x080377B2`); in a Grand Prix the next race follows. It may need a few taps, since a press counts for one frame only and the race loop is slower than that. **R** loses it: in a Grand Prix the player is put last with 0 points (tested).
* A + B + SELECT + START resets *(code)*.

## Levels

All 55 entries load.

| Entries | |
|---|---|
| 0–12 | background pages: SPRITE GRID, TITLE PAGE, MAIN GAME TYPE, FRONTEND, Intro, four Speech pages, Trophy Page, Win_page, Multiplayer_results, Legal Page |
| 13 | **Trev Test Zone**: Spiral Mountain's map with another palette, playable, broken lap counter. The credits name Trevor Attwood as lead programmer, so it is probably his |
| 14–29 | T1–T16: Spiral Mountain, Treasure Trove Cove, Chilly Chasm, Clanker's River, Lava Jetty, Terrydactyland, Freezeezy Peak, Jolly Rogers Lagoon, Cauldron Keep, Gobi's Valley, Breegull Beach, Hail Fire Peaks, Jinxy's Dunes, Witchy World, Steamy Vents, Mayahem_Temple |
| 30–45 | T17–T32: the same maps in other colours, names ending in R |
| 46–53 | Boss Challenge1–8: one map in eight colour sets |
| 54 | Credits |

**Chilly Chasm** and **Lava Jetty** are not in the release under these names; it has Grunty Industries and Freezing Furnace instead.

### Layouts shared with the release

The names do not go with the layouts. The line through the gates of each course was laid over the paths of the computer racers on the sixteen courses of the release *(computed)*:

| Voxel course | Same layout as | In DKP 2003 | How close |
|---|---|---|---|
| Chilly Chasm | Freezeezy Peak | Chilly Length | bend for bend: the directions along the two lines correlate to 0.996, and the lines lie 13 cells apart on average on a lap of 2,700 |
| Breegull Beach | Cauldron Keep | Icy Passage | the same long straight, the same two pairs of bends, drawn more freely: 0.924, 32 cells |

Both are turned the same way as in the release (within 3 degrees), and at nearly the same scale, 0.31 and 0.30 cells to a unit of the release. The release's checkpoints on these two courses are byte for byte those of DKP 2003, so the layouts are shared with that game. Two different courses of the release reach up to 0.91, but only simple rings; for Breegull Beach it is the picture that decides, not the number. The other fourteen, Lava Jetty and the courses with names that both games use included, match no course of the release.

## Renderer

How a frame is drawn, step by step, is in [voxel_engine.md](voxel_engine.md).

Both renderers are the same 2,864 bytes of ARM code (`0x08015E30`, `0x08016970`) but for three instructions: 512 cells of map width for the champion stages, 1024 for the rest *(all read from the code)*.

* The picture is 120 columns, each two pixels wide. For every column `voxel_cast_ray` walks from the camera into the map and draws the land from the bottom up, nearest cell first, so nothing is drawn twice.
* Every step is one cell long. The way through the 32 x 32 tiles is worked out once per column and kept on the stack; tiles that lie wholly below the line of sight are skipped.
* The routine **writes into itself**: according to the direction of the ray it replaces instructions of its own loop before it runs. This is why it is copied to RAM.
* A table of 121 cosines, 30° to either side in half degrees, evens out the distance across the screen.
* `voxel_fill_sky` remembers the top line of each column for both frame buffers and only repaints the sky where it changed.

## Differences from the release

* Grand Prix races have five laps; Time Trial and Jiggy Challenge three. The release always has three.
* **Three planes** (beginner, standard, expert) to choose from, bought from Cheato. A new save skips the menu; it was seen by forcing the unlock check `0x0800A68C`.
* The first champion duel is not a dogfight: the player must steal four red notes and bring each to the centre before Kazooie does the same with blue ones (tested by moving the plane in memory: touching a red note picks it up, and after the fourth reaches the centre the race is won). The second duel, level 47, is a different contest: fly through five numbered hoops in order.
* English only. LANGUAGE and five language names are in the text, but no menu shows them.
* Multiplayer stops at an empty puzzle screen without a partner. A link cable was not tested.

## Voxel maps

`tools/find_voxel.py render <dir>` draws them all, and `tools/assets.py` extracts them as PNGs that can be edited and put back. Its output was compared with the running game for levels 14, 16, 28, 40 and 46: no cell differs.

* A course is 1024 × 1024 cells, a boss map 512 × 512. A map is an index grid of 32 × 32-cell tiles, some of them compressed.
* There are two layers: **height** and **colour**. Light is painted into the colours.
* **Collision** does not use the map. It is a separate mesh of polygons in a BSP tree, 18 in all.
* Behind the track stands one of seven panoramas; colours 224–239 cycle for water and lava.

Assets are in 11 banks (offsets at `0x080531D4`): palettes, sprites, three for menu pages, collision, object lists, waypoints, text, maps and a palette for the legal screen. An asset's header gives compression and size. Compression 5 is static and 6 adaptive Huffman coding; all 489 assets unpack to exactly their stated size.

Level records (42 of `0x24` bytes at `0x08DA6B80`): +0 id, +4 name, +8 flags, +0xA palette, +0xC sky colours, +0xE collision, +0x10 objects, +0x12 waypoints, +0x16 height, +0x18 colour, +0x1A panorama, +0x1C speed of the colour cycling.

## Music

Nine songs and 61 sound effects, in the release's format. Songs 0–6 have the same events as songs 0, 6, 14, 15, 17, 18 and 26 of the USA build, and song 7 is nearly its 28. Song 8 matches no song of the release.

**The races have no music**, and songs 0 to 5 are never played. `race_main` (`src/voxel_race.c`) stops the music and starts none, except for song 7 in the fly-over behind the title. The menus play 6, 7 and 8. In a Grand Prix race, and in 12 courses started from the debug menu, no song was playing *(tested)*.

The choice of songs is there, though: `page_music_play` gives song 0 to courses 14, 17, 29, 30, 33 and 45, song 2 to 15, 21, 24, 31, 37 and 40, and song 4 to 16, 20, 32 and 36. These are the courses of the release's music too: it plays the first pair (0 and 6) on Spiral Mountain, Clanker's River and Mayahem Temple, the second (14 and 15) on Treasure Trove Cove, J. Roger's Lagoon and Breegull Beach, and the third (17 and 18) on Freezeezy Peak, Freezing Furnace and Cauldron Keep. The first six courses are the same in both lists; for song 4 this build names Chilly Chasm and Freezeezy Peak. Only menu pages are ever passed to `page_music_play`, though. Songs 1, 3 and 5, which the release plays in the last lap of the same courses' music, are named nowhere. Put in the place of song 7, all six play *(tested)*.

## Details from the code

* **REVERSE CONTROLS does nothing in single player.** `players_create` (`0x0803FF46`) reads the option and overwrites it with 1 in the next instruction, so the local player always has the same setting. Over the link cable each player's own option is used.
* The start lights beep three times and turn green after a random 30 to 39 frames (`gRaceState->startDelay`). The computer's planes wait that long plus -5 to 31 frames, so some start early and others late.
* The options menu writes the end byte of a default name one byte behind its four-byte block (`state_55_options`).
* The interrupt handler of the link cable (`0x080151F0`) is ARM code that `link_init` copies to RAM.

* **Records of Rare's times**: when Cheato's item puts in Rare's times (`speech_update`), the initials of the race records are written over the names of the lap records, and the other way round.
* **Time behind** in the race results (`results_update`) is worked out from the wrong bits (`timeBehind & 15`), so the seconds are wrong.
* **Flying back through a gate**: `player_update` works out the gate behind twice and drops the second result, so the next waypoint is still the one ahead. This affects the computer's planes, a plane that steers an egg, and finished planes.

## How the planes fly

From the matched C in `src/voxel_plane_update.c` and `src/voxel_ai.c`. Nothing here was measured in play. Speeds are per update; 0x100 is one unit.

* **One function for everyone.** The computer's decisions are turned into keys, then `player_update` flies every plane, so walls, rolls, rings and the start boost apply to the computer too. In the release it has a function of its own, without walls or stunts ([flight model](flight_model.md)).
* **Steering:** R with left or right turns tighter. The nose goes up or down to 0x3800 (about 79 degrees) for players; the release allows 0x1800. It levels out without a key.
* **Stunts:** only a barrel roll, by R twice with a direction, which pushes the plane sideways. There is no loop.
* **Start boost:** a test of reaction. The first A after the green light sets the speed to a value that starts at 0x800 and shrinks by 0x40 a frame; if that is above the plane's top speed it is held for 20 updates. A held during the countdown gives nothing. The release rewards holding A before the start instead.
* **Walls:** the plane bounces. Its movement is mirrored at the wall, halved and fades away. The speed left depends on the angle: all of it along a wall, none straight into it. A wall also ends a turbo. The release turns the plane along the wall.
* **Ceiling:** every course has a height limit, and a plane above it is mirrored back below. There are no zones of height that slow it down.
* **Boost rings:** the plane is turned towards the ring's direction, then flies off fast. Holding A uses the boost up twice as fast.

## Unused in this build

* **Map 8**, an earlier colour map of Spiral Mountain. 4.4% of the cells differ from the final one: rivers stop before the edge of the map, waterfalls are plain light blue, and there are a stray square of water on the track and four stray pieces of rock.
* A **test collision mesh** (17) of two triangles, and two empty object lists.
* The **saucer** (class 8) has finished code: it flies the course to the best placed plane other than its owner's. Nothing creates it, and the two weapons 1 and 3 (icons: a grey animal and a saucer) do nothing *(code)*.
* A **lens flare** whose start function has no caller *(code)*.
* Two **reading loops** (`0x08027E00`, `0x08027E30`) that read the same bytes 1,792 times, probably a speed test, and stubs of a key recorder that return -1.
* **Ghosts**: the size of a saved ghost is 0 and `ghost_save` has no caller.
* 72 copies of the list of unlock flags for the link cable, 15.5 KB, of which one is read. It was probably defined in a header that every source file included.
* Object classes `0x41` and `0x42` have no picture and are placed nowhere.
* Songs 0 to 5, see "Music".
* **No removed course.** Each map brings its own tiles, and in all 35 maps every tile is used, so there are no scraps of other maps. Map 8 is the only map without a level. The 17 collision meshes of the levels have no unused corners or unreachable parts either, and the 16 of the race courses follow the land of their course *(computed)*.

### Text

No code and no reachable table asks for these of the 262 entries. All callers of the text functions are in C, and every table they read was followed *(code)*.

| Entry | Text |
|--:|---|
| 0 | SELECT A SLOT |
| 16, 17 | LAP, WRONG WAY |
| 48, 49 | BOTTLES, GRUNTY |
| 112 | OF 4 |
| 182–184 | three greetings of Bottles before a Jiggy Challenge: "ARE YOU READY FOR THE JIGGY CHALLENGE?", "YOU THINK YOU CAN OUTPERFORM ME, DO YOU?", "I'M FEELING LUCKY TODAY, PUNK." |
| 195, 196 | two of Gruntilda: "TRYING TO BEAT ME? POINTLESS!", "JIGGY CHALLENGE? WASTE OF TIME IF YOU ASK ME." |
| 213 | TRADE PAGES? YES / NO |
| 234–238 | PLAYER 1 to PLAYER 4, PLEASE WAIT |
| 243–246 | WINNER!, SECOND!, THIRD!, FOURTH! |
| 259–261 | Match!, Win!, Lose! |

The greetings have speech numbers (60–62, 73, 74), but only 59 and 72, the first ones, are ever said.

### Fonts, palettes and pages

Every loader and table was followed for the menu pages, palettes, page graphics, collision meshes, object lists, waypoints and maps *(code; the palettes read in the menus and in all 40 levels were also logged, and none of the unused ones was among them)*.

* **Two fonts**: page tiles 1 (narrow, 129 characters) and 2 (blackletter, 69 characters). Both are still in the release, see `unused_content.md`.
* **28 of the 214 palettes** are named by nothing: 1, 5, 8, 9, 11, 16, 84–90, 97, 99, 100, 102, 105, 110, 111, 116, 133, 149, 169, 192 and 207–209. The recognisable ones:
  * 84–90 colour the racing sprite of the Jinjo (7) blue, green, orange, light blue, pink, red and yellow. The game only uses 83, purple.
  * 116 is a blue lamp for the start lights, next to the red (115) and green (117).
  * 169 is a course palette of greys and browns. No map in the ROM looks finished with it.
  * 192 is a sky from violet to pale orange, after the skies of the boss stages (186–191).
  * 11, 16, 100, 110 and 209 are copies of palettes in use.
* **Pages 0, 1, 2 and 4** (SPRITE GRID, TITLE PAGE, MAIN GAME TYPE, Intro) are only reached through the debug menu.
* **Level 13**, Trev Test Zone, is only reached through the debug menu too, and is the only user of object list 2 and waypoints 0.
* All waypoints, page blocks and page layouts are in use.

### Cheato's shop

`gShopItems` (`0x08050DB0`) has 22 items. Six of them need unlock flag `0xAA`, which nothing sets, so they are never offered *(code)*. With their condition changed in a patched ROM they appear and can be bought *(tested for the saucer)*.

| Item | Name | Pages | Flag | What Cheato says |
|--:|---|--:|--:|---|
| 15 | SAUCER MODE | 10 | 0xA0 | YOU CAN NOW RACE AS A FLYING SAUCER! |
| 16–20 | SECRET 1 to SECRET 5 | 10 | 0xA2–0xA6 | FOURTH! (entries 247–251, clearly a stand-in) |

Nothing tests their flags, so buying them has no effect. The same goes for two items that are on sale: **SPECIAL WEAPONS** (item 12, 10 pages, flag `0x97`), after which Cheato's speech is empty, and **STOP N SWAP** (item 21, 999 pages, flag `0xA7`), whose only reward is the joke that the release has too *(both bought in a patched ROM)*.

### Sprites

Every sprite number in the C code, its tables and the object classes was collected and compared with the 271 sprites, and the 43 object lists were read for the classes the courses place. Only the debug menu's sprite viewer, which goes through all numbers, shows these:

| Sprite | |
|--:|---|
| 12, 13 | **two more racers**: an orange figure with a brimmed olive hat, and one with a blue cap. They follow the sprites of the nine characters (3-11), have palettes of their own (95, 96) and pictures from every side. Put in Banjo's place in `gCharRacerSprites` they race and roll as he does *(tested)*. Nothing in the ROM names them |
| 14 | the places 1st to 8th, large |
| 15 | a film camera |
| 16 | a control pad, with none or one of the four directions lit |
| 18 | a white star that flashes up, 5 pictures |
| 39 | two arrows, right turn and U-turn |
| 66, 67 | heads of Banjo and Kazooie with arrows, and with music notes. The September 2004 prototype has the one with the notes as its icon for Dogfight |
| 141 | a tick |
| 164 | a small burst of orange bits, 3 pictures |
| 224 | a tiny corner, 8 pixels |
| 225 | belongs to object class 0, a dummy that nothing creates |
| 229, 232, 238, 239, 244, 245 | two fir trees, a light green bush and three flowers. Their object classes 25, 28, 34, 35, 40 and 41 work like the other plants, but no object list has them |
| 257 | a bar of six honeycombs, from full to empty |
| 264-268 | plain yellow and light blue rectangles |
| 270 | small stars in blue, green and red, 16 pictures each |
