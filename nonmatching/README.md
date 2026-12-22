# Complete, but not matching

C for functions that do the same as the ROM but do not compile to the same bytes yet. Nothing here is built into a ROM or counted in the progress tables. When a function matches it moves to `src/`.

| File | Function (USA) | Bytes, C / ROM |
|---|---|---|
| `player_track_edges.c` | the player and the walls of the course, `player_track_edges` | 1804 / 1824 |
| `planePlayer.c` | speed, height and movement of the player's plane, `planePlayer` | 5288 / 5028 |
| `planeControl.c` | steering, stunts, boosts and autopilot, `planeControl` | 7672 / 8372 |
| `act_comp_player.c` | the computer's planes, `act_comp_player` | 7764 / 8260 |
| `act_red_zinger.c` | the Fire Egg, `act_red_zinger`; only registers and a few positions differ | 2276 / 2276 |
| `act_player_boss.c` | the player's plane in the champion fights, `act_player_boss`; **not tested** against the ROM | 8412 / 8360 |
| `iwram_obj_check_hits.c` | collisions between objects, `obj_check_hits`; close; **not tested** | |
| `iwram_obj_draw_all.c` | draws the sprites and polygons of all objects, `obj_draw_all`; read from the assembly, **not tested** | |

`test/` runs a draft and the function of the ROM on the same random states in the Unicorn emulator (`pip install unicorn`) and compares the calls they make and all of the memory afterwards. It needs the USA ROM and the compiler of `tools/setup_compiler.sh`:

```
python3 nonmatching/test/equiv.py nonmatching/planePlayer.c planePlayer 300
python3 nonmatching/test/equiv.py nonmatching/planeControl.c planeControl 300
python3 nonmatching/test/comp_player.py nonmatching/act_comp_player.c 300 0
python3 nonmatching/test/track_edges.py nonmatching/player_track_edges.c 300
```

No difference was found in 700 to 1500 states each for the first four files; the others have not been run. Two limits: functions of the game that these call are replaced by stand-ins, and not every branch is known to be reached. Only the USA release was tested.
