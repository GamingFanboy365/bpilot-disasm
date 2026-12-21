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
* On the pause menu, **L** wins the race at once (`0x080377B2`); in a Grand Prix the next race follows. It may need a few taps, since a press counts for one frame only and the race loop is slower than that. **R** sets result 2, whose effect in a Grand Prix was not tested.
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

**Chilly Chasm** and **Lava Jetty** are not in the release, which has Grunty Industries and Freezing Furnace instead.

## Differences from the release

* Grand Prix races have five laps; Time Trial and Jiggy Challenge three. The release always has three.
* **Three planes** (beginner, standard, expert) to choose from, bought from Cheato. A new save skips the menu; it was seen by forcing the unlock check `0x0800A68C`.
* The first champion duel is not a dogfight: the player must steal four red notes and bring each to the centre before Kazooie does the same with blue ones *(text and radar icons; picking one up was not reproduced)*.
* English only. LANGUAGE and five language names are in the text, but no menu shows them.
* Multiplayer stops at an empty puzzle screen without a partner. A link cable was not tested.

Text never seen on screen, though not proven unused: SELECT A SLOT, HEAD TO HEAD, BOSS CHALLENGE, `Match! / Win! / Lose!`, link cable errors, SECRET 1–5.
