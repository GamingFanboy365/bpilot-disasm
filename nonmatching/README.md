# Complete, but not matching

This folder held C that does the same as the ROM but does not compile to the same bytes yet. **No drafts are left:** all of them match by now and are in `src/`. The tests stay here. "Draft" below means the C as it was when it was tested.

`test/` runs a draft and the function of the ROM on the same random states in the Unicorn emulator (`pip install unicorn`) and compares the calls they make and all of the memory afterwards. It needs the USA ROM and the compiler of `tools/setup_compiler.sh`:

```
python3 nonmatching/test/comp_player.py src/act_comp_player.c 300 0
python3 nonmatching/test/track_edges.py src/plane_player_track_edges.c 300
python3 nonmatching/test/player_boss.py src/act_player_boss.c 300 0
python3 nonmatching/test/race_small.py racer_pal_pulse_update src/racer_pal_pulse_update.c 300 0
python3 nonmatching/test/red_zinger.py src/act_red_zinger.c 300 0
python3 nonmatching/test/speech.py src/fe_big_title.c 300 0
python3 nonmatching/test/objects.py draw src/iwram_obj_draw_all.c 300 0
python3 nonmatching/test/objects.py hits src/iwram_obj_hits.c 300 0
```

No difference was found in 700 to 5000 states each of the drafts. (`player_track_edges`, `camera_chase`, `init_start_pos`, `racer_pal_pulse_update`, `act_red_zinger`, `planePlayer`, `planeControl`, `act_comp_player`, `speech_update`, `act_player_boss`, `obj_check_hits`, `obj_draw_all` and `pal_rotate` match by now and are in `src/`.) Two limits: functions of the game that these call are replaced by stand-ins, and not every branch is known to be reached. The prototype was tested on fewer states, and not for every draft: `VERSION=proto` in front of the command.

## In the running game

`python3 tools/nonmatching_rom.py [-v usa|eur|proto]` builds a ROM for testing that runs the Thumb drafts in place of the originals. None is left at the moment. The originals are overwritten, so nothing can use them unnoticed. (ARM code runs from IWRAM, where a longer draft does not fit. Named on the command line, `nonmatching_rom.py obj_draw_all=src/iwram_obj_draw_all.c`, it is put in the ROM, too slow to play but good for the comparison of single calls below.)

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
* The drafts take other numbers of cycles whenever they change, so a later version can drift on another course: with the current one USA counts one refresh more from about step 820 of course 1. The refresh counter, the sound and data for drawing the screen differ from there on, the objects and racers do not.

Earlier runs lined the buttons up by frames of the screen, and 18 races of the prototype drifted apart. That was put down to the time, which was wrong for some: the step by step runs found two mistakes in the drafts, both fixed and both only in the prototype.
* `act_comp_player` searched for a racer close behind even where the ROM skips it, because the item is used anyway. The result was the same, so no test on states could show it; the order of the blocks did.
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

Not reached in the game: 4% of `speech_update` in USA (mostly loading and freeing pictures in ways that did not come up, and a speaker that no speech has).

## Small functions

No drafts are left; `pal_rotate`, `player_boss_advance`, `counter_count` and `scroll_update` match by now and are in `src/`. `test/small.py` still tests such a function against C.

## Voxel prototype

`test/extracted.py` edits extracted music, a sound, text and a sprite, builds the ROM and compares the sound and the screen of the running game with what the edits should give.

`test/rules.py` checks rules of the game instead of code: it flies in the USA ROM and prints how the start boost, a zipper, the computer's catch-up and homing shots behave (`docs/flight_model.md`). `test/articles.py` does the same for the articles on the Glowbos, the Champion Challenge and the items: which Glowbo is on each course and which unlock shows it, the hits each champion takes, and what the honeycombs give. Its `items` part covers the item odds of every mode, Mumbo's Head and the Saucer of Peril. `boosts` compares how long boosts last with the place and, in races of linked players, the distance to the leader. `multiplayer` checks which bought Glowbos appear in multiplayer races, and the speed of the autopilot. `test/linked.py` plays multiplayer races with two to four consoles on one cable (`tools/emu/bplink.c`), where each player has bought other Glowbos.

No drafts are left. `text_create`, `text_create_per_char`, `glyph_blit`, `sprite_create_no_tiles_p` and `players_create` match by now and are in `src/voxel_*.c`. `test/voxel.py` still tests a function of that ROM against C.
