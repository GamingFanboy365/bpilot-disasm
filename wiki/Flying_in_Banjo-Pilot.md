This article explains how '''flying''' works in ''[[Banjo-Pilot]]'', from the game's own code. The numbers are the same for all [[Characters in Banjo-Pilot|characters]] unless noted; what differs between them is mainly top speed and turning.

== Controls ==
{| class="wikitable"
! Button !! Effect
|-
| A || accelerate
|-
| B || use an item, or fire bullets without one
|-
| Left, Right || turn
|-
| Up, Down || dive, climb
|-
| R || turn more sharply
|-
| L + Left or Right || roll to that side
|-
| L + Down || loop
|}

== Speed ==
* '''Diving makes the plane faster and climbing makes it slower.'''
* With the Golden Feather the limit is 1.2 times the normal top speed.
* After a hit by Mumbo's Head or the Saucer of Peril the plane wobbles, and its limit is half the normal top speed. That lasts five seconds for Mumbo's Head and a little over three for the Saucer.
* Some ground slows down a plane that flies low over it. The further back a racer is, the less it matters, and in eighth place it does nothing at all. The Golden Feather also cancels it.
* Hitting the ground hard drops the plane to its slow cruising speed and ends a [[Speed boosts in Banjo-Pilot|boost]].

== Turning ==
Holding R turns the plane one and a half times as fast at most, and gets there sooner. The price is that a plane turning with R and A held cannot go faster than its normal top speed.

A plane that touches a wall is turned along it. Steering against the wall loses its effect within a fraction of a second, and rolls and loops do not work there.

== Stunts ==
The '''loop''' is the more useful one: it shakes off a Fire Egg or Saucer of Peril that has caught the plane. Started in the last quarter of a second before the hit, it is also rewarded with a boost. See [[Items in Banjo-Pilot#Escaping|Escaping]].

The '''roll''' moves the plane sideways, which can dodge a shot that has not reached it yet.

The game's hints are confusing here. One explains the "roll" as L with left or right, and another explains a "barrel roll" as L with down, which is the loop.

== Technical details ==
''Addresses are for the USA release (SHA-1 <code>58551d404c46b14ce3611dbfb70848e05bec2dac</code>).''

One call of the plane code covers two steps of 1/60 second. The player's plane is flown by <code>planeControl</code> and <code>act_player</code>. The start of a loop or roll is only accepted when no other stunt or crash is going on.

== See also ==
* [[Speed boosts in Banjo-Pilot]]
* [[Computer racers in Banjo-Pilot]]

[[Category:Banjo-Pilot]]
