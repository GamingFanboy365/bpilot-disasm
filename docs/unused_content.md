# Unused content

Addresses are for the USA release. *Static scan* means that nothing in the ROM refers to the item; a number computed at run time could be missed.

## Level

**Slot 17** is a champion stage that no course record uses (all 45 records of `gCourses` were checked). It has the layout pieces of the *Diddy Kong Pilot* (2003) boss levels, and 17 of its 26 objects are where that game's level 17 has them. It is in the USA, European and September 2004 builds.

## Music

Songs 4, 5 and 19 are never requested in the USA, European and September 2004 builds (static scan). All three are unchanged from *Diddy Kong Pilot* (2003), where they play in the menus, on the title screen and on Cranky's screen. `tools/songs.py` lists every song.

## Sound effects

Every sound number that reaches `snd_play` and the `gamesfx_play` functions was collected from the C code, with the tables of voices, boss shots and characters and the random ranges. The rest of `gSfxTable` is never asked for:

| Build | Sounds | Not asked for | Recordings never heard | Of these in *Diddy Kong Pilot* (2003) |
|---|--:|--:|--:|--:|
| USA, Europe | 313 | 69 | 58 | 36 |
| September 2004 prototype | 302 | 74 | 63 | 41 |
| Voxel prototype | 61 | 13 | 13 | 1 |

The others share their recording with another number that is played.

* **USA, Europe:** 135, 138, 139, 143-145, 147-150, 155, 166-170, 173, 177, 178, 182, 184, 187, 189, 192, 199, 200, 211-213, 217-220, 225, 231, 234-236, 242-245, 252, 254-258, 262, 263, 278-281, 284-292, 296-299, 301, 311
* **September 2004 prototype:** the same without 168, 220, 252, 290, 291, 296 and 311, which it plays or does not have, and with 171, 175, 188, 197, 198, 224, 237, 246, 250, 260, 282 and 283, which the release plays
* **Voxel prototype:** 20, 29, 30, 39, 42, 47-50, 53, 58-60. 20, 29, 30 and 39 are in no other build

311 is new in the release and unused all the same. 252, 284 to 289, 292 and 296 to 299 are sounds of the voxel prototype.

As a check, the numbers looked up in `gSfxTable` were recorded in 8 runs through menus and races of each build with random keys: 66, 56 and 16 different sounds, all of them on the list of those asked for.

## Sprites

No level, table or code was found to use these, and none was read while each of the 45 courses ran for about 30 seconds in an emulator. That is good evidence, not proof.

| Sprite | |
|---|---|
| 94 | a pterodactyl on a nest, looking around, 12 frames. In the USA and European builds only, not in either prototype, so it was added late. It may be Terry, who has his nest on top of Terrydactyland in *Banjo-Tooie*: the prototype's two ostriches left this game's Terrydactyland in the same months. Nothing in the ROM names it. Put into a level by hand it is drawn and moves properly |
| 42 | a chequered ball |
| 62 | a red and yellow propeller or flower |
| 113, 114 | pieces of ice |
| 121, 122 | clouds |
| 125 | a chequered balloon |
| 30, 31, 33 | further copies of the battle map frame |
| 159, 163, 169 | minimap markers |

