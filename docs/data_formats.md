# Data formats

Addresses for USA / Europe / September 2004 prototype. The voxel prototype has its own formats, see [voxel_prototype.md](voxel_prototype.md). `tools/find_data.py` locates everything here and writes `config/<build>/data_map.txt`.

| Table | USA | Europe | Prototype | Layout |
|---|---|---|---|---|
| `gSpriteTable` | `0x0828E0F0` | `0x0828ECC0` | `0x082898E0` | 16 bytes: graphics, palette, animation, type |
| `gObjClassTable` | `0x0828ED60` | `0x0828F930` | `0x0828A400` | 64 × 16 |
| `gLevelHeaders` | `0x0828F5BC` | `0x0829018C` | `0x0828AC18` | 30 × 0x94, pointers to a level's pieces |
| `gCourses` | `0x08059A4C` | `0x08059D70` | `0x080578C0` | 45 × 0x1C |
| `gCharInfo` | `0x0871461C` | `0x087149DC` | `0x086EF79C` | 9 pointers to records |
| `gFePages` | `0x0871719C` | `0x0871755C` | `0x086F2460` | 31 × 0x5C, front end backgrounds |
| `gHorizonBlocks` | `0x08108888` | `0x08108BE8` | `0x08103460` | 32-byte blocks |
| `gGroundBlocks` | `0x0810FAA8` | `0x0810FE08` | `0x0810A680` | 16-byte blocks |

## Course record

Text number, level slot, reverse flag, palette, sky, number of icons, icons. Records 0–15 are the courses, 16–31 the reverse courses, 32–39 the champion stages, 40–43 the battle maps, 44 the credits (which run on level 10).

## Text

