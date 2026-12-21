# Data formats

Addresses for USA / Europe / September 2004 prototype. The voxel prototype has its own formats and most of its data is not decoded yet. `tools/find_data.py` locates everything here and writes `config/<build>/data_map.txt`.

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

## Not decoded yet

USA: page layouts from `0x717C64` (about 267 KB), a relative-offset block at `0xC5A90C` (about 643 KB), and most of the voxel prototype's map data.
