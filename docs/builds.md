# The four builds

| | USA | Europe | September 29, 2004 prototype | Voxel prototype |
|---|---|---|---|---|
| Name here | `usa` | `eur` | `proto` | `voxel` |
| Game code / maker | BAJE 78 | BAJP 78 | XXXX 01 | XXXX 01 |
| Size | 16 MB | 16 MB | 0x1FE0000 | 0xED3560 |
| `AgbMain` | `0x08020D94` | – | `0x08020368` | `0x0800022C` |
| Functions found | 1387 | 1386 | 1360 | 1180 |
| Languages | English (4 more unreachable) | 5 | 5 | English only |
| Save signature | GP04 | GP03 | GP10 | GP11 |
| Text entries | 330 | 330 | 320 | 262 |
| Engine | tile based | tile based | tile based | voxel |

The upper 16 MB of the September prototype hold no game data: they are the bytes `0C 0F` repeated, which is filler of the dump.

## How close they are

Functions matched by `tools/match.py` (exact / by position between exact ones / similar):

| | exact | order | near |
|---|--:|--:|--:|
| USA – Europe | 1174 | 161 | 14 |
| USA – September prototype | 841 | 110 | 289 |
| USA – voxel | 65 | 35 | 30 |

USA and Europe are the same program with small changes. The differences are nearly all about language (`VERSION_EUR` and `VERSION_USA` in `src/`): the options page has no language row in the USA build, and the time record label (`init_hud_time_record`) and the pause menu's two questions are always English there. The player labels beside the life meters are P1 to P4 in the USA build in every language, while the European one also has J1 to J4 (French, Spanish), S1 to S4 (German) and G1 to G4 (Italian) (`init_life_meter`). All 330 text entries are identical in all five languages, though four of them are only leftovers in the USA ROM (see [unused content](unused_content.md#four-languages-in-the-usa-rom)), and so are the nine character records. The September prototype is the same game a few months younger. The voxel prototype is a different program: what it shares with the others is mainly the audio library and support code.

## September 29, 2004 prototype and the release

