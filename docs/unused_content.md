# Unused content

Addresses are for the USA release. *Static scan* means that nothing in the ROM refers to the item; a number computed at run time could be missed.

## Level

**Slot 17** is a champion stage that no course record uses (all 45 records of `gCourses` were checked). It has the layout pieces of the *Diddy Kong Pilot* (2003) boss levels, and 17 of its 26 objects are where that game's level 17 has them. It is in the USA, European and September 2004 builds.

## Text

No table and no text call uses these (static scan):

| Entry | Text |
|--:|---|
| 30 | MULTIPLAYER WEAPONS |
| 33 | REVERSE CONTROLS |
| 87 | REVERSE |
| 195 | BROOMSTICK CUP UNLOCKED! |
| 199 | RECEIVED GRUNTY GP ROSETTE! |
| 209 | RECEIVED ENDURANCE GP ROSETTE! |
| 277 | YOU CAN NOW RACE AS A FLYING SAUCER! |
| 306–309 | NOT USED 1 to NOT USED 4 |
| 310 | CREDITS |

The options list (`0x08065160`) holds entries 28, 31, 32, 38 and 34, so it skips 30 and 33. Both are on the voxel prototype's options screen. The flying saucer is mentioned in that prototype's text too.

## Front end backgrounds

Five of the 31 backgrounds are never opened (static scan). Their internal names, which no code reads, are `SPRITE GRID` (0), `TITLE PAGE` (1), `MAIN GAME TYPE` (2), `Intro` (4) and `GP Win Endurnace` (28, sic). Opened in a patched ROM, SPRITE GRID is a white grid on black, a sprite test screen; TITLE PAGE is black; MAIN GAME TYPE is the pink jigsaw also used by the menus; Intro is one grey-blue colour; 28 has no layers.

## Code

148 of the 781 functions between `0x08020C00` and `0x08042458` are not reached (static scan). The larger groups:

* An **old race loop** (`scene_main_old`, `0x0803F974`) with its own pause menu and the signature `RSSBP00`. The game uses `0x080040F0`.
* A **scripted credits player** (`0x080403D4`, script at `0x087183C0`).
* **Saving a Time Trial ghost** (`0x080240CC`, `0x080241F4`). The size of a saved ghost is 0, so the game never keeps one.
* Erasing the save, decompressors, palette fades, a screen layout loader and vector maths.

## Item odds that do not add up

In the 4-player dogfight table the last place adds up to 95, not 100, in every tile-based build.
