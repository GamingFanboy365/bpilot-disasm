# How the planes fly

From the USA release. `act_player` and `player_track_edges` are matched C in `src/`; the rest is read from the complete drafts in [`nonmatching/`](../nonmatching/README.md), which behave like the ROM in tests but were not checked by playing. A call covers two steps of 1/60 s, so the game applies most changes twice per call.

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
* Slowing ground lowers the limit, less so with a higher item level (0 to 7, `racer_item_level`). It does nothing to a plane that is invincible, hit or wobbling.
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
* **Second press:** in the hold-back phase of some boosts (`boostKind` 2) the player can let go of A and press it again. If the count is then between 6 and 20, the boost lasts its full time instead of 0.8 of it, and the throttle stays open by itself.
* A ring collected before a loop starts a boost at three quarters of the loop.

## The computer's planes (`act_comp_player`)

They press no keys. A plane chases a point that moves along a Catmull-Rom curve through four gates of the course's path; the point waits for a plane that is far behind it. The computer is always at full throttle, with the same three limits as a player.

It lacks walls, stunts, slowing ground and the height zones. A boost has no hold-back phase.

**Catch-up:** the forward speed is multiplied by `0x10000` + a handicap that follows the race:

* While the first player is in the first four, the handicap grows with the player's lead over that plane.
* If the first player is fifth or lower, it goes to 0, or to `-0x8000` (**half speed**) once a value of the player (`RacerInfo` + `0x80`, meaning not known) is over `0x4AF`. This slowing down is left out when `gGameSetup.raceKind` is 1 to 5.

It changes gradually, by at most 128 a step.

**Items** are used when the path marks a place for that kind, with a chance of 1000 in 65536 a call, or when an opponent is close behind.

## Autopilot

`plane_autopilot` flies the plane, once every two frames, in three states:

* **0:** it follows a smooth curve through the course's autopilot points. The point it aims at moves faster when the plane is near it. The speed rises in steps of 655 up to `autopilotSpeed`.
* **1:** from the point marked as the exit, for 120 frames. The speed falls in steps of 655 to `0x10000`, the normal top speed.
* **2:** from the last point until the plane crosses the line through it. It then takes the exit heading, and the player flies again.

In all three, each call closes a quarter of the difference in heading and an eighth in nose and bank; the bank aims at 16 times the heading change of that call. This comes from reading the code.

## Prototype of September 2004

`planeControl` has no `edgeSteer`: steering against the edge of the track always counts in full. In the release its effect falls by an eighth with each call. `struct Racer` is 4 bytes shorter for it.
