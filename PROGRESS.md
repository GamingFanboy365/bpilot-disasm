# Progress

*Written by `make progress`; do not edit.*

| Build | Rebuilt | Code decoded | Functions named | Data identified | **Understood overall** | **Written in C** |
|---|---|---|---|---|---|---|
| **USA** | 100% ✔ | 100.0% | 100.0% (1403 / 1403) | 99.9% | `███████████████████░` **99.9%** | **84.1%** (1258) |
| **Europe** | 100% ✔ | 100.0% | 100.0% (1403 / 1403) | 99.9% | `███████████████████░` **99.9%** | **84.1%** (1258) |
| **Prototype, Sep 29, 2004** | 100% ✔ | 100.0% | 100.0% (1366 / 1366) | 99.9% | `███████████████████░` **99.9%** | **83.6%** (1221) |
| **Voxel prototype** | 100% ✔ | 100.0% | 100.0% (1226 / 1226) | 99.9% | `███████████████████░` **99.9%** | **90.5%** (1088) |

- **Rebuilt**: `make compare` gives a byte-identical ROM. This says nothing about how much is understood.
- **Code decoded**: bytes of the code areas that are real instructions, literal pools or jump tables, not raw data; alignment is left out.
- **Functions named**: functions with a meaningful name. Some names are carried over from Diddy Kong Pilot (2003) by similarity; `config/<build>/symbols.txt` says where each comes from.
- **Data identified**: bytes outside the code whose type and exact extent are known.
- **Understood overall**: code in named functions plus identified data, out of everything except padding.
- **Written in C**: bytes of the code that come from `src/` and compile to exactly the bytes of the ROM (number of functions in brackets). Switch tables among the data and alignment are not counted. `make c` builds the ROM with them.

## USA

16777216 bytes: 290094 code, 13372640 data, 3114482 padding.

| Data type | Pieces | Bytes | Of the data |
|---|--:|--:|--:|
| rsprite | 500 | 4248128 | 31.7% |
| sample | 400 | 4085619 | 30.5% |
| res_resource | 189 | 1110252 | 8.3% |
| grid | 73 | 872308 | 6.5% |
| blocks | 2 | 658848 | 4.9% |
| res_tileset | 45 | 552884 | 4.1% |
| tiles8 | 29 | 417210 | 3.1% |
| track | 266 | 257057 | 1.9% |
| edges | 116 | 206956 | 1.5% |
| aipath | 58 | 179560 | 1.3% |
| tiles4 | 16 | 178048 | 1.3% |
| table | 111 | 101074 | 0.7% |
| pal | 266 | 64016 | 0.4% |
| text | 5 | 53556 | 0.4% |
| res_layout | 38 | 51600 | 0.3% |
| hits | 21 | 46824 | 0.3% |
| wipe | 11 | 40860 | 0.3% |
| soundinfo | 452 | 30736 | 0.2% |
| objects | 21 | 28288 | 0.2% |
| res_font | 1 | 27500 | 0.2% |
| ghostkeys | 32 | 19248 | 0.1% |
| classinfo | 1747 | 18096 | 0.1% |
| checkpoints | 58 | 18008 | 0.1% |
| constants | 283 | 17704 | 0.1% |
| res_pal | 134 | 16200 | 0.1% |
| points | 116 | 11288 | 0.0% |
| res_res3 | 39 | 10544 | 0.0% |
| tileanim | 1 | 10288 | 0.0% |
| flyby | 58 | 9916 | 0.0% |
| debugstub | 3 | 7758 | 0.0% |
| glyphs | 7 | 7168 | 0.0% |
| jumptable | 91 | 5436 | 0.0% |
| odds | 13 | 3744 | 0.0% |
| s32list | 18 | 2376 | 0.0% |
| keymap | 9 | 1152 | 0.0% |
| charinfo | 9 | 1116 | 0.0% |
| anim | 44 | 1060 | 0.0% |
| header | 1 | 188 | 0.0% |
| res_res6 | 2 | 14 | 0.0% |
| *not identified* | | 12 | 0.0% |

## Europe

16777216 bytes: 290818 code, 13371916 data, 3114482 padding.

