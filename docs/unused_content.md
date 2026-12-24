# Unused content

Addresses are for the USA release. *Static scan* means that nothing in the ROM refers to the item; a number computed at run time could be missed.

## Level

**Slot 17** is a champion stage that no course record uses (all 45 records of `gCourses` were checked). It has the layout pieces of the *Diddy Kong Pilot* (2003) boss levels, and 17 of its 26 objects are where that game's level 17 has them. It is in the USA, European and September 2004 builds.

**Course data in the champion stages.** Slots 17 to 25 also carry the data of a race course, which the fights do not use. The 16 lap gates in both directions (`0x6EDDD4`, `0x6EDED8`), the camera points (`0x6EF7B4`, `0x6EF83C`) and the intro flight of the reversed course (`0x6EF714`) are byte for byte those of Freezing Furnace, slot 9. The walls for the reversed course (`0x6EF12C`, `0x6EEC48`) are not: they make the same ring around the same gates, but with a wider track, on average 388 units on the two long sides against 222 in Freezing Furnace and 294 in the same course of *Diddy Kong Pilot* (2003), Frosty Feud. No race uses these walls; they look like an older or rougher version of that course's *(inferred)*.

The addresses are those of the USA build. The same bytes are in the European and September 2004 builds, and in the boss levels of *Diddy Kong Pilot* (2003), so all of it was carried over from there. The two wall lists for the normal direction (`0x6EDFDC`, `0x6EE4F4`) match no course and are not identified: laid over the ground maps of the sixteen courses, the inner one follows no painted track.

The route of a fight crosses the ring, but nothing happens there: in a champion fight that flew through it, `player_track_edges` never ran, and the memory was the same at all 22 checks as in copies of the ROM without the walls, the gates, the camera points or the intro flight. In a race, the same log shows the function running *(tested in the emulator, USA, course 32)*.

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

No table and no text call uses these *(code; every caller of the text functions was followed)*. The numbers are the same in the USA, European and September 2004 builds, and so is the list, apart from the last two rows.

| Entry | Text |
|--:|---|
| 0 | SELECT A SLOT (named only for a case that cannot occur) |
| 10 | SELECT A PLANE |
| 30 | MULTIPLAYER WEAPONS |
| 33 | REVERSE CONTROLS |
| 36 | OFF / ON |
| 59, 60 | BOTTLES, GRUNTY (the character names in use are 85 and 86) |
| 87 | REVERSE |
| 143 | OF 4 |
| 172, 199, 209, 216 | RECEIVED BOTTLES / GRUNTY / ENDURANCE / JINJO GP ROSETTE! |
| 220, 223, 226, 228 | RECEIVED TIME TRIAL / REVERSE TIME TRIAL / RARE TIME TRIAL ROSETTE! (the last one twice) |
| 242, 255 | RECEIVED JIGGY CHALLENGE / REVERSE JIGGY CHALLENGE ROSETTE! |
| 276 | a single space |
| 277 | YOU CAN NOW RACE AS A FLYING SAUCER! |
| 290 | PLEASE WAIT |
| 295–298 | WINNER!, SECOND!, THIRD!, FOURTH! |
| 306–309 | NOT USED 1 to NOT USED 4 |
| 312–315 | ARE YOU SURE YOU WANT TO QUIT?, … RESTART?, YES, NO |
| 29 | the five language names: unused in the USA build only, which has no language option |
| 328, 329 | link cable messages: used in Europe only, which has no use for 291 and 292 instead |

Seven speeches are never requested: 215 (YOU HAVE COMPLETED THE JINJO GRAND PRIX), 230 to 232 and 244, 245 (greetings of Bottles and Gruntilda for the Jiggy Challenge, unused in the voxel prototype too) and 263 (TRADE PAGES? YES / NO).

Two more groups are named, but never shown: 310 CREDITS is the name in the course record of the credits, which has no name display, and 13 to 15 (CONTINUE, RETRY, QUIT) belong to a pause menu that only the old race loop reaches.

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

## Palettes of the front end

Resource bank 0 has 166 palettes in the USA build and 163 in the September 2004 prototype. Page records, sprite headers, font records, tables and calls name all but these *(code)*:

* USA: 0, 3, 8, 9, 11, 12, 15, 19, 31, 90, 101, 102, 123, 124, 126, 129, 141, 142. Three of them have the same colours as one in use: 11 (as 10), 124 (as 39) and 142 (as 145).
* Prototype: 0, 3, 8, 9, 11, 12, 15, 23, 89, 100, 101, 120, 121, 123, 126, 138, 139, 146.

All the 16-colour ones are in the voxel prototype too. They are general-purpose colours; none of them belongs to a picture that is otherwise missing. The Jinjo colours that the voxel prototype leaves unused are used here, for the icons in the results of the Jinjo GP.

## Fonts and tile sets

