# Progress

*Written by `make progress`; do not edit.*

| Build | Rebuilt | Code decoded | Functions named | Data identified | **Understood overall** |
|---|---|---|---|---|---|
| **USA** | 100% ✔ | 97.1% | 72.3% (1003 / 1387) | 91.7% | `██████████████████░░` **91.4%** |
| **Europe** | 100% ✔ | 97.1% | 70.7% (980 / 1386) | 91.7% | `██████████████████░░` **91.4%** |
| **Prototype, Sep 29, 2004** | 100% ✔ | 97.0% | 66.3% (903 / 1360) | 91.0% | `██████████████████░░` **90.4%** |
| **Voxel prototype** | 100% ✔ | 68.7% | 13.5% (160 / 1180) | 19.5% | `███░░░░░░░░░░░░░░░░░` **19.4%** |

- **Rebuilt**: `make compare` gives a byte-identical ROM. This says nothing about how much is understood.
- **Code decoded**: bytes of the code areas that are real instructions or literal pools, not raw data.
- **Functions named**: functions with a meaningful name. Some names are carried over from Diddy Kong Pilot (2003) by similarity; `config/<build>/symbols.txt` says where each comes from.
- **Data identified**: bytes outside the code whose type and exact extent are known.
- **Understood overall**: code in named functions plus identified data, out of everything except padding.

## USA

16777216 bytes: 296596 code, 13367870 data, 3112750 padding.

| Data type | Pieces | Bytes | Of the data |
|---|--:|--:|--:|
| rsprite | 496 | 4233472 | 31.6% |
| sample | 396 | 4037662 | 30.2% |
| resource | 189 | 1110252 | 8.3% |
| grid | 67 | 871468 | 6.5% |
| blocks | 2 | 658848 | 4.9% |
| tiles8 | 27 | 389558 | 2.9% |
| track | 266 | 257057 | 1.9% |
| aipath | 50 | 179528 | 1.3% |
| edges | 84 | 159820 | 1.1% |
| tiles4 | 14 | 154044 | 1.1% |
| text | 5 | 53556 | 0.4% |
| hits | 21 | 46824 | 0.3% |
| pal | 179 | 33888 | 0.2% |
| objects | 21 | 28288 | 0.2% |
| table | 76 | 15248 | 0.1% |
| checkpoints | 43 | 14108 | 0.1% |
| points | 84 | 8856 | 0.0% |
| flyby | 42 | 8220 | 0.0% |
| classinfo | 1747 | 6988 | 0.0% |
| charinfo | 5 | 660 | 0.0% |
| *not identified* | | 1099525 | 8.2% |

## Europe

16777216 bytes: 297320 code, 13367146 data, 3112750 padding.

| Data type | Pieces | Bytes | Of the data |
|---|--:|--:|--:|
| rsprite | 496 | 4233472 | 31.6% |
| sample | 396 | 4037662 | 30.2% |
| resource | 189 | 1110252 | 8.3% |
| grid | 67 | 871468 | 6.5% |
| blocks | 2 | 658848 | 4.9% |
| tiles8 | 27 | 389558 | 2.9% |
| track | 266 | 257057 | 1.9% |
| aipath | 50 | 179528 | 1.3% |
| edges | 84 | 159820 | 1.1% |
| tiles4 | 14 | 154044 | 1.1% |
| text | 5 | 53556 | 0.4% |
| hits | 21 | 46824 | 0.3% |
| pal | 179 | 33888 | 0.2% |
| objects | 21 | 28288 | 0.2% |
| table | 76 | 15248 | 0.1% |
| checkpoints | 43 | 14108 | 0.1% |
| points | 84 | 8856 | 0.0% |
| flyby | 42 | 8220 | 0.0% |
| classinfo | 1747 | 6988 | 0.0% |
| charinfo | 5 | 660 | 0.0% |
| *not identified* | | 1098801 | 8.2% |

## Prototype, Sep 29, 2004

33423360 bytes: 288360 code, 12852481 data, 20282519 padding.

| Data type | Pieces | Bytes | Of the data |
|---|--:|--:|--:|
| rsprite | 433 | 4098288 | 31.8% |
| sample | 387 | 3665605 | 28.5% |
| resource | 177 | 1083176 | 8.4% |
| grid | 67 | 871468 | 6.7% |
| blocks | 2 | 664032 | 5.1% |
| tiles8 | 26 | 377396 | 2.9% |
| track | 246 | 229891 | 1.7% |
| aipath | 50 | 179528 | 1.3% |
| edges | 84 | 160236 | 1.2% |
| tiles4 | 14 | 153980 | 1.1% |
| text | 5 | 52467 | 0.4% |
| hits | 21 | 47420 | 0.3% |
| pal | 174 | 33728 | 0.2% |
| objects | 21 | 28304 | 0.2% |
| table | 70 | 14740 | 0.1% |
| checkpoints | 43 | 14108 | 0.1% |
| points | 84 | 8820 | 0.0% |
| flyby | 42 | 8220 | 0.0% |
| classinfo | 1748 | 6992 | 0.0% |
| charinfo | 5 | 660 | 0.0% |
| *not identified* | | 1153422 | 8.9% |

## Voxel prototype

15545696 bytes: 273512 code, 15267456 data, 4728 padding.

| Data type | Pieces | Bytes | Of the data |
|---|--:|--:|--:|
| resource | 180 | 1817996 | 11.9% |
| sample | 162 | 1062034 | 6.9% |
| resource_lz | 44 | 109880 | 0.7% |
| *not identified* | | 12277546 | 80.4% |