180–183 (the time record labels) and 188–195 (the pause menu's questions "restart" and "quit") in other languages are in the USA ROM, but only the European code draws them.

**Speeds for the Grunty GP.** `race_start` sets `raceKind` to 0 for both the Bottles and the Grunty GP. Row 1 of `gCompSpeedByClass` (0.95 of the top speed instead of 0.86) is only selected in Grunty's Time Trial, which has no computer racers, and the second column of `gBossShotSpeed` never. In the September prototype the Jinjo GP uses row 1, and row 3 is unused.

**Only in the September prototype: a crocodile balloon.** Its sprite 125 is a hot-air balloon shaped like a crocodile with a crown, with a basket below. It is byte-identical to sprite 127 of *Diddy Kong Pilot* (2003), which does not use it either: in both ROMs no course places it, no code was found that asks for it, and it was not loaded while every course ran in an emulator. The released versions dropped it.

**Only in the September prototype: two finished podium sprites.** The front end sprites 164 (Klungo) and 165 (Jolly Roger) are the celebrating figures of the release, but `gCharWinSprites` still names their portraits (67, 69) and nothing else asks for them (static scan). With the numbers put into the table they appear and move properly.

**Leftover in use: the ostrich.** Sprite 93 is byte-identical to sprite 102 of *Diddy Kong Pilot* and looks like Expresso from *Donkey Kong Country*, though nothing in the ROM names it. One stands on Jinxy's Dunes in the release. The September prototype has two more on Terrydactyland.

## Objects

* The **TNT launcher** (class 41, `0x0801303C`) still has working code, but nothing found places or creates one. *Diddy Kong Pilot* has four in a battle level.
* `winlevel` (class 47) is an empty stub.

## Debug camera

Camera mode 3 (`camera_debug_fly`, `0x08010568` in all three tile-based builds) detaches the camera from the plane and records a path for it. `camera_race_start` can select it, but no call passes 3. Tested in the USA release in an emulator: it still works. During a race, write 3 to the word at offset 4 of the camera's data (the pointer at `gCamera` + 0xA0; `0x02019450` in the race this was tested in, but look the pointer up).

| Buttons | |
|---|---|
| Up, Down, Left, Right | fly forwards and back, turn |
| A + direction | move up, down and sideways |
| B + direction | tilt up and down, turn |
| L | add the current position to the path |
| SELECT | close the path into a loop and play it |
| R | counts through the points and does nothing with them; *Diddy Kong Pilot* (2003) still has the messages of its version ("Added point", "Cannot add any more points") |

The plane goes on flying and reacts to the same buttons.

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

The options list (`0x08065160`) holds entries 28, 31, 32, 38 and 34, so it skips 30 and 33. Both are on the voxel prototype's options screen. The flying saucer is what Cheato says there about SAUCER MODE, a shop item that is never offered (see `voxel_prototype.md`, which also lists that build's unused text).

## Front end sprites

Every sprite the menus ask for was collected from the C code and its tables, and compared with the 161 sprites of the USA release and the 149 of the September prototype. Nothing asks for these:

| USA, Europe | September prototype | |
|--:|--:|---|
| 83 | 79 | a small red and white plane with an empty cockpit and a turning propeller, 4 frames |
| 15 | in use | the heads of Banjo and Kazooie with music notes. The prototype's icon for Dogfight; the release has another (16) and kept this one |
| 110 | not there | the second Gruntilda, see "Small tables" |
| in use | 164, 165 | Klungo and Jolly Roger celebrating, see above |

## Front end backgrounds

Five of the 31 backgrounds are never opened (static scan). Their internal names, which no code reads, are `SPRITE GRID` (0), `TITLE PAGE` (1), `MAIN GAME TYPE` (2), `Intro` (4) and `GP Win Endurnace` (28, sic). Opened in a patched ROM, SPRITE GRID is a white grid on black, a sprite test screen; TITLE PAGE is black; MAIN GAME TYPE is the pink jigsaw also used by the menus; Intro is one grey-blue colour; 28 has no layers.

## Code

148 of the 781 functions between `0x08020C00` and `0x08042458` are not reached (static scan). The larger groups:

* An **old race loop** (`scene_main_old`, `0x0803F974`) with its own pause menu and the signature `RSSBP00`. The game uses `0x080040F0`.
* A **scripted credits player** (`0x080403D4`, script at `0x087183C0`).
* **Saving a Time Trial ghost** (`0x080240CC`, `0x080241F4`). The size of a saved ghost is 0, so the game never keeps one.
* Erasing the save, decompressors, palette fades, a screen layout loader and vector maths.

