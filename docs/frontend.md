# Front end, save data and framework (USA)

Marks: [emu] seen in the emulator, [code] read in the disassembly, [static] result of a scan of the whole
ROM (a computed value could be missed), [?] unverified.

## Boot and main loop
- AgbMain -> main_init 0x08020D38 -> game_main_loop 0x0802FA6C [code].
- The loop waits for [0x0203C774] (next mode), frees everything not locked, resets the globals, then runs:
  0 intro_main 0x080413B4, 1 fe_main 0x08031328, 2 the race 0x080040F0, 3 legal_main 0x0803EEDC [code].
- First power-on: save_load_or_init runs once, before the first mode [code].
- A+B+SELECT+START resets, except while [0x02018490] is set [code].

## Pages (backgrounds)
gFePages is at 0x0871719C (not 0x087171A0), 31 records of 0x5C bytes. The word before it, 0x1F, is the first
page id of a course: ids 0x1F and up are courses, taken from the course list by fe_page_get [code].

| Offset | Content |
|---|---|
| +0 | u16 page id |
| +4 | name pointer (debug name, no code reads it [static]) |
| +8 | u16 palette resource |
| +0xA | u8 memory layout 0-2 (how the 4 layers share VRAM) |
| +0xB | u8 kept at +0x14 of the BG system |
| +0xC | 4 layer records of 0x14: s16 tiles resource (-1 = none), u16, u16, u16 flags, u8, u16 scroll rate, u32, u32 |

Layer flags: bit 9 = layer unused, bit 8 = layer without tiles of its own [code]. The rest is [?].
fe_open_page(id) does nothing if the page is open already; otherwise it frees the old layers, loads the new
ones, sets the brightness and resets the scroll. The open id is in 0x0203B7BE [emu].

Pages are only backgrounds. What a screen does is decided by the state table.

## States (screens)
gFeStates 0x0806478C: 73 entries {handler, state for B}. Current state [0x0203CA80] [emu: written for 0-72, all screens match].
fe_update calls the handler every frame. The handler uses a step number:

| Offset in [0x0203CB74] | Content |
|---|---|
| +4 | brightness |
| +0xD8 | next state |
| +0xE0 | phase: 0 enter, 1 run, 4 leave |
| +0xE4 | step inside the handler (jump table per handler, 0 = build the screen, 5 = wait for input, 0xB = leave) |
| +0xF0, +0xF4, +0xF8 | slide timer, dx, dy |
| +0x114 | action per player: 1 up, 2 down, 3 left, 4 right, 5 A, 6 START, 7 B, 8 SELECT |
| +0x128 | scroll of the 4 layers |
| +0x15C-+0x164 | background crossfade |
| +0x16C | sound cue, table 0x08066050 |
| +0x354 | title bar |

fe_goto_state(n) stores the next state. Phase and step rows: [code].

| State | Screen | State | Screen |
|---|---|---|---|
| 0 | title menu | 1 | SELECT AN OPTION |
| 2 | RETURN? | 3-8 | quick race: character, class, cup, track, race, results |
| 9-15 | GP: character, class, intro speech, cup, cup speech, race, results | 16-19 | GP: result speech, boss race, boss result speech, RETRY |
| 20-22 | GP: win sequence, win picture, rosette/trophy | 23 | credits flight (course page 0x4B) |
| 24, 25 | SAVE DATA FOUND, RESTART GP | 26-30 | Jinjo GP: speech, set-up, race, results, speech |
| 31-35 | Endurance: the same five | 36 | multiplayer FINAL STANDINGS |
| 37-45 | Jiggy Challenge: character, class, speech, cup, track, race, speech, picture, rosette | 46-58 | Time Trial: character, class, speech, rare speech, cup, track, race, record check, name, time sheet, speech, picture, rosette |
| 59 | multiplayer race winner (page 11) | 60 | Cheato |
| 61 | trophy page | 62, 63 | link set-up, link error |
| 64-67 | options, erase question, erase, default name | 68-71 | dogfight: character, map, race, results |
| 72 | picture gallery "n/11" | | |

