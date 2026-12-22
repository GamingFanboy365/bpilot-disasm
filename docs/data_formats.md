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

One block per language with a GBA BIOS style header: type 0x00 is stored (English), 0x10 is LZ77 (the others). A block is a list of records: a 32-bit flag (0x100 = speech shown in pages), then a NUL-terminated string padded to four bytes. Control codes such as `{04}` and `{05}` draw button symbols. `tools/text.py <build>` decodes all five languages.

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
| `0x08716268` | 4 |
| `0x08716148`, `0x08716028`, `0x08715F08` | 5, multiplayer races with 2, 3, 4 players |
| `0x08715DE8`, `0x08715CC8`, `0x08715BA8` | 6, dogfight with 2, 3, 4 players |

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
| 8 | 2 | text, by language |
| 10 | 1 | font |

A resource starts with a word: compression type in the low byte, unpacked size above it. `res_load_to` (`0x08021314`) picks the decompressor.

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

## Not explained yet

| Offset (USA) | Bytes | What is there |
|---|--:|---|
| `0x064710` | 12 | s32 4, 0, 0; no pointer, no reader found |
| `0x065DFC` | 16 | s32 2, 4, 8, 16 behind the four menu background palettes; no pointer |
| `0x2882C0` | 16 | between two sprites; as colours: one red, one black, six blue |
| `0x71A6EC` | 8 | s32 313, 34 in front of the songs. 34 is the number of songs (302 and 31 in the September prototype, which has 31) |

Europe has the same four. The September prototype has the last three, 1, 4, 1, 0 at `0x062594` instead of the first, and 8 more bytes at `0x28CDF8`. The voxel prototype has 10 bytes at `0x0529F2` (0, 1, 2, 4, 6, 8, 10, 12, 14, 0) that nothing reads.
