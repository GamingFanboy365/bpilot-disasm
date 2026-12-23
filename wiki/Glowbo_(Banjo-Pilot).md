'''Glowbos''' are small winged creatures hidden on the courses of ''[[Banjo-Pilot]]''. Shooting one opens extra speed boosters. They come in two colours and only appear after [[Cheato (Banjo-Pilot)|Cheato]] has sold them.

== In the game ==
Glowbos are shot with the plane's bullets. Each can be shot once in a race.

* The '''purple Glowbo''' opens a chain of pink boosters. Only the first one is there to begin with; flying through it makes the next one appear, and so on. Each booster turns the plane in the right direction, and the last one makes it roll or loop.
* The '''green Glowbo''' opens a single yellow booster that takes over the plane. It follows a set line around part of the course by itself, faster than its normal top speed, and cannot be hurt.

A booster disappears if it is not reached in time. The next booster of a chain stays for four seconds.

The two colours are sold separately for three kinds of race: 250 pages for a green one and 150 for a purple one. Those for the Grand Prix also appear in Quickrace. The others are for Time Trial and [[Jiggy Challenge (Banjo-Pilot)|Jiggy Challenge]]. In multiplayer, races with computer racers have the Glowbos bought for the Grand Prix, and races of the linked players alone have those bought for Time Trial. It is enough if one of the players has bought a Glowbo: it is there for everyone, and everyone can shoot it. The others do not get to keep it.

== Where they are ==
{| class="wikitable"
! Course !! Direction !! Glowbo !! Laps !! Boosters !! Time to reach the first
|-
| [[Spiral Mountain (Banjo-Pilot)|Spiral Mountain]] || normal || purple || all || 3 || 4 s
|-
| [[Jinxy's Dunes (Banjo-Pilot)|Jinxy's Dunes]] || normal || purple || all || 4 || 4 s
|-
| [[Jinxy's Dunes (Banjo-Pilot)|Jinxy's Dunes]] || reverse || purple || 1 and 2 || 3 || 4 s
|-
| [[Freezeezy Peak (Banjo-Pilot)|Freezeezy Peak]] || normal || purple || all || 3 || 6 s
|-
| [[Freezeezy Peak (Banjo-Pilot)|Freezeezy Peak]] || reverse || green || all || 1, autopilot || 4 s
|-
| [[Hailfire Peaks (Banjo-Pilot)|Hailfire Peaks]] || normal || green || all || 1, autopilot || 4 s
|-
| [[Treasure Trove Cove (Banjo-Pilot)|Treasure Trove Cove]] || normal || purple || all || 3 || 4 s
|-
| [[Treasure Trove Cove (Banjo-Pilot)|Treasure Trove Cove]] || reverse || purple || 1 and 2 || 3 || 12 s
|-
| [[Clanker's River (Banjo-Pilot)|Clanker's River]] || normal || green || all || 1, autopilot || 4 s
|-
| [[Grunty Industries (Banjo-Pilot)|Grunty Industries]] || normal || purple || all || 4 || 10.7 s
|-
| [[Grunty Industries (Banjo-Pilot)|Grunty Industries]] || reverse || green || all || 1, autopilot || 16 s
|-
| [[Gobi's Valley (Banjo-Pilot)|Gobi's Valley]] || normal || purple || all || 3 || 6 s
|-
| [[Freezing Furnace (Banjo-Pilot)|Freezing Furnace]] || normal || purple || all || 5 || 10.7 s
|-
| [[Mayahem Temple (Banjo-Pilot)|Mayahem Temple]] || normal || purple || all || 3 || 10.7 s
|-
| [[Mayahem Temple (Banjo-Pilot)|Mayahem Temple]] || reverse || green || all || 1, autopilot || 16 s
|-
| [[Steamy Vents (Banjo-Pilot)|Steamy Vents]] || normal || green || all || 1, autopilot || 4 s
|-
| [[Steamy Vents (Banjo-Pilot)|Steamy Vents]] || reverse || purple || all || 3 || 80 s
|-
| [[J. Roger's Lagoon (Banjo-Pilot)|J. Roger's Lagoon]] || normal || purple || all || 3 || 10.7 s
|-
| [[Witchyworld (Banjo-Pilot)|Witchyworld]] || normal || purple || all || 4 || 8 s
|-
| [[Breegull Beach (Banjo-Pilot)|Breegull Beach]] || normal || green || all || 1, autopilot || 4 s
|-
| [[Breegull Beach (Banjo-Pilot)|Breegull Beach]] || reverse || green || all || 1, autopilot || 4 s
|-
| [[Terrydactyland (Banjo-Pilot)|Terrydactyland]] || normal || purple || all || 4 || 5.33 s
|-
| [[Cauldron Keep (Banjo-Pilot)|Cauldron Keep]] || normal || purple || all || 3 || 10.7 s
|-
| [[Cauldron Keep (Banjo-Pilot)|Cauldron Keep]] || reverse || purple || 1 and 2 || 3 || 12 s
|}

8 of the 16 reversed courses have none: Spiral Mountain, Hailfire Peaks, Clanker's River, Gobi's Valley, Freezing Furnace, J. Roger's Lagoon, Witchyworld and Terrydactyland. Every course has one in the normal direction.

== The flight of the green Glowbo ==
The plane's speed on autopilot depends on its place in the race: from about 1.4 times its top speed in first place to 2.25 times in last place. When the ride ends, the speed falls back over two seconds and the player takes over again. In Time Trial it is always the slowest of these. In races of linked players without computer racers the distance to the leader counts as well as the place; see [[Items in Banjo-Pilot#Odds|the item odds]].

== Origin ==
In ''Diddy Kong Pilot'' (2003 build) the same job is done by balloons with a target on them. They hang in the air and sway, and they rise when a player comes near. The Glowbos took over their code, with everything set up for the swaying, but the part that moves them is gone: they beat their wings and stay in one place.

== Technical details ==
''Addresses are for the USA release (SHA-1 <code>58551d404c46b14ce3611dbfb70848e05bec2dac</code>).''

Glowbos are objects of class 44, still called <code>balloon</code> (<code>0x08016F6C</code>). Kind 0 is purple and switches on a <code>booster_blue</code> (class 45), kind 1 is green and switches on a <code>booster_autopilot</code> (class 46). The sprites are 117 and 119. The unlock flags are 155 to 160.

The placement is the same in the [[Banjo-Pilot (September 29, 2004 prototype)|September 29, 2004 prototype]].

== See also ==
* [[Speed boosts in Banjo-Pilot]]
* [[Items in Banjo-Pilot]]

[[Category:Banjo-Pilot]]
[[Category:Banjo-Pilot items]]
