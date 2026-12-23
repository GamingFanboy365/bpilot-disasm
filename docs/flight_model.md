# How the planes fly

From the USA release. All of it is matched C in `src/`. A call covers two steps of 1/60 s, so the game applies most changes twice per call.

## Speed

`0x10000` stands for the character's own top speed (`Racer.topSpeed`).

| State | Limit |
|---|---|
| holding A | `0x10000` |
| invincible | `0x13333` (1.2 times) |
| wobbling (flag 13 of the racer) | `0x8000` (half) |

* Below the character's cruise speed (`cruiseSpeed`) the plane gains 655 a step with A and 328 without. Above it two tables decide, one for A held and one for A released (`throttleCurve`, `brakeCurve`), indexed by the speed.
* The nose counts twice into the forward movement: **diving is faster, climbing slower**.
* A boost adds up to `0x780` to the forward speed, whatever the character.
* Slowing ground lowers the limit, less so with a higher item level (`racer_item_level`: the place, 0 for the first to 7 for the last; 0 in Time Trial), and not at all at 7. It does nothing to a plane that is invincible, hit or wobbling.
* Touching the ground at a vertical speed of -20 or faster cuts the speed to cruise speed and ends a boost.

## Steering (`planeControl`)

* The turn rate runs to `0xFFFF` either way; **R** raises that to `0x18000` and builds it up half as fast again. **L** freezes it.
* The nose goes to `0x1800` up or down.
* **L and down** is a loop, **L and left or right** a barrel roll that also slides the plane to that side.
* The plane may fly between the character's `minY` and `maxY` + 1000 and is slowed down within 500 of both ends.
* Against a wall the plane is turned along it, steering against the wall fades out within eight calls, and the L stunts are blocked.

## Boosts

* **Start boost:** `act_player` counts how long A is held before the start (2 per call, back to 0 when A is let go). A count of **10 to 40** when the race starts gives a boost, so A has to go down about a sixth to two thirds of a second before the start and stay down.
* A boost has four phases: a short hold-back, the rise (`0x3332` a call), full power, and the fade (`0x1000` a call). Full power lasts longer with a higher item level.
* **Letting go:** in the hold-back phase of some boosts (`boostKind` 2) the player can let go of A. The time without A is counted until it is pressed again or the phase ends (20 at most). If the count is 6 or more, the boost lasts its full time instead of 0.8 of it, and the throttle stays open by itself.
* **Reward for an escape:** a loop that shakes off a homing shot at the last moment gives a boost at three quarters of the loop. See below.

## Shaking off a homing shot

The Fire Egg (`act_red_zinger`) and the Saucer of Peril (`act_blue_zinger`) do not hit at once. They catch the plane (`RACER_CAUGHT_RED`, `RACER_CAUGHT_BLUE`), stay behind it and count from 60 down by 2 a call: one second. At 0 they hit.

* **A loop** (L and down) clears both flags, and the shot is gone. If fewer than 15 are left of the 60, so in the last quarter of a second, `RACER_LOOP_REWARD` is set and the loop ends in a boost.
* **Dropping an Ice Egg** (`act_yellow_zinger`) clears the flags as well. The computer's planes do this: a plane that is caught uses its Ice Egg at once.
* A second homing shot that reaches the plane during such a loop hits at once.
* Invincibility also gets rid of the shot, and starting a boost clears the flags too.
* The Saucer of Peril follows the course until it is near the leader and then steers at them, but `react_blue_zinger` catches any plane it touches on the way. Of 16 launches from the last place in the running game, 14 caught a racer, and only 5 of those were in first place at that moment.
* `weaponManager` calls `weapon_cast_lightning` only for `CLASS_PLAYER`: a computer racer's Mumbo's Head is used up without any effect.
* A shot that is still behind gives up when it comes close to a plane whose boost does not fade yet (`RACER_BOOST_HOLDS`).
* The barrel roll does nothing to these flags.

## The computer's planes (`act_comp_player`)

They press no keys. A plane chases a point that moves along a Catmull-Rom curve through four gates of the course's path; the point waits for a plane that is far behind it. The computer is always at full throttle, with the same three limits as a player.

It lacks walls, stunts, slowing ground and the height zones. A boost has no hold-back phase.

**The path** (`ai_path`, `ai_path_rev` for the reversed course) starts with the number of the first gate, which is `0xFFFF` in an empty path, and the count. A gate has `0x2C` bytes: a point, links to the next gates, its heading, where items may be used, both ends, the line across the course, and in boss fights whether it has markers, for which side, and whether the planes change places there (`struct AiPathNode`). The computer's planes also note where the byte `0x13` of the gates begins and ends to be set, but do nothing with it.

**Catch-up:** the forward speed is multiplied by `0x10000` + a handicap that follows the race:

* While the first player is in the first four, the handicap grows with the player's lead over that plane.
* If the first player is fifth or lower and `raceKind` is 1 to 5 (in the release the Endurance and Jinjo GP), it stays as it is.
* If the first player is fifth or lower in the other races, it goes to 0, or towards `-0x8000` (**half speed**) once the player has been **in the last place for 20 seconds** (`RacerInfo.lastTicks` over 1199, 2 per call). It ends when the player passes somebody. The time only counts in single-player races, and `gGameSetup.raceKind` must be 0: Bottles GP, Grunty GP and Quickrace.

It changes gradually, by at most 128 a step. The way to half speed is slower still, 32 a step: 3 % a second, so it takes 17 seconds.

These rules, the start boost, a zipper and the homing shots were also checked in the running USA game with `nonmatching/test/rules.py`. `nonmatching/test/articles.py boosts` compares the times of the Turbo Trainers, the Golden Feather and a zipper with `racer_item_level`, also in races of linked players (mode 5).

**Items** are used when the path marks a place for that kind, with a chance of 1000 in 65536 a call, or when an opponent is close behind.

### Speed of the computer's planes

Their top speed is that of the character times a factor from `gCompSpeedByClass[raceKind]` (`init_comp_player`; `race_start` chooses the row):

| Row | Races | Release | September prototype |
|--:|---|--:|--:|
| 0 | Bottles GP, Grunty GP, Quickrace | 0.8575 | 0.8880 |
| 1 | release: none; prototype: Jinjo GP | 0.9505 | 0.9505 |
| 2 | Endurance GP | 0.9963 | 0.9963 |
| 3 | release: Jinjo GP; prototype: none | 1.0726 | 1.0421 |
| 4 | Jiggy Challenge, Bottles | 0.7318 | 0.7318 |
| 5 | Jiggy Challenge, Gruntilda | 0.7928 | 0.7623 |

## Autopilot

A green Glowbo opens the booster that starts it.

`plane_autopilot` flies the plane, once every two frames, in three states:

* **0:** it follows a smooth curve through the course's autopilot points. The point it aims at moves faster when the plane is near it. The speed rises in steps of 655 up to `autopilotSpeed`, which is 1.375 to 2.25 times the top speed by `racer_item_level` at the moment the booster is touched. Checked in the running game with `nonmatching/test/articles.py multiplayer`, in races of linked players too.
* **1:** from the point marked as the exit, for 120 frames. The speed falls in steps of 655 to `0x10000`, the normal top speed.
* **2:** from the last point until the plane crosses the line through it. It then takes the exit heading, and the player flies again.

In all three, each call closes a quarter of the difference in heading and an eighth in nose and bank; the bank aims at 16 times the heading change of that call. This comes from reading the code.

## Prototype of September 2004

`planeControl` has no `edgeSteer`: steering against the edge of the track always counts in full. In the release its effect falls by an eighth with each call. `struct Racer` is 4 bytes shorter for it.
