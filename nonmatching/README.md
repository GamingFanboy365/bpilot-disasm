# Complete, but not matching

C for functions that do the same as the ROM but do not compile to the same bytes yet. Nothing here is built into a ROM or counted in the progress tables. When a function matches it moves to `src/`.

| File | Function (USA) | Bytes, C / ROM |
|---|---|---|
| `planePlayer.c` | speed, height and movement of the player's plane, `planePlayer` | 5008 / 5028 |
| `planeControl.c` | steering, stunts, boosts and autopilot, `planeControl` | 8204 / 8372 |
| `act_comp_player.c` | the computer's planes, `act_comp_player` | 8224 / 8260 |
| `camera_chase.c` | the camera behind the plane, `camera_chase` | 672 / 668 |
| `init_start_pos.c` | the planes at the start line, `init_start_pos` | 600 / 588 |
| `racer_pal_pulse_update.c` | a plane's pulsing colours, `racer_pal_pulse_update` | 344 / 344 |
| `speech_update.c` | the speech boxes and Cheato's shop, `speech_update` | 4676 / 4676, with data |
| `act_red_zinger.c` | the Fire Egg, `act_red_zinger`; only registers and a few positions differ | 2276 / 2276 |
| `act_player_boss.c` | the player's plane in the champion fights, `act_player_boss` | 8472 / 8360 |
| `iwram_obj_check_hits.c` | collisions between objects, `obj_check_hits` | 4164 / 4152 |
| `iwram_obj_draw_all.c` | draws the sprites of all objects and the particles, `obj_draw_all` | 7148 / 7124 |

`test/` runs a draft and the function of the ROM on the same random states in the Unicorn emulator (`pip install unicorn`) and compares the calls they make and all of the memory afterwards. It needs the USA ROM and the compiler of `tools/setup_compiler.sh`:

```
python3 nonmatching/test/equiv.py nonmatching/planePlayer.c planePlayer 300
python3 nonmatching/test/equiv.py nonmatching/planeControl.c planeControl 300
python3 nonmatching/test/comp_player.py nonmatching/act_comp_player.c 300 0
python3 nonmatching/test/track_edges.py src/plane_player_track_edges.c 300
python3 nonmatching/test/player_boss.py nonmatching/act_player_boss.c 300 0
python3 nonmatching/test/race_small.py camera_chase nonmatching/camera_chase.c 300 0        # also init_start_pos, racer_pal_pulse_update
python3 nonmatching/test/red_zinger.py nonmatching/act_red_zinger.c 300 0
python3 nonmatching/test/speech.py nonmatching/speech_update.c 300 0
python3 nonmatching/test/objects.py draw nonmatching/iwram_obj_draw_all.c 300 0
python3 nonmatching/test/objects.py hits nonmatching/iwram_obj_check_hits.c 300 0
```

No difference was found in 700 to 5000 states each of the drafts in the table above. (`player_track_edges` matches by now and is in `src/`.) Two limits: functions of the game that these call are replaced by stand-ins, and not every branch is known to be reached. Only the USA release was tested.

## In the running game

`python3 tools/nonmatching_rom.py [-v usa|eur|proto]` builds a ROM for testing that runs the Thumb drafts in place of the originals. The originals are overwritten, so nothing can use them unnoticed. (The two ARM drafts run from IWRAM, where they do not fit. Named on the command line, `nonmatching_rom.py obj_draw_all obj_check_hits`, they are put in the ROM, too slow to play but good for the comparison of single calls below.) It runs 17 functions in each build. In the prototype `charsel_update` takes the place of `intro_scroll_update`, which matches there.

**Same buttons in both ROMs**, comparing pictures and the data of the racers and the race setup:

| | Courses (about 35 s each) | Result |
|---|---|---|
| USA | all 44 (of the battle maps only the start) | same, except the pitch of one engine sound for a moment, and some specks of sand on one course |
| Europe | 13 | the same as USA |
| USA and prototype | the 4 battle maps, two planes | the same |
| Prototype | all 44 | 26 are the same, with all 8 champion fights (and the start of the 4 battle maps); the other 18 races drift apart at some point |

In the prototype the speeches, the shop and character select were also played: no difference. In USA also the intro, menus, 18 runs of speech pages and 18 visits to Cheato's shop, some with purchases: no difference.