| Data type | Pieces | Bytes | Of the data |
|---|--:|--:|--:|
| rsprite | 500 | 4248128 | 31.7% |
| sample | 400 | 4085619 | 30.5% |
| res_resource | 189 | 1110252 | 8.3% |
| grid | 73 | 872308 | 6.5% |
| blocks | 2 | 658848 | 4.9% |
| res_tileset | 45 | 552884 | 4.1% |
| tiles8 | 29 | 417210 | 3.1% |
| track | 266 | 257057 | 1.9% |
| edges | 116 | 206956 | 1.5% |
| aipath | 58 | 179560 | 1.3% |
| tiles4 | 16 | 178048 | 1.3% |
| table | 110 | 100114 | 0.7% |
| pal | 269 | 64112 | 0.4% |
| text | 5 | 53556 | 0.4% |
| res_layout | 38 | 51600 | 0.3% |
| hits | 21 | 46824 | 0.3% |
| wipe | 11 | 40860 | 0.3% |
| soundinfo | 452 | 30736 | 0.2% |
| objects | 21 | 28288 | 0.2% |
| res_font | 1 | 27500 | 0.2% |
| ghostkeys | 32 | 19248 | 0.1% |
| classinfo | 1747 | 18096 | 0.1% |
| checkpoints | 58 | 18008 | 0.1% |
| constants | 283 | 17704 | 0.1% |
| res_pal | 134 | 16200 | 0.1% |
| points | 116 | 11288 | 0.0% |
| res_res3 | 39 | 10544 | 0.0% |
| tileanim | 1 | 10288 | 0.0% |
| flyby | 58 | 9916 | 0.0% |
| debugstub | 3 | 7758 | 0.0% |
| glyphs | 7 | 7168 | 0.0% |
| jumptable | 98 | 5576 | 0.0% |
| odds | 13 | 3744 | 0.0% |
| s32list | 18 | 2376 | 0.0% |
| keymap | 9 | 1152 | 0.0% |
| charinfo | 9 | 1116 | 0.0% |
| anim | 44 | 1060 | 0.0% |
| header | 1 | 188 | 0.0% |
| res_res6 | 2 | 14 | 0.0% |
| *not identified* | | 12 | 0.0% |

## Prototype, Sep 29, 2004

33423360 bytes: 281884 code, 12857245 data, 20284231 padding.

| Data type | Pieces | Bytes | Of the data |
|---|--:|--:|--:|
| rsprite | 437 | 4112944 | 31.9% |
| sample | 391 | 3713562 | 28.8% |
| res_resource | 177 | 1083176 | 8.4% |
| grid | 76 | 872320 | 6.7% |
| blocks | 2 | 664032 | 5.1% |
| res_tileset | 45 | 550740 | 4.2% |
| tiles8 | 28 | 405048 | 3.1% |
| track | 246 | 229891 | 1.7% |
| edges | 116 | 207372 | 1.6% |
| aipath | 58 | 179560 | 1.3% |
| tiles4 | 16 | 177984 | 1.3% |
| table | 104 | 99871 | 0.7% |
| pal | 260 | 63824 | 0.4% |
| text | 5 | 52467 | 0.4% |
| res_layout | 38 | 50992 | 0.3% |
| log | 1 | 49395 | 0.3% |
| hits | 21 | 47420 | 0.3% |
| wipe | 13 | 40528 | 0.3% |
| res_font | 1 | 36151 | 0.2% |
| soundinfo | 440 | 29920 | 0.2% |
| objects | 21 | 28304 | 0.2% |
| ghostkeys | 32 | 19248 | 0.1% |
| classinfo | 1748 | 18104 | 0.1% |
| checkpoints | 58 | 18008 | 0.1% |
| constants | 258 | 17432 | 0.1% |
| res_pal | 131 | 16104 | 0.1% |
| points | 116 | 11252 | 0.0% |
| res_res3 | 39 | 10672 | 0.0% |
| tileanim | 1 | 10288 | 0.0% |
| flyby | 58 | 9916 | 0.0% |
| debugstub | 4 | 9854 | 0.0% |
| glyphs | 6 | 6272 | 0.0% |
| jumptable | 86 | 4996 | 0.0% |
| odds | 13 | 3744 | 0.0% |
| s32list | 18 | 2376 | 0.0% |
| keymap | 9 | 1152 | 0.0% |
| charinfo | 9 | 1116 | 0.0% |
| anim | 43 | 992 | 0.0% |
| header | 1 | 188 | 0.0% |
| res_res6 | 2 | 14 | 0.0% |
| *not identified* | | 16 | 0.0% |

## Voxel prototype

15545696 bytes: 197456 code, 15344931 data, 3309 padding.

| Data type | Pieces | Bytes | Of the data |
|---|--:|--:|--:|
| map_tiles | 35 | 10740544 | 69.9% |
| resource | 180 | 1817996 | 11.8% |
| sample | 165 | 1102202 | 7.1% |
| map_index | 35 | 577780 | 3.7% |
| mesh | 18 | 230704 | 1.5% |
| tiles | 21 | 189556 | 1.2% |
| resource_lz | 62 | 164808 | 1.0% |
| table | 320 | 144896 | 0.9% |
| panorama | 7 | 106652 | 0.6% |
| track | 104 | 103310 | 0.6% |
| resource_huff | 29 | 37408 | 0.2% |
| points | 34 | 31844 | 0.2% |
| pal | 169 | 25704 | 0.1% |
| constants | 224 | 25414 | 0.1% |
| blocks | 13 | 13028 | 0.0% |
| objects | 43 | 11404 | 0.0% |
| text | 2 | 10084 | 0.0% |
| bitmap | 1 | 7680 | 0.0% |
| grid | 14 | 1404 | 0.0% |
| string | 122 | 1249 | 0.0% |
| workspace | 4 | 720 | 0.0% |
| anim | 29 | 346 | 0.0% |
| header | 1 | 188 | 0.0% |
| *not identified* | | 10 | 0.0% |