Most handlers are thin wrappers of shared screens: charsel_update 0x0803B7B8, classsel_update 0x0803DD7C,
cupsel_update 0x0803D2F0, tracksel_update 0x0803CC90, confirm_update 0x0803C264, speech_update 0x08037E8C,
results_update 0x080331D0, race_start 0x0803E508, win_page_update 0x0803A738, rosette_page_update 0x08039D30,
name_entry_update 0x08036D4C [code].

## Text
- Resource type 8, one block per language ([0x0203B7AA]); a second table index holds ids 10000 and up [code].
- text_get(id) looks in 4 loaded blocks at 0x020184CC. sprintf is a small own version (%d, %s): no newlib
  formatting code was found in this range [code].
- Text becomes sprites: text_sprite_create(id, flags), ..._line (one line of a text), ..._str, ..._char.
- Speeches: gSpeeches 0x08065460, 100 x {speaker, text id}. Speakers by page: 0 Bottles, 1 Cheato, 2 Grunty, 4 Jinjo.
  The speech id is also the unlock flag "already heard" [code].

## Save data
468 bytes (0x1D4, constant 0x08066BB8), one copy at the start of the EEPROM. The size of the ghost save
(0x08066BBC) is 0 and its functions have no caller: ghosts are not saved [code].
Default image from the emulator: checksum 0xEBE0 = recomputed value [emu].

| Offset | Content |
|---|---|
| 0x00 | "GP04", 0 (Europe "GP03", September prototype "GP10", voxel prototype "GP11"). With any other signature the game writes a new save |
| 0x06 | u16 checksum: sum of the u16 values from 0x08 to 0x1D3 |
| 0x08 | 22 bytes unlock flags (id = bit number) |
| 0x1E | default name, 3 letter numbers (1, 0, 13 = BAN) |
| 0x21 | "something new" bits per menu |
| 0x22, 0x24 | u16 sound volume (0xC0), music volume (0x80) |
| 0x26 | language |
| 0x28 | 10 trophies: 0x13 platinum (first in every race), 0x14 gold, 0x15 silver, 0x16 bronze, which is also the value of a new save: a flag decides whether the trophy is shown. September prototype: 0x14-0x17 [emu] |
| 0x32 | 10 bytes, two nibbles: shuffled places of trophies and rosettes on the trophy page |
| 0x3C | 16 bytes, two nibbles: jiggies per course, Bottles / Grunty (6 = all) |
| 0x4C | u16 Cheato pages |
| 0x4E | 16 x {u16, u16} best race times in frames, Bottles / Grunty |
| 0x8E | 16 x 6 bytes names of those |
| 0xEE | 16 x {u16, u16} best lap times |
| 0x12E | 16 x 6 bytes names |
| 0x18E-0x193 | Grand Prix in progress / set-up bytes [?] |
| 0x194 | 8 x 4 bytes, racers of the saved Grand Prix [?] |
| 0x1B4 | 16 bytes course order (Jinjo GP) |
| 0x1C4 | 8 bytes [?] |

Loading: status bits 0x5A (values 1, 3, 4, 6) -> save_defaults and a new save [code]. Default flags set: 0x64-0x67,
0x6D, 0x71, 0x75 [emu].

## Unlock flags
| Id | Meaning |
|---|---|
| 0x00-0x63 | speech with that id already heard |
| 0x64-0x6C | characters: 0x64-0x67 the four from the start (table order of 0x08065D80), 0x68 Humba, 0x69 Grunty, 0x6A Klungo, 0x6B Jolly Roger, 0x6C Bottles |
| 0x6D-0x70 | GP classes Bottles, Grunty, Endurance, Jinjo |
| 0x71-0x78 | cups: 0x71 + class*4 + cup |
| 0x79, 0x7A | Time Trial finished: normal, against the Rare times |
| 0x85-0x8E | trophies shown on the trophy page (0-3, 4-7, Jinjo, Endurance) |
| 0x8F-0x97 | rosettes: Bottles, Grunty, Endurance, Jinjo, Jiggy, Grunty Jiggy, Time Trial, Grunty Time Trial, Rare |
| 0x98 | book on the trophy page = gallery |
| 0x99, 0x9A | Grunty's Time Trial, Grunty's Jiggy Challenge |
| 0x9B-0xA0 | green / purple Glowbo in GP, Time Trial, Jiggy Challenge |
| 0xA1 | Rare Time Trial records |
| 0xA2, 0xA3 | set when all Bottles and Grunty cups are at least gold / all platinum. With 0xA3 the introduction shows the Rare logo with palette 0x6B, platinum instead of gold [emu]; the September prototype does not have this [code] |
| 0x7B, 0x7C | the picture of the gallery that belongs to the Jinjo GP, Endurance GP |
| 0xA4 | Stop N Swap text |
| 0xA5-0xA8 | battle maps |
| 0xA9 | set with every new GP class |
| 0xAA | set when all four race records of a cup are beaten (0x08034B18) |
| 0xAB | the matching Jiggy Challenge flag [?] |