Resource bank 4 has the letters of the fonts and the tiles of the backgrounds. No font record, page or call uses these three; their numbers are the same in the USA and September 2004 builds, and the European build has the same data *(code)*:

* **1**: a narrow font, 8 pixels wide, grey with a dark edge, 129 characters with accents.
* **2**: a blackletter font, 16 pixels wide, 69 characters (A–Z, a–z, 0–9 and `! ? . , : ' %`).
* **34**, with block sets 25 and 26 and maps 24 and 25: put together, a second copy of the Bottles picture of the pages `JC Win Bottles` and `TT Win Bottles`, equal in every pixel.

Both fonts are in the voxel prototype too, unused as well. *Diddy Kong Pilot* (2003) does not have them in this form.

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
* **An early backdrop of Grunty Industries**: tiles `0xD0582` (388, 16 colours, horizon layers) and `0xD3604` (176, 256 colours, sky layer), with the maps `0x1AA5BC` (mountain), `0x1AA620` (factories) and `0x1AA6E4` (distant skyline). Drawn with the course code's own layout of 100 reserved tiles before the horizon tiles, they give the picture of level 13 in rougher shades. The mountain is equal pixel for pixel, the skyline has the same outline, and the factories line up at the same place. The two layers are swapped, though: here the factories are the near 16-colour layer and the skyline the 256-colour one, the farthest (`bg2Layer` 2); the finished course has the factories in the 256-colour layer, which is the nearest there (`bg2Layer` 0), and the skyline in 16 colours. The early skyline is opaque: colour 240 fills the sky and hides the gradient. *(computed, and seen in a race with the header of level 13 changed to these tiles and maps)* The unused palette `0x6CF18` belongs to the skyline: with it every pixel has the same colour as in the finished course. It is the finished palette with rows 1 and 15 swapped, so the skyline had row 15 and the moving lava colours row 1; with the finished palette `act_tideanim` animates 248–255 and disturbs the picture. The factories use rows 13 and 15 and no palette in the ROM fits them, so their original colours are unknown. The prototype has the same leftover tiles and already uses the finished backdrop; DKP 2003 has neither.
* **Two spare backgrounds from *Diddy Kong Pilot***, byte for byte: `0xB5020` with map `0x1AA0EC` is an earlier drawing of the sunset sky of Gobi's Valley and Jinxy's Dunes (93% of the pixels are equal), and `0x93E2C` is only a second copy of the tiles used from `0xDF14C`, with the maps `0x1A993C` and `0x1A99A0`, copies of `0x27DAD8` and `0x27DB3C`.
* **49 course palettes** (31 of them in a row from `0x6B918`) have no pointer. They are 21 different ones; the prototype has the same 21. Twelve are spare copies of palettes that the release uses. The other nine *(computed)*:

| Address | Colours of | What differs |
|---|---|---|
| `0x6CF18` (4 copies) | Grunty Industries, earlier | rows 1 and 15 swapped, and colour 240 is magenta: the palette of the early skyline above |
| `0x6C718` | Cauldron Keep, as in the September 2004 prototype | 223 colours, the paler snow |
| `0x6C518` (2) | Freezing Furnace, as in the prototype and DKP 2003 | 15 colours, 161–175 |
| `0x6C318` (4) | level 28, as in the prototype; DKP 2003 has it on level 23 | colour 0 |
| `0x73318` | level 7 of DKP 2003, now Freezeezy Peak | |
| `0x73B18` | near level 12 of DKP 2003, now Hailfire Peaks, and also in that ROM | colours 58–63 are plain green |
| `0x6CB18` (2), `0x73518` (2) | Spiral Mountain | colour 0; the second also 224 |
| `0x74518` (2) | Witchyworld | colour 0 |

**No course map is missing.** Every map is made of blocks from two shared tables, so a removed map would leave blocks that nothing uses. All 39,352 ground blocks and 913 horizon blocks of the USA build are used by the maps of the levels, except 59 and 99, and exactly those belong to the spare backdrops above. The same holds for the European version (39,352 and 913) and the September 2004 prototype (39,676 and 913). Every tile that the USA courses load is on their maps too, except the last two (256 and 257) of the ground of the ice courses at `0xDB0CA` *(computed)*. A course that was taken out before the tables were built would leave no trace, so this only covers what was in the data at that time.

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
* **Placeholder legal text**, entry 10060: "This game blah blah blah / Copyright blah blah Rare, / THQ blah blah etc". Nothing uses it.
* **28 credits of THQ**, entries 10029 to 10056, from product development and marketing to quality assurance. The credits that play (`gHudCreditsScript`) show the heading THQ STAFF and go straight on to THANK YOU FOR PLAYING; only the older script `gCreditsScript`, which unreachable code reads, has the names.

## Item odds that do not add up

In the 4-player dogfight table the last place adds up to 95, not 100, in every tile-based build.
