# Banjo-Pilot disassembly

A matching disassembly of four builds of *Banjo-Pilot* (Rare, Game Boy Advance). Each one rebuilds byte for byte from the generated assembly.

## Progress

<!-- progress -->
| Build | Rebuilt | Code decoded | Functions named | Data identified | **Understood overall** |
|---|---|---|---|---|---|
| **USA** | 100% ✔ | 97.1% | 71.9% (998 / 1387) | 89.8% | `█████████████████░░░` **89.5%** |
| **Europe** | 100% ✔ | 97.1% | 70.4% (976 / 1386) | 89.8% | `█████████████████░░░` **89.5%** |
| **Prototype, Sep 29, 2004** | 100% ✔ | 97.0% | 66.1% (899 / 1360) | 89.2% | `█████████████████░░░` **88.6%** |
| **Voxel prototype** | 100% ✔ | 68.7% | 13.5% (160 / 1180) | 19.5% | `███░░░░░░░░░░░░░░░░░` **19.4%** |
<!-- /progress -->

"Rebuilt" and "understood" are different things: every build is reproduced exactly, but much of the voxel prototype is still unidentified data. [PROGRESS.md](PROGRESS.md) has the details and what each column means.

## Building

You need your own copies of the ROMs, Python 3 with `capstone` (and `numpy` and `pillow` for some tools), and `arm-none-eabi` binutils.

| Build | File name | SHA-1 |
|---|---|---|
| USA | `baserom_usa.gba` | `58551d404c46b14ce3611dbfb70848e05bec2dac` |
| Europe | `baserom_eur.gba` | `5203f49c3b372b49dcb5c23f0dcbbb8432336081` |
| Prototype, September 29, 2004 | `baserom_proto.gba` | `f6331989356a644225725bc251af477524385217` |
| Voxel prototype | `baserom_voxel.gba` | `51b7fe0af316f4c25e08b2c8348b579e86697e3f` |

```
make all                      # all four
make VERSION=usa compare      # one of them
```

The assembly is written to `generated/<build>/asm` from your ROM. ROMs, assembly and extracted assets are not part of this repository.

## Documentation

* [The four builds](docs/builds.md) and what changed between them
* [Banjo-Pilot and Diddy Kong Pilot (2003)](docs/dkp2003_comparison.md)
* [Unused content](docs/unused_content.md)
* [The voxel prototype](docs/voxel_prototype.md) and its debug menu
* [Front end, save data and framework](docs/frontend.md)
* [Data formats and memory map](docs/data_formats.md)
* [Wiki articles](wiki/README.md)

## Layout

| | |
|---|---|
| `config/<build>/` | symbols, RAM names, file splits, overlays, data map |
| `config/dkp2003/` | the same for *Diddy Kong Pilot* (2003), for comparison only |
| `tools/analyze.py`, `gen_asm.py` | find the code and write the assembly |
| `tools/find_data.py` | find graphics, courses, text and samples |
| `tools/match.py`, `propagate.py` | pair functions between builds and carry names over |
| `tools/match_dkp.py`, `compare_dkp.py` | compare with *Diddy Kong Pilot* |
| `tools/text.py` | decode the text in all languages |
| `tools/wiki.py` | write the course, character, cup and item articles |
| `tools/emu/` | [headless emulator](tools/emu/README.md) for tests |

Names marked `like DKP 2003` in the symbol files are matches by similarity, not certainties.
