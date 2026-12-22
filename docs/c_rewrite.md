# Rewriting the game in C

The functions in `src/` compile to exactly the bytes of the ROM. `make c` builds all four ROMs with them in place of the assembly and checks the SHA-1. The *Written in C* column of the [README](../README.md) counts only functions that match.

## The compilers

| Build | Compiler | Flags |
|---|---|---|
| USA, Europe, September 2004 prototype | GCC 3.4 | `-O2 -mthumb -mthumb-interwork` |
| Voxel prototype | GCC 2.9 as in Nintendo's development kit (`agbcc`) | `-O2 -mthumb-interwork` |

So the compiler was changed between the voxel prototype and the September 2004 build. The same C often matches in both: `text_block_unload` gives 52 bytes with the one and 76 with the other, both identical to the ROMs.

How this was found: the same functions were compiled with GCC 2.9, 3.0.4, 3.1, 3.1.1, 3.2, 3.2.2, 3.2.3, 3.3.6, 3.4.0 and 3.4.6. GCC 3.0 to 3.3 get some functions right, but only 3.4 matches `unlock_flag_get`, `mem_free_checked` and `char_is_lower`. 3.4.0 and 3.4.6 have given the same code so far, so the exact 3.4 release is not known; `tools/setup_compiler.sh` builds 3.4.6.

The assembler of the time filled alignment inside a file with zeros. A `mov r8, r8` (`0x46C0`) before a function is the padding at the end of an object file, so it marks where one of the original source files ends.

## Working on a function

```
python3 tools/cbuild.py check usa                         # every function of src/
python3 tools/cbuild.py diff usa src/util.c rand_range    # C and ROM side by side
```

The function must have its name in `config/<version>/symbols.txt`, and every variable it uses one in `ram_symbols.txt` or `symbols.txt`. One source serves all builds; use `#ifdef VERSION_VOXEL` (or `_PROTO`, `_EUR`, `_USA`) where they differ.

Things that decide a match with GCC 3.4:

* **Types.** `u16`/`s16` parameters and variables cost shifts; if the ROM has none, the type is `s32` or `u32`. `ldrsh`/`ldrsb` mean a signed field.
* **Reloading.** The compiler keeps a field in a register. If the ROM loads it again without a call in between, it is `volatile`, or a store through another type lies between.
* **One symbol or two.** Neighbouring variables with a pool entry each are separate variables; one pool entry and an offset means one structure.
* **Order.** `lo + f()` and `f() + lo`, `a[i]` and `*p++`, and the order of the tests in `if` give different registers.
* **Early `return`** puts code in another place than `if`/`else`; so does `break`.
* Division by a constant power of two gives the `blt`/`adds` pattern for signed numbers only.
* Strings and constant tables stay at their address in the ROM: declare them `extern const`. A function that would bring its own data along is refused.

Functions that do not match yet stay out of `src/`; they are not counted.
