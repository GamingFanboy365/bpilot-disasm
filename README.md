# Banjo-Pilot disassembly

A matching disassembly of four builds of *Banjo-Pilot* (Rare, Game Boy Advance). Each one rebuilds byte for byte from the generated assembly.

## Progress

<!-- progress -->
| Build | Rebuilt | Code decoded | Functions named | Data identified | **Understood overall** | **Written in C** |
|---|---|---|---|---|---|---|
| **USA** | 100% ✔ | 100.0% | 100.0% (1403 / 1403) | 99.9% | `███████████████████░` **99.9%** | **95.3%** (1264) |
| **Europe** | 100% ✔ | 100.0% | 100.0% (1403 / 1403) | 99.9% | `███████████████████░` **99.9%** | **95.3%** (1264) |
| **Prototype, Sep 29, 2004** | 100% ✔ | 100.0% | 100.0% (1366 / 1366) | 99.9% | `███████████████████░` **99.9%** | **95.2%** (1227) |
| **Voxel prototype** | 100% ✔ | 100.0% | 100.0% (1226 / 1226) | 99.9% | `███████████████████░` **99.9%** | **90.6%** (1089) |
<!-- /progress -->

"Rebuilt" and "understood" are different things: every build is reproduced exactly. "Understood" means that functions have a name and data has a known type; it is not a rewrite in C, which has its own column. Names marked as similar or same place in `config/<build>/symbols.txt` are less certain. [PROGRESS.md](PROGRESS.md) has the details and what each column means.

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

To build the ROMs with the functions that are already written in C (see [Rewriting the game in C](docs/c_rewrite.md)):

```
sh tools/setup_compiler.sh    # once: builds the two compilers of the game, about a minute
make c                        # all four
make VERSION=usa C=1 compare  # one of them
```

The assembly is written to `generated/<build>/asm` from your ROM. ROMs, assembly and extracted assets are not part of this repository.

## Extracting and editing assets

```bash
make extract VERSION=usa
make mod VERSION=usa
```

The first writes the graphics, sounds, music, text and course data of a build to `assets/usa/`. The second puts the files you have edited since into a copy of your ROM, `bpilot_usa-mod.gba`. It works for all four builds (`usa`, `eur`, `proto`, `voxel`) and needs Python with numpy and Pillow.

| | |
|---|---|
| `.png` | sprites, tiles, the maps of the voxel prototype |
| `.pal` | palettes |
| `.wav` | sound samples |
| `.txt` | text, music, layouts, course data and other lists |
| `.bin` | data that is only unpacked |
| `previews/` | for looking and listening only: every course from above, front end screens, the music as MIDI with its instruments |

Keep to the colours a PNG already has; its colours come from a palette file. Files may grow, except the lists in `data/` and a few `.bin` files.

## Documentation

* [The four builds](docs/builds.md) and what changed between them
* [Banjo-Pilot and Diddy Kong Pilot (2003)](docs/dkp2003_comparison.md)
* [Unused content](docs/unused_content.md)
* [The voxel prototype](docs/voxel_prototype.md) and its debug menu
* [Front end, save data and framework](docs/frontend.md)
* [How the planes fly](docs/flight_model.md)
* [The champion fights](docs/boss_fights.md)
* [Drawing objects and finding collisions](docs/objects.md)
* [Data formats and memory map](docs/data_formats.md)
* [Rewriting the game in C](docs/c_rewrite.md)
* [Wiki articles](wiki/README.md)

## Layout

| | |
|---|---|
| `config/<build>/` | symbols, RAM names, file splits, overlays, data map |
| `config/dkp2003/` | the same for *Diddy Kong Pilot* (2003), for comparison only |
| `src/`, `include/` | the functions written in C so far |
| `tools/cbuild.py`, `setup_compiler.sh` | compile C with the game's compiler and compare it with the ROMs |
| `tools/analyze.py`, `gen_asm.py` | find the code and write the assembly |
| `tools/find_data.py`, `find_voxel.py` | find graphics, courses, text and samples; the second is for the voxel prototype and also draws its maps |
| `tools/match.py`, `propagate.py`, `carry_hints.py`, `carry_tables.py` | pair functions between builds and carry names, boundaries and tables over |
| `tools/match_dkp.py`, `compare_dkp.py` | compare with *Diddy Kong Pilot* |
| `tools/songs.py`, `sounds.py`, `sprites.py` | list songs, sound effects and sprites, and match them between builds |
| `tools/assets.py` | extract all assets and put edited ones back; uses `rare_sprite.py`, `music.py`, `text.py`, `hits.py` |
| `tools/text.py` | decode the text in all languages |
| `tools/wiki.py` | write the course, character, cup and item articles |
| `tools/emu/` | [headless emulator](tools/emu/README.md) for tests |

Names marked `like DKP 2003` in the symbol files are matches by similarity, not certainties.