* **Time formats**: `format_time` knows six styles, among them hours and minutes; every caller asks for the same one.
* **Fixed-point routines** at `0x760`–`0x82F` (four kinds of 64-bit products) and three colour conversions at `0xD40`.
* **Straight-edged window shapes, colour conversions and sprite helpers** without callers; `config/usa/symbols.txt` marks them "no caller".
* **The voxel engine's view test** (`feobj_cull_list`, `0x08000C20`, all builds after the voxel prototype): sorts objects by whether they are inside the four edges of a view. It is nearly the same code as `obj_list_frustum_split` of the voxel prototype and uses the same fields of an object. `feobj_init` still copies it to RAM, but does not keep the address, so nothing can call it.

## Four languages in the USA ROM

The USA ROM still holds the French, German, Spanish and Italian text, but not as part of the game. Its text list (resource type 8) has two entries, English and the shared strings; the European one has six. The game's data end at `0xCFCCD8`, in the middle of the list of places for the French text. From there up to `0xFE00D0` the ROM is byte for byte the European one **at the same addresses**, while the resources before it lie `0x3C0` lower than in Europe. So the USA data were written over a European image, and this is what they did not cover.

The first 104 bytes of the French list are overwritten; the text itself is complete in all four languages. `tools/assets.py extract usa` writes them to `previews/`.

They cannot be reached with a save either. Each build signs its saves differently, and a save from the European game is replaced by a new one, volume settings and all. With a USA save changed by hand to French, German, Spanish or Italian, the game breaks up or goes black on the way to the main menu (tested in an emulator): the text list has no entry for them.

## Leftover course data

* The complete course edges, checkpoints and camera paths of *Diddy Kong Pilot*'s boss course are stored again in front of eight boss levels. Nothing points at the copies.
* **Four backgrounds** (`0x93E2C`, `0xB5020`, `0xD0582`, `0xD3604`) with their maps, and **49 palettes** (31 of them in a row from `0x6B918`), have no pointer. The first two backgrounds and part of the palettes are byte for byte in *Diddy Kong Pilot*. `0x93E2C` is only a spare copy: the same tiles are used from `0xDF14C`. Some of the palettes, too, are spare copies of ones in use.

## Small tables

Nothing points at these *(static scan)*:

* Five short **animation sequences** at `0x08718364`, in the format of the menus' animated pieces: frames 6–9, and four times frames 0 to 5 and back.
* **A second Grunty speaker** (USA and Europe): speech boxes know five speakers, and number 3 is set up like Grunty, with the same page, music and movements but another picture (resource `0x6E` instead of `0x6D`). None of the 100 speeches (`gSpeeches`) or the 21 of the shop uses it. The September prototype has only the other four (`speech_update`).
* A list of the eight **cup trophy sprites** (`0x08065A44`), and animation numbers for the chosen class (`0x08065130`).

## Swapped tables on the mode select screen

The menu has two lists of start frames for its icons, one for single player (six modes) and one for link play (four). The code reads them the wrong way round (`0x0803AF06`, `0x0803AFF0`), so in single player the last two modes read their start frame from the next table and get 48. What that does on screen was not checked.

## Link signatures

Linked games check that all players send the same text. The release still uses `RAREDKP1` before a race and `RAREDKP2` after it, the September prototype `RARE_DKP`.

## Only in the September 2004 prototype

* **Debug log** at `0xFD0000`, 49 KB of text between padding, titled `SOUND MONITOR ACTIVE`. It lists memory use, the layers of a front end background and the levels started (`game_init: enter level=7`, then 9, 11, 15, 16, 3 and 1), and dumps ghosts as C source (`const u8 ghost_key_data[]`).
* **Input recorder**: `link_record_keys` and `link_record_skip` store each player's keys in run-length buffers. The release has empty functions in their place.
* **Rivalry table** `gCharBiasTable` (`0x086F066C`), byte for byte that of *Diddy Kong Pilot*, with the functions that fill the characters' bias from it. None of those functions is called; `race_grid_setup`, which sorts the starting grid by bias, is.

## Item odds that do not add up

In the 4-player dogfight table the last place adds up to 95, not 100, in every tile-based build.
