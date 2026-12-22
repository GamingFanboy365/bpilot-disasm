# Complete, but not matching

C for functions that do the same as the ROM but do not compile to the same bytes yet. Nothing here is built into a ROM or counted in the progress tables. When a function matches it moves to `src/`.

| File | Function (USA) | Bytes, C / ROM |
|---|---|---|
| `planePlayer.c` | speed, height and movement of the player's plane, `planePlayer` | 5020 / 5028 |
| `planeControl.c` | steering, stunts, boosts and autopilot, `planeControl` | 8236 / 8372 |
| `act_comp_player.c` | the computer's planes, `act_comp_player`; which values stay in registers, and the order of some blocks | 8216 / 8260 |
| `camera_chase.c` | the camera behind the plane, `camera_chase` | 672 / 668 |
| `init_start_pos.c` | the planes at the start line, `init_start_pos` | 600 / 588 |
| `racer_pal_pulse_update.c` | a plane's pulsing colours, `racer_pal_pulse_update` | 344 / 344 |
| `speech_update.c` | the speech boxes and Cheato's shop, `speech_update`; in USA and Europe one pointer is kept in another register | 4656 / 4656 |
| `act_red_zinger.c` | the Fire Egg, `act_red_zinger`; only registers and a few positions differ | 2276 / 2276 |
| `act_player_boss.c` | the player's plane in the champion fights, `act_player_boss`; mostly registers and stack slots | 8376 / 8392 |
| `iwram_obj_check_hits.c` | collisions between objects, `obj_check_hits`; 11 instructions differ: one load stands first instead of last, two registers are swapped | 4152 / 4152 |
| `iwram_obj_draw_all.c` | draws the sprites of all objects and the particles, `obj_draw_all`; mostly the order of the matrix products | 7116 / 7124 |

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

No difference was found in 700 to 5000 states each of the drafts in the table above. (`player_track_edges` matches by now and is in `src/`.) Two limits: functions of the game that these call are replaced by stand-ins, and not every branch is known to be reached. The prototype was tested on fewer states, and not for every draft: `VERSION=proto` in front of the command.

## In the running game

`python3 tools/nonmatching_rom.py [-v usa|eur|proto]` builds a ROM for testing that runs the Thumb drafts in place of the originals. The originals are overwritten, so nothing can use them unnoticed. (The two ARM drafts run from IWRAM, where they do not fit. Named on the command line, `nonmatching_rom.py obj_draw_all obj_check_hits`, they are put in the ROM, too slow to play but good for the comparison of single calls below.) It runs 13 functions in USA and Europe and 14 in the prototype, where `charsel_update` is a draft too.

**The same race step by step.** `test/lockstep.py` runs a race in both ROMs and changes the buttons at the same step of the game, not at the same frame of the screen. A draft that only takes more or fewer cycles can then change nothing but what depends on the time. After every 20 steps it compares the main RAM and most of the fast RAM, in blocks of 1 KB.

```
python3 nonmatching/test/lockstep.py proto build/bpilot_proto-nonmatching.gba 0 1 2
python3 nonmatching/test/lockstep.py proto slow 7                    # the original against itself, slowed down
```

All 44 courses, 1300 steps each (a champion fight can end sooner), battles with two planes that nobody steers:

| | Same but for how far a sound has played | Others |
|---|---|---|
| USA | 39 | 11, 12, 18, 19, 21 |
| Prototype | 37 | 5, 7, 10, 21, 22, 30, 37 |

**What the others are:** the time, not the C. All of them begin with a sound slot or with one refresh of the screen more or less.
* The pitch of the engine is updated by the refresh of the screen. It uses the same random numbers as the sand and spray behind the planes, so those change with it.
* The control is Rare's own ROM against itself with slower access to the cartridge, so only the cycles change. It drifts at the same place on courses 5, 7, 22 and 30 of the prototype and 11 of USA. With a smaller delay (`slow=0x4310`) it drifts on 21 (prototype) and 19 (USA) with the same values as with the drafts.
* On 10 (prototype), 12, 18 and 21 (USA) only sound slots and refresh counts were seen to differ first.
* On 37 the fight is over in both at the same tick; after that there are no steps to line up.

Earlier runs lined the buttons up by frames of the screen, and 18 races of the prototype drifted apart. That was put down to the time, which was wrong for some: the step by step runs found two mistakes in the drafts, both fixed and both only in the prototype.
* `act_comp_player` looked up who is at which place `0x64` bytes too early, so a computer plane did not notice a racer close behind and kept its Ice Egg.
* `act_red_zinger` cleared the mark of a caught plane that is invincible. The prototype does not (see `docs/builds.md`).

**Menus and speech.** The same buttons in both ROMs, comparing pictures, the save data and the state of the menus (USA; the prototype's speeches, shop and character select were also played, on fewer runs):
* each of the 100 speeches, in 4 states of the save
* Cheato's shop: each of the 21 items bought, and random moves through long and short lists with too few or enough pages
* the intro and the menus

The data never differs. Some pictures do: the animation of the speaker, or the race after the speech, is a frame off. The slowed original shows the same.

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

`objtile_compact` (it matches now, see `src/objtile.c`) was never called in what was played: it only runs when the menus are out of sprite memory. It was called by hand on the memory of 37 moments in the menus (19 USA, 18 prototype) instead, and it moved tiles in all of them.

None of them differs. These tests, and random states on the prototype, found mistakes that the tests of the USA drafts could not show, all fixed:

* `planePlayer` halved the angle of a tumbling plane before cutting it to 16 bits, not after, so the height was off by 1. `equiv.py` now tries such angles.
* `act_player_boss` and `planeControl` did not know what the prototype lacks: the fall of a beaten plane, and steering that fades at a wall.
* `planeControl` read two angles of a plane that has been hit at fixed places, which are 4 bytes off in the prototype.
* `obj_check_hits` used the rules of the release for ghosts and the two boosters `0x2D` and `0x2E`. `objects.py` ran only on USA; with `VERSION=proto` it finds the old mistake in 5 of 400 states and none in 1500 now.
* `obj_draw_all` stopped before a sprite whose parts no longer fit into the 128 places. The prototype has no such check. In 45 of 400 random states, with more sprites than places, its function runs over the end of the list and into invalid memory; the draft now does the same, at the same address.
* `init_start_pos` had no version for the prototype, which has a table of racers by place where the release searches.
* `init_player_boss` had a wrong sprite number for the prototype.
* `objtile_compact` did not have a mistake that the prototype makes (see `docs/c_rewrite.md`).

`VERSION=proto` in front of `test/small.py` or `test/speech.py` tests against the prototype: 0 of 1000 random states differ for `scroll_update`, `pal_rotate`, `counter_count` and `player_boss_advance`, and 0 of 6000 for `speech_update`.

Not reached in the game: 4% of `speech_update` in USA (mostly loading and freeing pictures in ways that did not come up, and a speaker that no speech has), and character select with link cable in the prototype.

## Small functions (USA)

Complete. Each behaved like the ROM in 3000 to 10,000 random states with `python3 nonmatching/test/small.py <function> <draft.c> 3000`; in `scroll_update` four blocks were never reached, and they look dead.

| File | What differs | Bytes, C / ROM |
|---|---|---|
| `small/player_boss_advance.c` | registers | 96 / 96 |
| `small/pal_rotate.c` | registers | 138 / 138 |
| `small/counter_count.c` | three registers; the file also holds matched neighbours | 116 / 116 |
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
