# The champion fights

From the USA release. The champion's plane (`act_comp_boss`), the pellets, shots and damage, and the player's plane in these fights (`act_player_boss`) are matched C in `src/`.

Both planes follow a path of nodes with a spline through the last four. They change places at marked nodes: the champion starts ahead. While ahead it fires its big shot, while behind it turns towards the player and fires pellets. The nodes decide when.

## Damage

Both have an energy of `0x10000`. Damage to the champion is multiplied by `gBossDamageFactor`, which gets smaller from cup to cup; the USA, European and September 2004 builds have the same values.

| Fight | Factor | Ice Egg or Fire Egg | Pellets | Mumbo's Head |
|---|---|---|---|---|
| 1 Kazooie | 0.500 | 14 | 41 | 8 |
| 2 Humba Wumba, 3 Banjo, 4 Bottles, 5 Jolly Roger | 0.438 | 16 | 46 | 10 |
| 6 Mumbo Jumbo | 0.375 | 18 | 54 | 11 |
| 7 Klungo | 0.348 | 20 | 58 | 12 |
| 8 Gruntilda | 0.344 | 20 | 59 | 12 |

(Hits of one kind alone to empty the energy.)

* Everything but pellets makes a plane fall and climb back. It cannot be hit like that again while it falls.
* The player's plane has no such factor: the champion's shot takes `0x2666`, so the **seventh** hit ends the fight.
* Prototype of September 2004: a shot that takes the player's last energy does not start the end of the fight at once. The player's plane has no code for smoking and falling (`boss_fall` in the release), and `gPlayerBossAi` is 16 bytes shorter for it.

## Items

`weaponbossAllocate` picks from tables that depend on the opponent (`gBossItemOddsA` to `D`). Percentages:

| Item | Most champions | Characters 5 and 7 |
|---|---|---|
| Ice Egg | 30 | 45 |
| Triple Ice Egg | 30 | 15 |
| Golden Feather | 15 | 15 |
| Mumbo's Head | 25 | 25 |

With an item level of 1 the eggs are Fire Eggs instead. A, B and C are identical. The tables have rows for higher levels, but they are empty.

## Speed

The champion adjusts its speed to the distance: ahead of the player it speeds up when the player is close, and slows down when the player is far back, aiming at a distance of `0x3800`. It drifts to the side by up to 4000 units and changes its height at random.

## Checked in the running game

`nonmatching/test/articles.py champions` fights all eight champions in the USA ROM and counts the hits, and collects the same honeycomb a few hundred times with other random numbers. The item odds are picked by the character of the opponent in `weaponbossInit`, so a fight that is set up without its champion has no odds and its honeycombs give nothing.
