'''Items''' in ''[[Banjo-Pilot]]'' come from the honeycombs on the courses. Which one a racer gets is random and depends on the race position.

{| class="wikitable"
! Item !! Effect !! Type !! Fired by !! Same type in Diddy Kong Pilot (2003)
|-
| Ice Egg || dropped behind the plane; a racer that hits it crashes || 1 || <code>0x0801ECF8</code> || Zinger
|-
| Triple Ice Egg || three Ice Eggs || 2 || <code>0x0801ECF8</code> || three Zingers
|-
| Fire Egg || flies at the next racer ahead || 3 || <code>0x0801CFBC</code> || Pink Buzz
|-
| Triple Fire Egg || three Fire Eggs || 4 || <code>0x0801CFBC</code> || three Pink Buzzes
|-
| Turbo Trainers || a burst of speed: one second in first place, up to two in last || 5 || <code>0x0801F1CC</code> || TNT Barrel
|-
| Golden Feather || invincibility: five seconds in first place, up to ten in last || 6 || <code>0x0800C1C4</code> || Rambi
|-
| Mumbo's Head || strikes the other racers with lightning, which halves their top speed for five seconds; does nothing when a computer racer uses it || 7 || <code>0x0801F560</code> || Wrench Barrel
|-
| Saucer of Peril || flies along the course towards the racer in first place, but catches the first racer it touches on the way; the victim also flies at half its top speed for a little over three seconds || 8 || <code>0x0801DFC8</code> || Blue Buzz
|}

Types 9 and 10 are the pairs left after using one egg of a triple.

== Escaping ==
Fire Eggs and the Saucer of Peril catch the plane first and hit it one second later. A loop ('''L''' and down) in that second shakes them off. If it starts in the last quarter of a second, the loop also ends in a [[Speed boosts in Banjo-Pilot|speed boost]]. Dropping an Ice Egg, any speed boost and the Golden Feather get rid of them as well.

A roll to the side ('''L''' and left or right) does not help once they have caught the plane. The game's own hints can be misread here: one of them tells the player to avoid weapon fire with a "barrel roll", but the buttons it gives, L and down, are those of the loop.

== Odds ==
Chance in percent, by race position. <code>weaponInit</code> (<code>0x0801F9D8</code>) picks the table for the mode.

=== Single-player races (byte-identical to Diddy Kong Pilot 2003) ===
Table <code>0x087164A8</code>.
{| class="wikitable"
! Item !! 1st !! 2nd !! 3rd !! 4th !! 5th !! 6th !! 7th !! 8th
|-
| Ice Egg || 30 || 15 || 5 || 0 || 0 || 0 || 0 || 0
|-
| Triple Ice Egg || 20 || 5 || 0 || 0 || 0 || 0 || 0 || 0
|-
| Fire Egg || 25 || 20 || 10 || 5 || 0 || 0 || 0 || 0
|-
| Triple Fire Egg || 15 || 15 || 20 || 20 || 10 || 0 || 0 || 0
|-
| Turbo Trainers || 10 || 10 || 30 || 30 || 30 || 20 || 20 || 10
|-
| Golden Feather || 0 || 0 || 10 || 30 || 40 || 70 || 60 || 50
|-
| Mumbo's Head || 0 || 0 || 0 || 0 || 5 || 10 || 20 || 40
|-
| Saucer of Peril || 0 || 35 || 25 || 15 || 15 || 0 || 0 || 0
|-
| ''Total'' || 100 || 100 || 100 || 100 || 100 || 100 || 100 || 100
|}

=== Jiggy Challenge ===
Table <code>0x08716388</code>.
{| class="wikitable"
! Item !! 1st !! 2nd
|-
| Ice Egg || 30 || 0
|-
| Triple Ice Egg || 5 || 0
|-
| Fire Egg || 20 || 20
|-
| Triple Fire Egg || 10 || 5
|-
| Turbo Trainers || 15 || 10
|-
| Golden Feather || 15 || 20
|-
| Mumbo's Head || 0 || 10
|-
| Saucer of Peril || 5 || 35
|-
| ''Total'' || 100 || 100
|}

=== 2-player dogfight ===
Table <code>0x08715DE8</code>.
{| class="wikitable"
! Item !! 1st !! 2nd
|-
| Ice Egg || 26 || 18
|-
| Triple Ice Egg || 18 || 18
|-
| Fire Egg || 18 || 26
|-
| Triple Fire Egg || 18 || 18
|-
| Turbo Trainers || 0 || 0
|-
| Golden Feather || 15 || 15
|-
| Mumbo's Head || 5 || 5
|-
| Saucer of Peril || 0 || 0
|-
| ''Total'' || 100 || 100
|}

=== 3-player dogfight ===
Table <code>0x08715CC8</code>.
{| class="wikitable"
! Item !! 1st !! 2nd !! 3rd
|-
| Ice Egg || 30 || 10 || 20
|-
| Triple Ice Egg || 20 || 10 || 10
|-
| Fire Egg || 20 || 25 || 10
|-
| Triple Fire Egg || 10 || 25 || 10
|-
| Turbo Trainers || 0 || 0 || 0
|-
| Golden Feather || 15 || 20 || 25
|-
| Mumbo's Head || 5 || 10 || 25
|-
| Saucer of Peril || 0 || 0 || 0
|-
| ''Total'' || 100 || 100 || 100
|}

=== 4-player dogfight ===
Table <code>0x08715BA8</code>.
{| class="wikitable"
! Item !! 1st !! 2nd !! 3rd !! 4th
|-
| Ice Egg || 25 || 15 || 20 || 25
|-
| Triple Ice Egg || 20 || 15 || 15 || 10
|-
| Fire Egg || 20 || 25 || 10 || 10
|-
| Triple Fire Egg || 15 || 20 || 20 || 10
|-
| Turbo Trainers || 0 || 0 || 0 || 0
|-
| Golden Feather || 15 || 15 || 15 || 20
|-
| Mumbo's Head || 5 || 10 || 20 || 20
|-
| Saucer of Peril || 0 || 0 || 0 || 0
|-
| ''Total'' || 100 || 100 || 100 || 95
|}

Multiplayer races use four more tables (<code>0x08715F08</code>, <code>0x08716028</code>, <code>0x08716148</code>, <code>0x08716268</code>), all alike: the single-player table with one change, 4th place gets Mumbo's Head 5 and the Golden Feather 25 instead of 0 and 30. <code>0x08716268</code> is for races with computer racers, where the column is the place as usual.

The other three are for races of two, three or four linked players without computer racers. There the distance counts as well: everybody but the leader moves one column to the right for every two gates of the track they are behind the leader, up to 8th. A player in second place who is four gates back gets the items of 4th place, and one who is far back those of 8th.

The last column of the 4-player dogfight table adds up to only 95, so about one honeycomb in twenty gives the racer in fourth place nothing. In the [[Banjo-Pilot (September 29, 2004 prototype)|September 29, 2004 prototype]] the 3-player table had the same kind of mistake (90 in third place), which was corrected for the release.

[[Category:Banjo-Pilot]]
[[Category:Banjo-Pilot items]]
