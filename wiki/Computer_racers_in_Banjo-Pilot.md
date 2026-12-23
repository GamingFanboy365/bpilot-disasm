The '''computer racers''' of ''[[Banjo-Pilot]]'' fly by simpler rules than the player, and their speed depends on how the player is doing. This article describes what the game's code does.

== How they fly ==
Each course has a path made of gates, one for each direction. A computer plane chases a point that moves along a smooth curve through the next gates. The point waits when the plane falls behind.

* They always fly at full throttle.
* They never do stunts, and walls and slow ground do not exist for them.
* They can be hit, and they use zippers and [[Items in Banjo-Pilot|items]].

== Top speed ==
In each mode the computer racers get a share of their character's normal top speed:

{| class="wikitable"
! Mode !! Share
|-
| Bottles GP, Grunty GP and Quickrace || 86 %
|-
| Endurance GP || 99.6 %
|-
| Jinjo GP || 107 %
|-
| [[Jiggy Challenge (Banjo-Pilot)|Jiggy Challenge]] against Bottles || 73 %
|-
| Jiggy Challenge against Gruntilda || 79 %
|}

Only in the Jinjo GP are they faster than the same character flown by the player. The two shares for the Jiggy Challenge are low because [[Bottles (Banjo-Pilot)|Bottles]] has by far the fastest plane.

The game also has a share of 95 % that was evidently meant for the Grunty GP: Time Trial selects it for Gruntilda's reversed courses, but no computer racers fly there. The Grunty GP itself uses the same value as the Bottles GP, so its computer racers are no faster.

== Catching up ==
While the player is in the first four places, every computer racer behind the player gets faster the further back it is: about 6 percent for each marker on the course that the player is ahead. The extra speed builds up and fades gradually.

What happens when the player is fifth or lower depends on the mode:
* In the Bottles GP, the Grunty GP and Quickrace the extra speed fades away. If the player has been '''last for 20 seconds''', the computer racers even slow down towards '''half speed''' until the player has passed somebody. This happens slowly, by about 3 percent each second.
* In the Endurance GP and the Jinjo GP the computer racers keep the extra speed they have at that moment.

In multiplayer races the human player who is furthest back counts, whatever the place, and there is no slowing down.

== Items ==
{| class="wikitable"
! Item !! When it is used
|-
| Ice Egg || when a homing shot has caught the plane, when somebody is close behind, or at random in marked parts of the course
|-
| Fire Egg || in marked parts of the course
|-
| Turbo Trainers || at random in marked parts of the course
|-
| Golden Feather || at once, unless the plane is in first place; then it is kept for a marked part or a homing shot
|-
| Mumbo's Head || at once, but it has no effect
|-
| Saucer of Peril || at once, unless the plane is in first place
|}

A computer racer that is caught by a homing shot while it holds an Ice Egg therefore normally gets away.

Only a human player's Mumbo's Head makes lightning. When a computer racer uses one, the item is gone and its character calls out, but nobody is struck. ''Diddy Kong Pilot'' (2003 build) has the same rule for the Wrench Barrel.

== Leftovers ==
The game can make computer racers stray from the ideal line and slow down, depending on a dislike of certain characters. In ''Diddy Kong Pilot'' this came from a table of rivalries. In the [[Banjo-Pilot (September 29, 2004 prototype)|September 29, 2004 prototype]] the table is still there, but nothing uses it. The release has dropped the table and always sets the value to zero, so its computer racers aim for the exact middle of the line.

== Technical details ==
''Addresses are for the USA release (SHA-1 <code>58551d404c46b14ce3611dbfb70848e05bec2dac</code>).''

Computer racers are flown by <code>act_comp_player</code>. The shares of the top speed are in <code>gCompSpeedByClass</code> (<code>0x0871566C</code>). In the September prototype, the share is 89 % in the Bottles GP, Grunty GP and Quickrace, 95 % in the Jinjo GP and 76 % against Gruntilda. It also has an unused 104 %; the release raised that to 107 % and uses it for the Jinjo GP. The row is chosen by <code>race_start</code>.

== See also ==
* [[Flying in Banjo-Pilot]]
* [[Champion Challenge]]

[[Category:Banjo-Pilot]]