One block per language with a GBA BIOS style header: type 0x00 is stored (English), 0x10 is LZ77 (the others). A block is a list of records: a 32-bit flag (0x100 = speech shown in pages), then a NUL-terminated string padded to four bytes. Control codes such as `{04}` and `{05}` draw button symbols. `tools/text.py <build>` decodes all five languages. In the USA ROM only English belongs to the game, see [unused content](unused_content.md#four-languages-in-the-usa-rom).

| | English | French | German | Spanish | Italian |
|---|---|---|---|---|---|
| USA | `0xCF7EC0` | `0xCFCF14` | `0xCFF474` | `0xD0180C` | `0xD03CDC` |
| Prototype | `0xC6BEC0` | `0xC70824` | `0xC72C80` | `0xC7503C` | `0xC77458` |

## Sprites

A container starts with a u16 count and the marker `CDCD`, then an offset table whose first entry is `4k + 8` and whose last is the total. Frames are split into 64, 32, 16 and 8 pixel squares, so a sprite made of several pieces looks taken apart when drawn in order. `tools/rare_sprite.py` parses them.

## Item odds

Nine rows (item types 0–8) of eight 32-bit weights, one column per race position. `weaponInit` picks the table:

| Table (USA) | Mode |
|---|---|
| `0x087164A8` | 0, single-player races |
| `0x08716388` | 2, Jiggy Challenge |
| `0x08716268` | 4, multiplayer races with computer racers |
| `0x08716148`, `0x08716028`, `0x08715F08` | 5, multiplayer races with 2, 3, 4 players and no computer racers |
| `0x08715DE8`, `0x08715CC8`, `0x08715BA8` | 6, dogfight with 2, 3, 4 players |

The column is `racer_item_level`: the place, and in mode 5 for everybody but the leader the place + (track nodes behind the leader) / 2, at most 7. Checked in the running USA game with `nonmatching/test/articles.py items`.

## Memory

| | USA | Prototype |
|---|---|---|
| Interrupt dispatcher | ROM `0x13C` → `0x03004FD0` | → `0x03004FEC` |
| Main IWRAM code | ROM `0x429FC` → `0x03000000` | ROM `0x409B4` |
| Race renderer A | ROM `0x46828` → `0x03003E2C` | ROM `0x447FC` → `0x03003E48` |
| Race renderer B | ROM `0x479B4` → same address | ROM `0x45988` → same address |
| `gGameSetup` | `0x02017478` | |
| `gRacerObjects` | `0x02001F0C` | |

## Front end resources

`gResTables` (USA `0x08B47604`) holds 11 offsets, counted from the word after the table. Each leads to a count, one offset per resource and the end offset.

| Type | Entries (USA) | |
|--:|--:|---|
| 0 | 166 | palettes |
| 1 | 189 | sprites |
| 2 | 38 | screen layouts |
| 3 | 39 | small map pieces |
| 4 | 45 | tilesets |
| 6 | 2 | 8 and 6 bytes, not read through |
| 8 | 2 | text, by language; the last is shared by all. Six entries in Europe and the prototype |
| 10 | 1 | the group picture, 240 × 160 with 256 colours (mode 4, palette 157; 154 in the prototype) |

A resource starts with a word: compression type in the low byte, unpacked size above it. `res_load_to` (`0x08021314`) picks the decompressor.

* **Tilesets** have 16 colours per tile.
* **Layouts** are a u16 count and blocks of 4 × 4 words: tile in bits 0–11, palette row in bits 12–15. Bit 15 of the count is a flag. Layout 18, the crowd at the end of a race, keeps its rows apart: after the blocks comes one byte for each word, with the row in the upper half.
* **Map pieces** are the grids of block numbers. Layers of a page with the same priority are drawn with the lower number in front.
* **Sprites**: the position of each piece is counted from the piece before it, not from the middle of the sprite.

`tools/assets.py extract <build>` turns all of these into files, see the [README](../README.md).

## Constants

* `0x08048694` sine, tangent and arcsine (257 or 258 u16 each), arctangent (513), then 16384 reciprocals of 32 bits.
* 32 **Rare ghosts**: run-length coded button presses, returned by `rare_ghost_get` (`0x0804221C`).
* Screen wipe shapes: a row count, then left and right edges for each line.
* Speed curves of the characters: 33 words each.
* A level object's settings follow its class; `INFO_SIZE` in `tools/find_data.py` has the sizes.

## Debug stub

All three tile-based builds have the same small ARM and Thumb program at `0xFE0000`–`0xFE3090`, close to the end of the ROM, and the September prototype has a second copy at `0xFFF000`. The game has no pointer to it *(static scan)*. mGBA places the interface of the AGBPrint debug library in the same area (`0xFE2FFE`), so it is probably that library's support code *(not proven)*.

## Tables with a name

Every table of constants the code reads has a name, size and description in the `# data` part of `config/usa/symbols.txt` (`# [16] s32[4], by class: ...`). Most were explained by reading the code that uses them, not by watching it run; `[likely]` marks doubtful ones. `tools/carry_tables.py` finds the same tables in Europe and the September prototype and notes where the contents differ.

Tables among the code: 128 note steps (`0x40000 * 2^((n - 4) / 12)`), envelope rates, a vibrato sine and 30 error messages of the audio engine at `0x283C`; 4-bit numbers mirrored for the Huffman decoder at `0x5E4`; OBJ sizes at `0xBDC`.

## Read by nothing, but explained

| Offset (USA) | Bytes | What it is |
|---|--:|---|
| `0x065DFC` | 16 | `gBackgroundBlendMasks`: s32 2, 4, 8, 16. The voxel prototype has the same table and reads it, to pick the background layers that fade; the later builds do not |
| `0x2882C0` | 16 | the first 8 of the 16 colours of `gLifeMeterGlowPalette`: black, one red, then blue as filler |
| `0x71A6EC` | 8 | `gAudioCounts`: 313 sound effects and 34 songs. `gSongTable` has 34 entries, and in `gSfxTable` the records change from sound effects to instruments at entry 313. The September prototype says 302 and 31, and both fit its tables too |

Europe has the same three, and so has the September prototype.

## Not explained yet

| Build | Offset | Bytes | What is there |
|---|---|--:|---|
| USA | `0x064710` | 12 | s32 4, 0, 0 |
| Europe | `0x064A48` | 12 | the same |
| September 2004 | `0x062594` | 16 | s32 1, 4, 1, 0 |
| Voxel | `0x0529F2` | 10 | u8 0, 1, 2, 4, 6, 8, 10, 12, 14, then 0; it lies between two tables by character, and there are nine characters |

Nothing points at them. The first three lie behind the tables of the link code. *Likely, not proven:* fixed settings of that code, 4 players and then recording and playback on or off. The prototype, which has a 1 where the others have a 0, is also the one that still records link games (`link_record_keys`); in USA and Europe those functions are empty, and playback is empty in all three.
