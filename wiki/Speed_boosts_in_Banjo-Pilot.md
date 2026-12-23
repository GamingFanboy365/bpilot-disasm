There are several kinds of '''speed boost''' in ''[[Banjo-Pilot]]''. All of them add the same amount of speed, whichever [[Characters in Banjo-Pilot|character]] is flying; they differ in how long they last.

{| class="wikitable"
! Boost !! Full power in first place !! Full power in last place
|-
| Start of the race || 1 second || 1.5 seconds
|-
| Zipper, most common kind || 1.7 seconds || 2.7 seconds
|-
| Turbo Trainers || 1 second || 2 seconds
|-
| Loop at the last moment || 0.3 seconds || 0.3 seconds
|-
| Pink boosters of a purple [[Glowbo (Banjo-Pilot)|Glowbo]] || 0.5 to 3.7 seconds each || the same
|}

The last places are helped: '''the further back a racer is, the longer most boosts last'''. In Time Trial they always last as long as in first place. In races of linked players without computer racers the distance to the leader counts as well as the place; see [[Items in Banjo-Pilot#Odds|the item odds]]. A player in second place who is far behind gets the longest boosts, twice the leader's time for the Turbo Trainers.

Any boost also shakes off a Fire Egg or Saucer of Peril. A hit, a crash or touching the ground ends a boost early.

== Start boost ==
The game times how long A has been held when the race begins. A boost is given if it was pressed between about a sixth and two thirds of a second before the start and not let go. Pressing it earlier gives nothing, and letting go starts the count again.

== Zippers ==
A zipper turns the plane in its direction, holds it back for a third of a second and then speeds it up. How it is flown through matters:
* '''Letting go of A''' for at least a tenth of a second during that third of a second gives the full time. The throttle then stays open by itself until the boost ends.
* Flying through with A held all the time, or not held at all, gives only 80 percent of the time.

The table above shows the full time.

== Loop ==
A loop that shakes off a homing shot in the last quarter of a second before it hits ends in a short boost. See [[Items in Banjo-Pilot#Escaping|Escaping]].

== Glowbos ==
Shooting a [[Glowbo (Banjo-Pilot)|Glowbo]] opens extra boosters on the course.

== Technical details ==
''Addresses are for the USA release (SHA-1 <code>58551d404c46b14ce3611dbfb70848e05bec2dac</code>).''

A boost has four phases: the hold-back (20 steps of 1/60 second), the rise, full power, and the fade. At full power it adds <code>0x780</code> to the forward speed. The time of full power is a base value plus an extra value multiplied by the place (0 to 7) and divided by 7. The start boost has 60 and 30 steps and the Turbo Trainers 60 and 60. Each zipper on a course has its own two values; the most common are 100 and 60.

[[Category:Banjo-Pilot]]
