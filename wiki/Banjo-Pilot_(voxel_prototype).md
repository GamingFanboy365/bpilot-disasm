The '''voxel prototype''' is an unfinished build of ''[[Banjo-Pilot]]'' with a 3D voxel landscape engine, released to the public on December 17, 2011.<ref>https://hiddenpalace.org/Banjo-Pilot_(Voxel_prototype)</ref> The finished game does not use this engine.

== In the game ==
The menus, single-player modes and shop work. Grand Prix races have five laps, and the first champion duel is about stealing coloured musical notes rather than shooting. After buying them from Cheato, the player can choose between three planes: beginner, standard and expert. Multiplayer stops at an empty screen when tried without a link partner.

=== Courses ===
Spiral Mountain, Treasure Trove Cove, Chilly Chasm, Clanker's River, Lava Jetty, Terrydactyland, Freezeezy Peak, Jolly Roger's Lagoon, Cauldron Keep, Gobi's Valley, Breegull Beach, Hailfire Peaks, Jinxy's Dunes, Witchyworld, Steamy Vents and Mayahem Temple.

'''Chilly Chasm''' and '''Lava Jetty''' are names that only this build has; the release has [[Grunty Industries (Banjo-Pilot)|Grunty Industries]] and [[Freezing Furnace (Banjo-Pilot)|Freezing Furnace]].

Most of the courses share only their names with those of the release. Two have the layout of a release course with another name: Chilly Chasm is laid out like [[Freezeezy Peak (Banjo-Pilot)|Freezeezy Peak]], bend for bend, and Breegull Beach follows [[Cauldron Keep (Banjo-Pilot)|Cauldron Keep]] more loosely. Both layouts are also in ''Diddy Kong Pilot'' (2003), as ''Chilly Length'' and ''Icy Passage''.

== Debug features ==
* '''Level select and sprite viewer''': press L in the menus. Hold R and press left or right to choose, A to start.
* '''Free movement''': hold SELECT during a race.
* '''Instant win''': pause and press L (may take a few tries). Pressing R instead loses the race: the player finishes last.

The level select includes ''Trev Test Zone'', a playable version of Spiral Mountain with other colours. The credits name Trevor Attwood as lead programmer.

The ''Reverse Controls'' option has no effect in single player: the game reads it and then replaces it with a fixed value.

== Flight ==
Planes handle differently from the released game:
* A plane that hits a wall bounces off and loses speed by the angle of the hit. In the release it is turned along the wall.
* The start boost rewards pressing A right after the green light. Holding A during the countdown gives nothing, while the release rewards it.
* The only stunt is a barrel roll. There is no loop.
* The nose can be pointed much further up and down.
* The computer's planes follow the same rules as the player's, walls included.

== Unused content ==
* Six songs. Races are silent in this version, but three pieces of course music and their versions for the last lap are already in it, and are the same as in the finished game. There they play on nine courses: [[Spiral Mountain (Banjo-Pilot)|Spiral Mountain]], [[Clanker's River (Banjo-Pilot)|Clanker's River]] and [[Mayahem Temple (Banjo-Pilot)|Mayahem Temple]]; [[Treasure Trove Cove (Banjo-Pilot)|Treasure Trove Cove]], [[J. Roger's Lagoon (Banjo-Pilot)|J. Roger's Lagoon]] and [[Breegull Beach (Banjo-Pilot)|Breegull Beach]]; [[Freezeezy Peak (Banjo-Pilot)|Freezeezy Peak]], [[Freezing Furnace (Banjo-Pilot)|Freezing Furnace]] and [[Cauldron Keep (Banjo-Pilot)|Cauldron Keep]]
* Six secrets in [[Cheato (Banjo-Pilot)|Cheato's]] shop that he never offers: "SAUCER MODE", which he says lets you "race as a flying saucer", and "SECRET 1" to "SECRET 5". Buying them in a modified copy of the game does nothing
* "SPECIAL WEAPONS", which Cheato does sell, for 10 pages. It has no effect either, and he says nothing after the sale
* Five greetings for the [[Jiggy Challenge (Banjo-Pilot)|Jiggy Challenge]]: three from Bottles, such as "I'M FEELING LUCKY TODAY, PUNK", and two from Gruntilda, such as "WASTE OF TIME IF YOU ASK ME"
* Messages such as "SELECT A SLOT", "WRONG WAY", "WINNER!" and "Match!"
* An earlier map of Spiral Mountain, with unfinished rivers and stray squares of water and rock
* A flying saucer weapon that hunts the leading plane. It is finished, but nothing in the game launches it
* Two more racers, an orange figure with a brimmed hat and one with a blue cap. They have pictures from every side like the nine characters and work when put into a race, but cannot be chosen, and nothing in the game names them
* Seven more colours for the Jinjo's plane and pilot: blue, green, orange, light blue, pink, red and yellow. The game only shows the purple one
* A blue lamp for the starting lights
* Two fonts, one of them in Gothic script. The finished game has them too, and does not use them either
* Two fir trees, a bush and three flowers that stand on no course
* Icons: a film camera, a control pad, a tick, turn arrows, large numbers for the places 1st to 8th, a bar of six honeycombs, and the heads of Banjo and Kazooie with arrows or music notes
* A lens flare effect
* A test object made of two triangles

== Technical details ==
Each course is a landscape of 1024 × 1024 cells with a height and a colour. Walls are a separate 3D mesh. The picture is drawn as 120 columns, each two pixels wide, from the nearest land to the farthest. For speed the drawing routine rewrites parts of its own code for each column.

ROM header XXXX 01, SHA-1 <code>51b7fe0af316f4c25e08b2c8348b579e86697e3f</code>. The debug menu is at <code>0x0800F668</code>, free movement at <code>0x0803F874</code>, the renderers at <code>0x08015E30</code> and <code>0x08016970</code>.

== References ==
<references />

[[Category:Banjo-Pilot]]
[[Category:Banjo-Pilot development]]