**Battles** are only for linked players, and over as soon as one plane is left. Started with one player, as the runs of all 44 courses did, a battle map shows its start and goes to the results: those runs say nothing about battles. The separate row is from runs in which `gRacePlayerCount` was set to 2 before the planes were made (`race` in `test/ingame.py` does that), so there is a real battle, though nobody steers the second plane.

**Timing.** The drafts take a few cycles more or less, and the game depends on that. The original does exactly what the draft does when its own function is delayed a little: seen for the sand (USA) and for `camera_chase` in the prototype. That is shown for these two cases, not for every race. So for races that drift apart:

**Real calls, without timing.** `test/ingame.py` races in the emulator, saves all of the memory at calls of a function, and runs the original and the draft on that:

```
python3 nonmatching/test/ingame.py proto act_comp_player build/bpilot_proto-nonmatching.gba 8 60 17
```

| Function | Calls, USA | Calls, prototype |
|---|---|---|
| `act_comp_player` | 120 | 360 |
| `planeControl` | 168 | 398 |
| `planePlayer` | 108 | 278 |
| `act_player_boss` | 60 | 160 |
| `camera_chase` | 99 | 89 |
| `racer_pal_pulse_update` | | 18 |
| `obj_check_hits` | 143 | 93 |
| `obj_draw_all` | 168 | 108 |

`objtile_compact` was never called in what was played: it only runs when the menus are out of sprite memory. It was called by hand on the memory of 37 moments in the menus (19 USA, 18 prototype) instead, and it moved tiles in all of them.

None of them differs. These tests, and random states on the prototype, found mistakes that the tests of the USA drafts could not show, all fixed:

* `planePlayer` halved the angle of a tumbling plane before cutting it to 16 bits, not after, so the height was off by 1. `equiv.py` now tries such angles.
* `act_player_boss` and `planeControl` did not know what the prototype lacks: the fall of a beaten plane, and steering that fades at a wall.
* `planeControl` read two angles of a plane that has been hit at fixed places, which are 4 bytes off in the prototype.
* `init_player_boss` had a wrong sprite number for the prototype.
* `objtile_compact` did not have a mistake that the prototype makes (see `docs/c_rewrite.md`).

`VERSION=proto` in front of `test/small.py` or `test/speech.py` tests against the prototype: 0 of 1000 random states differ for `objtile_compact`, `scroll_update`, `pal_rotate`, `text_icon_place`, `counter_count`, `player_boss_advance` and `init_player_boss`, and 0 of 6000 for `speech_update`.

Not reached in the game: `objtile_compact`, about 45% of `speech_update` in USA, and character select with link cable in the prototype.

## Small functions (USA)

Complete. Each behaved like the ROM in 3000 to 10,000 random states with `python3 nonmatching/test/small.py <function> <draft.c> 3000`; in `scroll_update` and `objtile_compact` a few blocks were never reached, and they look dead.

| File | What differs | Bytes, C / ROM |
|---|---|---|
| `small/player_boss_advance.c` | registers | 96 / 96 |
| `small/pal_rotate.c` | registers | 138 / 138 |
| `small/text_icon_place.c` | one register copy too many | 116 / 112 |
| `small/counter_count.c` | three registers; the file also holds matched neighbours | 116 / 116 |
| `small/intro_scroll_update.c` | order of the operands of two additions | 352 / 352 |
| `small/objtile_compact.c` | order of the blocks in its second loop; also holds matched neighbours | – / 448 |
| `small/init_player_boss.c` | registers and stack slots; also holds matched neighbours | 856 / 856 |
| `small/scroll_update.c` | registers | 1340 / 1336 |

## Voxel prototype

Complete. Each behaved like the ROM in 3000 random states with `python3 nonmatching/test/voxel.py <function> <draft.c> 3000`, which needs the voxel ROM. Every block of the five ROM functions was reached, and every branch went both ways. Functions that they call are replaced by stand-ins. The first line of each file says what differs.

| File | Function | Bytes, C / ROM |
|---|---|---|
| `voxel/text_create.c` | a sprite with a whole text; one register pair differs | 318 / 320 |
| `voxel/text_create_per_char.c` | a text sprite with tiles of its own for each letter; two registers are swapped | 490 / 492 |
| `voxel/glyph_blit.c` | draws a letter into the tiles of a sprite | 342 / 344 |
| `voxel/sprite_create_no_tiles_p.c` | makes a sprite without tiles; registers | 220 / 224 |
| `voxel/players_create.c` | creates the planes at the start and sets the camera | 336 / 344 |