* **Boot**: goes straight to the main menu, without the legal, THQ, Rare and title screens.
* **Courses**: every course has the same objects in the same places except for a handful (one booster moved on Cauldron Keep, Clanker's River and Hailfire Peaks; a few pieces of scenery moved on Terrydactyland, which also lost one, and one moved on Grunty Industries). The compressed scenery (ground and horizon maps) of all levels was rebuilt.
* **Battle maps**: these changed most. Scenery and starting positions moved on all four. Arctic Blast and Rusty Bucket Bay were made smaller: their edges span 1860 × 1867 and 2871 × 2897 units in the prototype, 1518 × 1571 and 2382 × 2281 in the release (79 to 84%). Their small maps on the screen (sprites 36 and 37) were redrawn to match.
* **Snow**: the palettes of Freezeezy Peak and Cauldron Keep (levels 7 and 1) are almost white, which hides the edge of the track. In the release they are light blue. The third ice course, Freezing Furnace, differs in only 15 colours (161–175); the prototype still has those of DKP 2003.
* **Backgrounds** (front end pages): the sky of the Jinjo's page (8) is that of the "Intro" page, gold; the release has a blue one. The ending of the Broomstick cup (20) has no ground, that of the Cauldron cup (18) was drawn anew, and the sky of the introduction (30) is paler. The legal page says 2004.
* **Characters**: no difference in any of the nine records.
* **Drawing**: the release leaves out a sprite whose parts no longer fit into sprite memory; the prototype writes past the end of the list (see `docs/objects.md`).
* **Item odds**: one column of one table. In the 3-player dogfight table the third place added up to 90; the release raised the Golden Feather and Mumbo's Head from 20 to 25 each. (The 4-player table's last column adds up to 95 in every build.)
* **Music**: 31 songs against 34. Witchyworld plays the music of Hailfire Peaks; its own song is in the ROM and used only by the front end. The battle maps use race songs, while the release has a song for them.
* **Sound effects**: 440 against 452.
* **Fire Egg and Golden Feather**: a Fire Egg that has caught a plane is shaken off by invincibility in both. The prototype forgets to clear the mark "caught" (`RACER_CAUGHT_RED`), and a homing shot that reaches a marked plane just vanishes (`react_red_zinger`, `react_blue_zinger`). So the plane stays safe from Fire Eggs and the Saucer of Peril until a loop, a boost, a hit or a dropped Ice Egg clears the mark (`act_red_zinger`; read from the code). The release clears it.
* **Credits**: started by hand, the credits show a corrupted, dead screen. The release shows them properly. Reaching them by finishing the Grunty GP was not tested.
* **Ostriches**: two on Terrydactyland that the release removed.
* **Sprites** (compared frame by frame): every sprite of the characters and planes in the race is the same. The spinning honeycomb (43) was drawn anew and is about 1.4 times as wide on the screen at the same distance; four of the explosion's six pictures (44) and 23 characters of the race font (152) changed as well. The September prototype has the crocodile balloon (125), the release has the pterodactyl (94), the translated pause menus (184-195) and more labels.
* **Front end sprites**: the hopping Jinjo is smaller with 16 pictures instead of 18, the goldfish of the trophy room is a deeper orange, its speech bubble yellow instead of white, and the hand with which the release points at trophies does not exist yet. In the win sequence three racers appear as their talking portraits, cut off at the waist: Mumbo (59), Klungo (67) and Jolly Roger (69) in `gCharWinSprites`. For Mumbo there is no other sprite yet (177 in the release). Those of Klungo and Jolly Roger are in the ROM already, 164 and 165, the same pictures as 175 and 176 of the release, but nothing uses them [seen in the emulator, also with the two numbers put into the table]. The Dogfight icon of the multiplayer mode menu is the one with the music notes (15), the release has a new one of Banjo and Kazooie (16). The trophy shelf has no book (165), which opens the photo album in the release (icon and shelf seen in the emulator). Gruntilda's figure is one sprite of two rows; the release has two sprites with the same pictures.
* **Starting grid**: the computer's racers are sorted by a bias against each character, lowest first, with the human players behind them (`race_grid_setup`). The three functions that could set the bias, one of them from *Diddy Kong Pilot*'s table of rivalries, have no caller.
* **Race display** (read from the code): "Wrong way" plays its sound once, when the text appears; the release repeats it while the text is up, and louder. The final lap keeps the course's music; the release plays a jingle first on courses with song 32. At the finish the place slides to the middle as it was last drawn; the release draws it again with the final place.
* **Glowbos and coins**: shooting a purple Glowbo (`balloon` in the code) has a sound that depends on the distance, and coins are quieter (volume 127 against 200).
* **Walls** (`player_track_edges`, read from the code): a plane that goes back past the start of its wall is handed to the one before, but nothing checks whether it has passed the end; it keeps the old wall until it is out of range and the search starts again. The release also steps forward to the next wall.
* **Position of the walls**: 11 of the 16 courses had walls touched up after the prototype, by at most 45 units and mostly by moving a few corners. The largest changes are on J. Roger's Lagoon, Gobi's Valley, Treasure Trove Cove, Breegull Beach, Cauldron Keep and Freezeezy Peak. Clanker's River, Terrydactyland, Mayahem Temple, Freezing Furnace and Jinxy's Dunes have exactly the same walls *(computed)*.
* **Lap gates of J. Roger's Lagoon**: the only gates that changed. In the first bend after the start, three gates of the normal direction and six of the reversed one moved by 6 to 25 units, where the walls changed too. The prototype still has the gates of *Diddy Kong Pilot* (2003) *(computed; the reason is not known)*.
* **No spectator camera**: the release has a camera mode (7, `camera_spectate_update`) that the prototype lacks.
* **Demo mode**: when the halfword at `gGameSetup` + 2 (0 normal, 1 reversed course) is 2, A, B, SELECT, START, L or R ends the race and opens the results (`game_process`; tested in an emulator). It looks like the way out of a self-playing demo. The release has no such check, and it was not established whether the prototype ever sets 2.
* **Records**: moving through the courses in Time Trial shows the names of the race and lap record holders the wrong way round (`tracksel_highlight_update`; read from the code). The release fixed it.
* **Options**: there is a language row, as in the European release. The USA release skips it (`options_items_create`).
* **Rosettes**: nine places in the save data, ten in the release (`save_defaults`).
* **Boss wins**: no pages are awarded (`state_18_gp_boss_result_speech`).
* **Voices**: spoken lines play one sample after another at a fixed pitch. The release added random pauses and pitch and does not repeat a sample (`speech_box_update`).
* **Wipes**: full-screen wipes start without a sound. Shapes 11 to 13 and wipes drawn from straight edges have code that nothing calls (`src/proto_only.c`).
* **Link play**: the receive queue holds 8 frames per player instead of 16, a lost player is not reset, and the error page neither resumes the sound nor resets the link (`link_vblank`, `link_player_check`, `state_63_link_error`).
* **Languages**: the prototype's French, German, Spanish and Italian texts have 320 entries, the English 321. English 171 (HOWEVER, I'VE HEARD THAT GRUNTILDA…) is missing from them, but the code uses the same numbers for every language, so from there on each number gives the text after the right one. Tested with French and Spanish chosen in the options: Cheato opens with his second greeting, his shop lists pieces of later speeches as names and prices, and Bottles greets the player of the Jiggy Challenge with entry 230, which is unused in English. The European build has its lists in step.
* **Photo Album**: the prototype's Cheato price list ends at BATTLE TRACK 4. The release adds PHOTO ALBUM and the text explaining it.
* **Text**: ten entries fewer, and British wording that the release made more American: "DIDN'T REALISE" → "REALIZE", "YOU'VE PIPPED ME TO THE POST" → "YOU'VE BEAT ME TO THE POST", "HE'S A DAB HAND AT" → "HE'S GREAT AT", "NOW CLEAR OFF" → "NOW CLEAR OUT". The release also explains that Jiggy Challenge starts with one track.