### Speech boxes, `speech_update` [code, USA]

Read from `speech_update` in `src/fe_big_title.c`, which matches in all three builds.

- The speaker decides the music, sprite, position and page. Grunty has two sprites; the Jinjo page has a scrolling background.
- The first showing sets the "already heard" flag. If the text unlocks something in the shop, a notice slides in.
- The text appears letter by letter, in pages. Until a page is complete a voice sample plays at random intervals and pitches; for speakers 0 to 3 the same sample never plays twice in a row.
- START ends the whole speech, including pages not shown yet. In a link game only player 0's keys count.
- Some speeches are followed by another in the same box: the hint for a cup's champion after enough points for the platinum cup, the hint to visit Cheato after an Endurance trophy, the opening of Grunty's class after the Feather Cup's champion, and one more after a jiggy race that completes all 16 courses of its class.
- Cheato's shop list appears once his box is gone. Too few pages gives a refusal, an item already bought is explained again, and buying asks YES / NO first. He has two goodbyes, depending on whether the number of pages changed.
- Speeches about results, and the goodbye after buying, lead to the autosave screen. Most others go straight to the closing wipe.

### Cheato's shop, 0x08064B44 [code; list and first prices in the emulator]
| Item | Pages | Needs |
|---|---|---|
| Green / purple Glowbo GP | 250 / 150 | Cheato met (0x5B) |
| Green / purple Glowbo TT | 250 / 150 | 0xAA |
| Green / purple Glowbo JC | 250 / 150 | 0xAB |
| Humba Wumba | 100 | 0x73, third Bottles cup |
| Jolly Roger | 100 | 0x76, second Grunty cup |
| Klungo | 150 | 0x78, fourth Grunty cup |
| Grunty | 150 | 0x90, Grunty GP rosette |
| Bottles | 500 | 0x93, Jiggy Challenge rosette |
| Grunty Time Trial | 250 | 0x6F, Endurance GP open |
| Grunty Jiggy Challenge | 550 | 0xA9 |
| Rare Time Trial | 800 | 0x79 |
| Jinjo GP | 500 | 0xA2 |
| Stop N Swap | 999 | 0x97, Rare rosette |
| Battle maps 1, 2, 3, 4 | 100 each | 0x5B, 0x5B, 0x8F, 0x90 |
| Gallery | 999 | 0xA3 |

After a race `pages_award` (`0x08033124`) adds `pages for the place × gNotesMultiplier[notes]`, at most 9999 in total [code]:

- `gNotesMultiplier` `0x08064FD4`: 1, 2, 3, 4, 5 for 0-4 notes
- `gGpPages` `0x08065008`: 8 places × 4 GP classes. Bottles 10, 9, 6, 5, 4, 3, 2, 1; Grunty 15, 12, 10, 9, 8, 7, 6, 5; Endurance 20, 16, 14, 13, 12, 11, 10, 9; Jinjo 25, 20, 18, 17, 16, 15, 14, 13
- `gRacePages` `0x08064FE8`: 10, 9, 6, 5, 4, 3, 2, 1 outside the Grand Prix
- `gBossWinPages` `0x08064E98`: 100, 150, 200, 200 by GP class for beating a champion, with the notes set to 0 first; the code is missing in the prototype
- `gJiggyPagesTotal` `0x08064E20`: 0, 5, 10, 15, 20, 25, 35 for 0-6 Jiggies, less what the old result was worth
- a preset Time Trial race or lap time beaten: 10 each, 15 with flag 0x58 (the second set of times)

