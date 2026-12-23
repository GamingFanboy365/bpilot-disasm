The '''Champion Challenge''' is the duel at the end of each cup in ''[[Banjo-Pilot]]'': a one-on-one fight in the sky against the cup's champion.

== In the game ==
The player and the champion shoot at each other. Each has an energy bar, and the first whose bar runs out loses. A place in the top three of the cup is needed to enter.

{| class="wikitable"
! # !! Stage !! Champion !! Cup !! Level slot
|-
| 1 || Kazooie Klash || [[Kazooie (Banjo-Pilot)|Kazooie]] || Honeycomb Cup || 18
|-
| 2 || Humba Horror || [[Humba Wumba (Banjo-Pilot)|Humba Wumba]] || Jiggy Cup || 19
|-
| 3 || Banjo Brawl || [[Banjo (Banjo-Pilot)|Banjo]] || Beehive Cup || 20
|-
| 4 || Bottles Bother || [[Bottles (Banjo-Pilot)|Bottles]] || Feather Cup || 21
|-
| 5 || Jolly Roger Joust || [[Jolly Roger (Banjo-Pilot)|Jolly Roger]] || Pumpkin Cup || 22
|-
| 6 || Mumbo Maul || [[Mumbo Jumbo (Banjo-Pilot)|Mumbo Jumbo]] || Cauldron Cup || 23
|-
| 7 || Klungo Karnage || [[Klungo (Banjo-Pilot)|Klungo]] || Skull Cup || 24
|-
| 8 || Grunty Gallop || [[Gruntilda (Banjo-Pilot)|Gruntilda]] || Broomstick Cup || 25
|}

=== How a fight goes ===
Both planes are carried along the same path through the arena, and the player steers around it. The champion starts ahead. At marked places on the path the two change positions:
* While the champion is '''ahead''', it drops back or speeds up to stay at a fixed distance and fires its big shot at certain points.
* While it is '''behind''', it turns towards the player at certain points and fires bullets.

The rest of the time the champion drifts to the sides and up and down at random.

A hit by anything but bullets makes a plane drop and climb back. It cannot be hit in that way again until it has recovered, which takes about two and a half seconds.

=== Energy ===
Each champion takes less damage than the one before, or the same. The table shows how many hits of one kind empty the energy bar.

{| class="wikitable"
! Champion !! Ice Eggs or Fire Eggs !! Mumbo's Head !! Bullets
|-
| Kazooie || 14 || 8 || 41
|-
| Humba Wumba, Banjo, Bottles, Jolly Roger || 16 || 10 || 46
|-
| Mumbo Jumbo || 18 || 11 || 54
|-
| Klungo || 20 || 12 || 58
|-
| Gruntilda || 20 || 12 || 59
|}

The player's energy lasts for six of the champion's big shots; the seventh ends the fight. A bullet takes a twentieth of it.

=== Items ===
Honeycombs give four kinds of item in these fights. The chances in percent depend on the champion:

{| class="wikitable"
! Item !! Most champions !! Banjo and Gruntilda
|-
| Ice Egg || 30 || 45
|-
| Triple Ice Egg || 30 || 15
|-
| Golden Feather || 15 || 15
|-
| Mumbo's Head || 25 || 25
|}

While the player is behind the champion, the eggs are Fire Eggs instead.

=== In the prototype ===
In the [[Banjo-Pilot (September 29, 2004 prototype)|September 29, 2004 prototype]] the player's plane does not smoke and fall when its energy runs out: the fight cuts to the results within a second. Beating a champion earns no pages there.

== Technical details ==
''Addresses are for the USA release (SHA-1 <code>58551d404c46b14ce3611dbfb70848e05bec2dac</code>).''

The stages are levels 18 to 25. All share the same checkpoint, edge, flyby and camera data, which is byte-identical to the boss levels of the ''Diddy Kong Pilot'' (2003 build). Level 17 is a ninth stage of the same kind that no course record uses (see [[Unused content in Banjo-Pilot]]). The fights are run by the object classes <code>player_boss</code> (50), <code>boss_monitor</code> (51), <code>boss_marker</code> (52) and <code>comp_boss</code> (53).

[[Category:Banjo-Pilot]]
[[Category:Banjo-Pilot modes]]