Points for a race: `gPointsForPlace` `0x08065098`: 10, 8, 6, 4, 3, 2, 1, 0.
Buying the Rare records replaces every slower record by the Rare time and name (0x08717FB0/0x08717EB0) [code].
In link mode is_unlocked uses the flags of all players together (what one has, all have): 66 ids of 0x0805A5D4, one bit each [code]. Each console keeps them apart from its own save. Checked for the Glowbos with linked consoles, `nonmatching/test/linked.py`.

**Bug: courses that are open without being reached.** Linked consoles take the highest course that any player has reached (`state_62_link_setup`), but look at all four places of `gSave.linkHighestCourse`. `link_exchange_word` never sets `gotWords` for players who are not there, so what was on the stack ends up in those places. With two linked consoles and new saves it was the address `0x02019024`, so every course counts as open (`course_is_open`); with three it was 2, so the first three; with four there is no empty place and only the first is open. Seen in the emulator with `linked.py`; the values depend on the stack, so other builds may differ. The unlock flags are not affected: there the loop stops at the number of players.

## Heap and framework
- Heap header, 8 bytes before the data: u16 previous size/4, u16 size/4, u16 flags (1 used, 2 locked), u16 checksum
  (sum + 0xABAB). mem_alloc flags: 4 IWRAM / from the end, 8 zero fill. Mode changes free every unlocked block [code].
- Sprites: 0x34-byte instances, 40 resource slots, OBJ tiles in a 1024-bit map, draw list sorted by layer [code].
- Three DMA slots at 0x0203B7C4 (DMA0, DMA2, DMA3) for per-line effects [code].
- Front-end objects: list 0x0203B574, 4 types at 0x08717134 (null, two counters, shop notice) [code].

## Never reached
### Pages [static]
fe_open_page / fe_page_load never get 0 SPRITE GRID, 1 TITLE PAGE, 2 MAIN GAME TYPE, 4 Intro or 28 GP Win Endurnace.
All 31 load without a crash when the options screen is patched to open them [emu]:
- 0 is a white grid on black (a sprite test screen), 1 is black, 4 one grey-blue colour, 2 the same pink jigsaw as page 3.
- 28 has no layers; the Endurance picture is drawn as a bitmap instead (win_page_update, gallery).
All 73 states can be entered by writing the state number [emu]. The full graph of who enters each state was not traced [?].

### Texts [static]
No table entry and no text call uses: 87 REVERSE, 195 BROOMSTICK CUP UNLOCKED!, 199 RECEIVED GRUNTY GP ROSETTE!,
209 RECEIVED ENDURANCE GP ROSETTE!, 277 YOU CAN NOW RACE AS A FLYING SAUCER!, 306-309 NOT USED 1-4, 310 CREDITS.
30 MULTIPLAYER WEAPONS and 33 REVERSE CONTROLS: the options table 0x08065160 is 28, 31, 32, 38, 34 and skips both; no
text call uses 30 or 33 directly either. Their numbers do occur as other constants.
313-315 (WANT TO RESTART?, YES, NO), 290, 294, 295, 297, 299: no user found, but computed ids are possible [?].
Used by the race code: 316-318, 323-327.

### Code
148 of the 781 functions in this range (`0x08020C00`–`0x08042458`) are reached by no call, pool pointer or table [static]. Main groups:
- scene_main_old 0x0803F974 with its own pause menu 0x0803FDFC-0x080402C0 and the signature "RSSBP00";
  the real race uses 0x080040F0.
- a scripted credits/attract player 0x080403D4-0x0804043C (script 0x087183C0).
- ghost saving (0x080240CC, 0x080241F4), save_erase, an RLE16 stream, adaptive Huffman, vector maths,
  palette fades, screen-layout loader (resource type 6), front-end object animation wrappers.
