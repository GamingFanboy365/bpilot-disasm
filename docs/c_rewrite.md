# Rewriting the game in C

The functions in `src/` compile to exactly the bytes of the ROM. `make c` builds all four ROMs with them in place of the assembly and checks the SHA-1. The *Written in C* column of the [README](../README.md) counts only functions that match.

## The compilers

| Build | Compiler | Flags |
|---|---|---|
| USA, Europe, September 2004 prototype | GCC 3.4.0, built for Windows | `-O2 -mthumb -mthumb-interwork` |
| Voxel prototype | GCC 2.9 as in Nintendo's development kit (`agbcc`) | `-O2 -mthumb-interwork` |
| Nintendo's EEPROM library, every build | the same GCC 2.9 | `-O -mthumb-interwork`; voxel prototype also `-fprologue-bugfix` |
| `__muldi3` (USA, Europe, September 2004 prototype) | the same GCC 2.9 | `-O2 -mthumb-interwork` |

So the compiler was changed between the voxel prototype and the September 2004 build. The same C often matches in both: `text_block_unload` gives 52 bytes with the one and 76 with the other, both identical to the ROMs.

How this was found: the same functions were compiled with GCC 2.9, 3.0.4, 3.1, 3.1.1, 3.2, 3.2.2, 3.2.3, 3.3.6, 3.4.0 and 3.4.6. GCC 3.0 to 3.3 get some functions right, but only 3.4 matches `unlock_flag_get`, `mem_free_checked` and `char_is_lower`. 3.4.6 loses four functions that they match (`pal_bg_save`, `pal_bg_restore`, `rle16_init`, `shop_list_build`).

3.4.0 and 3.4.1 give the same code for nearly everything, and this project used 3.4.1 for a long time. Three functions tell them apart: `racer_pal_pulse_update`, `act_red_zinger` and, in the prototype, `init_comp_player` match with 3.4.0 only, and with it every function in `src/` for these builds matches. 3.4.1 changed how the compiler remembers a call result or a parameter that it has just stored on the stack. In 3.4.0 the next use loads it again into a fresh register; the load is removed later, but the registers after it have moved on by one. `tools/setup_compiler.sh` builds 3.4.0.

The compiler ran on Windows. GCC 3.4 sorts the operands of an addition with the C library's `qsort`, and libraries differ in what they do with equal elements: with the order of Microsoft's, `base[index]` on bytes gives `ldrb r3, [index, base]`, as in the ROMs; with that of Linux it gives `[base, index]`. The setup script therefore links `tools/cc1_qsort.c` into the compiler.

The assembler of the time filled alignment inside a file with zeros. A `mov r8, r8` (`0x46C0`) before a function is the padding at the end of an object file, so it marks where one of the original source files ends.


### ARM code

Most of the code that is copied to IWRAM is C as well, from the same GCC 3.4 with `-O2 -marm -mthumb-interwork`. Files named `src/iwram_*.c` are compiled that way. They define `IWRAM_CODE` and `MATH_CODE` as empty before the headers, because their calls to each other are near.

### Complete drafts

Every function that had a C draft matches by now. The tests that compared the drafts with the ROM are in [`nonmatching/`](../nonmatching/README.md).

### Searching for the last registers

`tools/permute.py` prepares a function for [decomp-permuter](https://github.com/simonlindholm/decomp-permuter), which tries small random changes and keeps those closer to the ROM. That program has its own licence (MIT) and is not part of this repository; the head of `permute.py` says where to put it. Take its results as a hint and write them as sensible C: a match that nobody would have written like that is worth little.

### Hand-written assembly

In the USA release 139 functions, 13,008 bytes or 4.5% of the code, have no C at all (the same in Europe). Nearly all of it was never C and stays assembly, so the share written in C cannot go much above 95%:

* the audio library, `0x08000E78`-`0x080027A0` and its ARM part: functions share literal pools, build return addresses with `mov r0, pc`, `adds r0, #7`, `mov lr, r0`, and start on 2-byte boundaries
* the maths at `0x03000000`-`0x03000748`: `cos_fx` runs on into `sin_fx`, `ram_divide` jumps with `add pc`
* `fixmul*`, `mul_hi`, `rng_below`, which switch to ARM and back inside one function
* `dma_channel_abort`, `hdma_slot_start`, `link_checksum`, `link_transfer_intr`, and the palette loops `pal_888_to_555`, `pal_555_to_888`, `pal_888_scale_to_555`, `pal_scale_rgb`, `pal_obj_find_arm`
* BIOS calls and libgcc, `0x08042414`-`0x080429FC`, apart from the EEPROM library (`src/lib_eeprom.c`) and `__muldi3` (`src/lib_muldi3.c`), which are C

* the start-up code and most of what lies below `0x08000E78`: the Huffman decoders (`huff_decode8`, `huff_decode16`, `huff_adaptive_*`), which save registers no compiler saves; `spr_build_oam_parts`, four copies of one loop with a table inside the code; `feobj_cull_list`; `rand`, `cos_lerp`, `cpu_prefetch_test`. The `huff_adaptive_*` routines also hand each other values in `r8`-`ip`, against the calling convention

`rng_core`, the random numbers, is a shift register of 33 bits. Its second word (`gRandSyncHigh`) holds the 33rd in bit 0; the bits above are older ones that it does not use.

`iwram_copy16`, `mem_copy32` and `iwram_fill16` (`0x03003CEC`-`0x03003E24`) were probably C functions around inline assembly.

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
* **Early `return`** puts code in another place than `if`/`else`; so do `break` and `continue`.
* **`switch`.** Its table lies in the read-only data; `cbuild.py` compares it too and puts it at its place. The order of the `case` blocks decides the order of the code. A `switch` on a small type extends it again, `if`/`else` does not.
* **Splitting an expression.** `n = X; n = (n + 7) >> 3;` differs from one expression, and `r = a - b; r *= c;` sets the operand order of `muls`.
* **Comparing.** Signedness decides `blo`/`blt` and the operand order; `sizeof` makes a comparison unsigned.
* `>> 1` and `/ 2` differ for signed numbers: division by a constant power of two rounds towards zero (`blt`/`adds`).
* **Tables.** The game often uses flat arrays, `[course * 2 + class]`, rather than two dimensions.
* **Return types of others.** Declaring a called function with or without a return value changes the order in which its arguments are loaded.
* `sin_fx`, `cos_fx`, `ram_divide` and `isqrt` are declared `__attribute__((long_call, const))`; without `const` the branches around them come out in another order (`player_hit`, `comp_hit`). `ram_atan2` is not `const`.
* `return a >= b;` gives `movs #0`, `cmp`, `movs #1`; an `if` with two returns does not.
* Variables declared inside each block instead of at the top of the function can decide everything (`win_draw_frame`).
* The order in which fields are stored matters; trying the orders by script works well (`piece_init`).
* The order of `case` labels in the source decides the order of the blocks; permuting them by script works well.
* A small getter such as `(flags >> bit) & 1` as a `static inline` function gives `lsrs`, `tst`.
* Search loops of the game often leave with `i = count` instead of `break` (`weaponAllocate`).
* `volatile` on a key variable swaps the operands of `tst`.
* A separate counter (`n = count; ... n++`) instead of `count + i` changes the register allocation of the whole function.
* The order of local arrays decides their places on the stack.
* GCC 2.9 (voxel): `x & (1 << n)` rather than `x >> n & 1`; `extern const` data stays in registers across calls; one `return` among `break`s stops the merging of the ends.
* The compiler notices when a function defined earlier in the same file only reads; repeated calls and the order of blocks then change. Declare such functions `pure` where they are external. `objtile_compact` matches only with `spr_res_is_shared` declared `pure`.
* `blo`/`bhs` in a `switch` means the value is an enum or unsigned.
* A `done` flag tested after the `switch` matches where an early `return` does not.
* `cc1 -da` writes a `.bbro` dump that explains the order of blocks.
* `if (A) f; else if (B) f;` puts the block out of line; `if (A || B) f;` keeps it in line. An explicit `continue` also moves code out of line.
* Stores repeated in both branches of an `if` are merged late and give other registers than one store behind it.
* `smull` into two registers that are not neighbours cannot come from a `long long` product of this compiler: the source had an inline assembly macro there. It is the only inline assembly allowed in `src/`.
* Fields with an enum type have their own alias set, which changes the order of loads and stores.
* `volatile` on a global decides which side of `a |= b` is loaded first.
* Two tests of neighbouring bytes become one halfword compare.
* A local pointer to a global structure changes the choice of registers (`react_player_boss`).
* `S * 2 + a * 2`, `S + S + a * 2` and `step = S * 2; step += a * 2` all compile differently, as do `x = a; x -= b + c` and `x = a - (b + c)`.
* A macro used twice that shares a local of the function gives other registers and stack slots than an inline function called twice (`act_player`).
* An empty `case 7: break;` drops out of the jump table; a case that calls an empty static inline keeps its entry.
* Two `volatile` accesses never swap. If the ROM has them in the other order, one is not volatile.
* Calls of functions declared `const` let the addresses of globals be loaded again at each use, so one declaration can decide a whole function: `ram_atan2` is `const` for some files and not for others.
* `if (a != 0) X; else if (b) Y; else X;` differs from `if (a == 0 && b) Y; else X;`.
* Whether one access goes through the global (`gBossAi.x`) or through a pointer can decide the registers of a whole large function (`act_comp_boss`).
* `(a << 1) + (b << 1)` stays as it is, `a * 2 + b * 2` becomes `(a + b) * 2`.
* A variable updated in place keeps one register across blocks, two variables do not. A temporary inside a block is allocated apart from one of the whole function.
* Block layout follows GCC's guesses: a `continue` counts as 56% taken, a pointer comparison 81%, `x > 0` 79%.
* `switch` instead of `if ... else if` stops a spilled value from being carried into the cases.
* A constant mask built in two steps (`m = A | B; m |= C;`) leaves nothing in the code but lengthens the life of other variables, which can swap two registers (`game_process` in the prototype).
* Two `case` labels with the same body written out twice change the order of the blocks, though the compiler merges them (`react_comp_player`).
* A pointer parameter compared with 0 is guessed to be set, an `s32` is not (`anim_get`).
* Reading a table entry each time instead of through a local pointer changes the registers (`playerInit`).
* `a->field = expression` works out the address of the field first, a variable in between does not (`init_comp_player`).
* A call counts as unlikely and its block is moved away, except when GCC knows the function only reads: it finds that out itself for functions compiled earlier in the same file. `__attribute__((pure))` on the declaration has the same effect.
* Loads and stores are moved out of loops by type: `*gOamNext++` only matches when `gOamNext` is declared `u32 *`, not through a cast (`spr_draw_all`).
* The address of an object held in an integer avoids the guess that a pointer is set, and with it changes the order of the blocks (`player_track_edges`, `spr_draw_plain`).
* The order of a jump table's blocks in memory does not show the order of the cases in the source. The voxel build's compiler keeps the source order, so its version of a function does (`speech_update`). The registers do: the compiler hands out the scratch registers in turn, in source order, so each case starts with the register after the last one of the case before it. In `speech_update` this gave the order of the cases on `speech->text`: 0x98, 0xB4, 0xCB, 0x9E, 0xAA, 0xD0, 0xD3, 0xD9, 0x100, 0xEF, 0x107. A few neighbours can be swapped without a change, so it is likely and not certain.
* A wrong order of cases or branches can look like something else. With the cases of `speech_update` in the wrong order, a single `return` at the end came closer to the ROM; with the right order the plain `return 1` in the middle and `return 0` at the end is closer.
* Which branch of an `if` comes first in the source matters even when the blocks end up in the same place. In the shop of `speech_update`, `if (shopWait == 0) { ... } else shopWait--;` instead of the other way round took the differing lines from 402 to 119, and asking for `sold` first took them from 119 to 52.
* A function declared `const` can be merged across a store, one declared `pure` cannot: `speech_get` is `const` for its callers in `speech_update`.
* `*(&item.flags) |= 0x40`, as a macro may write it, builds the address in one step less than `item.flags |= 0x40` and is scheduled differently.
* A variable that has no value on some path counts as live from the start of the function, and one that lives longer loses its register first.
* A value of a struct that is changed twice in a row (`racer->shakeRoll -= racer->shakeRoll >> 3;`, two times) needs no local copy: the compiler keeps it in a register by itself, and the order is closer to the ROM without the copy.
* Counting the differing lines hides progress in a long function, because one other register changes hundreds of them. Comparing the instructions without the names of the registers shows where the structure differs.
* Better still is a comparison of basic blocks without their order, because one block that moves shifts everything after it. The blocks of the ROM that have no partner in the draft show what to look for: a value loaded in each branch, or stored in each branch, is an `if` with two statements and not a `?:` or a common statement after it (`planeControl`, the step of the turn rate and the end of the booster's roll).
* `(a << 1) + (b << 1)` and `(a + b) * 2` give different code. The game nearly always has the first: position + speed twice + acceleration twice.
* Compare the order of the blocks too. Find each block of the ROM in the draft, by its instructions without registers, and list the positions: the blocks that break the rising sequence are the ones to work on. For `planeControl` this led from 1671 differing lines to 1473. What moves blocks are early `return`s, the two arms of an `if`, `goto`, and the order of two assignments in an arm. The order of the `case`s of a switch hardly matters.
* A limit that is written out can compile differently from the same number passed to an inline function. The ROM ends a loop with a test against `0xFFFF`, which only `next >= 0x10000` in the place itself gave, not a helper with the limit as its argument (`planePlayer`).
* The order of a subtraction and a multiplication next to each other need not come from the C: once both want the same register, only one order is left.
* A store of a value that the memory already holds is only deleted after registers are given out. It leaves no code but still decides them: `player_boss_advance` matches with `speed += accel * 2`, where `accel` is 0.
* An enum is another type than `s32` for the question whether two memory accesses can meet, so its load may move over stores of `s32`. If one load comes too late, try an enum for that field (`Scroll.moveMode` in `scroll_update`).
* An address that has just been loaded stays in its register on the path that falls through; behind a label it is loaded again. If the ROM uses it further and the draft loads it, swap the two arms (`>= 0` first, `scroll_update`).
* The registers for such short loads are handed out in turn, so one difference shifts all later ones. Correct the first line that differs, then look again.
* `x * 2 + y * 2` is folded to `(x + y) * 2`, `(x << 1) + (y << 1)` is not (`racer_pal_pulse_update`).
* A called function declared `const` changes the guess about branches and with it the order of blocks.
* The order of stack slots of addresses kept across a function can depend on nothing but the number of its instructions, because that is the size of a hash table in the compiler. In `act_red_zinger` the slots of the ROM fit a function with a few more instructions than the draft, or two fewer.
* **The functions in front of a function in its file can decide its registers.** The addresses of a file are kept behind labels with one running number, and one pass of GCC 3.4 sorts by the name of the label, so the step from ..9 to ..0 swaps two registers. That was all that kept `charsel_update` of the prototype from matching: with the screens that stand before it in the ROM in the same file (`src/fe_big_pages.c`) it matches. Most functions do not react to it.
* The first and the last short-lived register of each `case` show which `case` came before it, because these registers are handed out in turn.
* agbcc: an address inside a known structure that is loaded on its own can still be a field. The voxel prototype's `gLocalPlayer` is `gGameMode.myLinkId`; that settled the loop of `players_create`.
* agbcc: a value that is loaded and not used, followed by a constant, can be an `if` whose two arms are the same (`players_create`: the option to turn the controls round has no effect there).
* agbcc: a parameter that is used again for something else can be right (`x` as the shift in `glyph_blit`), and `dst = base; dst += tile * 32;` gives other registers than the sum in one line (`text_create`).
* An inline function that returns a flag or takes many arguments leaves copies of them. Where the ROM has none, the source had a macro or the code itself (the ring of particles in `planePlayer`, the trail of a boost in `planeControl`).
* If a single instruction needs one more scratch register, that register joins the rotation everywhere and thousands of registers differ. Look for that instruction before judging a change by its lines.
* `(a <= 0 && b >= 0) || (a >= 0 && b <= 0)` and its mirror image compile differently; the first comparison of the ROM shows which half came first.
* The two differences of a dot product in variables of their own, used again for the next one, give `subs` and `muls` in the same register; written inside the product they cost a copy (`planeControl`, crossing the last line of the autopilot).
* Copies made by the compiler lie in the lowest stack slots, variables of the source higher.
* A loop whose body always leaves can still be recognised: the body stands before the test, and an address used in both is kept in a register of its own. It needs a test that the compiler cannot copy to the front, such as an inline function. The place in `speech_update` where the box closes and the shop opens looks like that. Written as a loop, its block comes out as in the ROM, but other lines then differ, so the draft still has an `if`.
* Constants put in front of a function to try the numbers of its labels can mislead. Repeat the test behind the file that really stands before it: for `speech_update` of the prototype that reversed the order of the candidates.
* **Look for a sister function that matches.** `boss_fall` of `act_player_boss` had about 50 wordings of its condition tried without success; the other plane of the same fights (`src/act_comp_boss.c`) has the same function, and written like that it took 827 differing lines to 204.
* Two variables that are never needed at the same time can be one in the source, and one can be two. Joining or splitting them changes registers in the whole function; trying all pairs by script pays off (`act_comp_player`: two branches sharing `angle` and `newAngle` moved 60 lines).
* Blocks that run equally often are placed in the order of a queue, so one pair of arms the wrong way round moves blocks elsewhere. Judge a swap by its own place, not only by the total.
* A comparison with 0 seems to give no guess about a branch, `== 1` does.
* A parameter copied before a test shows that the test stands inside the inline function.
* Begin with the build that has less code. The prototype has no `boss_fall`.
* `a = b = c = 0` stores from right to left and shares one register for the zero.
* A field that is written before an `if` and again in one arm is stored only in the other arm. The place of a store in the ROM is therefore not always its place in the source.
* A local variable for a sum turns the operands of `cmp` round, and `x <= 1` in place of `x > 1` moves the arms (`planePlayer`).
* The parameters of an inline function count as instructions in the early passes. Macro or inline function can therefore change the order of stack slots (see the hash table above) even where the code is the same.
* A call of a function that is not declared `const`, in the first block of an arm, makes the compiler take that arm for less likely. If the blocks of the ROM fit only without that guess, look for a missing `const` (`ram_atan2` in `camera_chase`).
* A flag tested after a chain of `if`s leaves no code, because the jumps are led past the test, but it stops the compiler from keeping an address in a register before that (`used` in `init_start_pos`; a `goto` did not do it). An inline function with several `return`s does the same, and `return a && b;` is not the same as `if (!a) return 0; if (!b) return 0; return 1;`.
* Two different fields of one structure never meet for the compiler, so a load can move above a store. If the ROM keeps the order, the source went through another type, such as a vector (`camera_chase`).
* A temporary value more or less can throw other values out of `r8` and `sl`: what counts is how often a value is used, divided by how long it lives.
* Four things were wrong at once in `camera_chase`, and each alone made the count worse. When the structure of the ROM is certain, keep it although more lines differ.
* If the scratch registers are off by one and no instruction explains it, the compiler may be the wrong release. The clue was a difference of 2 lines in one build that no wording removed. Compare releases on the functions that do *not* match.
* `obj->speedX` and the same field read through a vector give a different order of instructions, and the two sides of one assignment can use different forms (`act_red_zinger`).
* Stack slots of values that find no register are numbered in the order the values are made, so the frame of the ROM shows the order of declarations and temporaries (`obj_draw_all`).
* Stores that are equally urgent keep the order of the source. That shows whether a matrix was filled by row or by column.
* `lsl 16`, `lsr 16` some way behind a sum means a wide variable for the sum and a `u16` one for the result. `ldrsh` and `ldrh` of the same field mean a signed local and a `(u16)` copy of it.
* The compiler keeps `count * 8` in a variable of its own only if that saves enough: every separate `count * 8` in the loop counts for it, every `count++` against it.
* Blocks that run equally often come out of a heap, and their order depends on every block handled before them. If all registers are right and two such blocks are swapped, the cause can be somewhere else in the function: often two arms that repeat a statement which the source has once behind them (`planePlayer`: the picture of the particles in one function decided the order of blocks in another).
* The pairs that are swapped differ between USA and the prototype. A wording that puts both right is very likely the original one.
* Scratch registers are handed out in the order of the source, even where blocks were moved later. So they show which arm was written first.
* Instructions that the compiler removes later still count for the size of the hash table mentioned above. The return type of a small inline function can show nowhere else: `bit_get` returns `u16`, and only with that the stack slots of `act_player_boss` are right. If all builds lack the same number of instructions, suspect a shared inline function. `bit_get(x, n)` and `x & FLAG` can give the same code and count differently.
* A second pointer to the same global at the top of a function decides which register keeps the address (`ai` in `boss_follow_path`).
* A constant that the ROM loads twice within a few instructions means that the compiler started a new block of code in between.
* A result in a new register, where the compiler would reuse the operand's, points to a variable shared by several branches.
* **Arrays and single fields are different for the scheduler.** GCC 3.4.0 does not see that two elements of an array inside a structure are independent, and keeps their order. If the ROM changes the order of two such accesses, they are single fields (`bankSwings` and the nine `wobble...` fields of `struct Racer`).
* `a = b = field = 0` makes `a` and `b` copies of the zero that was stored (`adds r6, r5, #0`). Separate statements give a new `movs`.
* A comparison puts a plain variable second. `cmp variable, field` in the ROM means that both sides were variables, or neither.
* The total can jump by hundreds of lines when two stack slots swap. Count the lines of the passage being worked on, and compare the draft at its place in the ROM's file.
* The number of constants (`.LC0`, `.LC1` ...) in front of a function can change its code a lot. One form of `speech_update` for the prototype differs in 133 lines with none, 42 with 10 and 18 with 12. So a wording is only ruled out when it was tried behind the functions that stand before it in the ROM.
* A product or a difference takes over the register of its operand only if its variable lives in a single block. Where the ROM does not do that, the variable is used for something else in the function too (the loop over the rivals in `act_comp_player`).
* `a * b` against `b * a` can change registers far away, because the compiler prefers the register of the first operand.
* A wording that lowers the count but tests the other way round than the ROM is wrong. `act_comp_player` could be brought from 52 to 28 lines that way, and the real causes were elsewhere.
* An `if`/`else` around an inline state function can itself belong in an inline function that returns the same result code. In `speech_update` that put the order of the blocks and the scratch registers of the next case right (the page of Cheato).
* `x >= 0 ? x : -x` becomes the compiler's own absolute value, `x < 0 ? -x : x` a branch, and `if (x < 0) x = -x;` in ARM code `cmp`, `rsblt` on one register. All three are in `obj_draw_all`.
* A form that the ROM proves can score worse until the rest is right. The camera matrix of `obj_draw_all` is filled column by column in the ROM; that order looked wrong until the three coordinates were loaded first.
* **Look at Diddy Kong Pilot 2003.** It has older versions of many functions, less inlined: the turning, banking, stunts, boosts and autopilot of `planeControl` are functions of their own there. They show which values are fields and which are locals, and the order of the statements, though not everything stayed the same.
* One value in three registers can come from `field += x`, with every later read from the field and no local variable at all. In `planeControl` the roll and the stunt of a booster had to be changed together; each alone made the count worse.
* **If all blocks agree and only their order differs, the source is almost right, and the place that is wrong can be calculated.** Rebuild the order that the compiler's block pass gives, add one more entry at each block in turn and compare with the ROM. For `planeControl` USA and the prototype named the same place, two statements in the trail of a boost, and swapping them removed the last 313 lines.
* **Compare where the jumps go, too.** A comparison that hides the targets of branches hides a missing `else`. In `act_comp_player` one stood behind the use of an item; naming each target by the first instructions there showed it at once.
* Code that stands in both arms is merged after the registers are chosen, so the ROM shows it once, but the registers after it have moved on. The end of the rubber band in `act_comp_player` is written twice (`comp_apply_handicap`), as in Diddy Kong Pilot 2003.
* Only the number of instructions in the early passes is fixed by the ROM, not which flag test is written as `bit_get` and which as `&`. In `act_comp_player` that choice is a guess.
* A match does not prove a wording either. `speech_update` first matched in USA and Europe with a `while (1)` and a strange `for`, and the same form was far off in the prototype. One source now matches in all three builds, with an ordinary `for`, but its page for Cheato still has a loop whose test is a guess: nothing sets `again`.
* If two stores of the same constant stand in the other order, suspect the type of a field. An enum is another type than `s32` for the compiler, so a later load through an `s32` pointer does not wait for that store (`Fe.soundCue`).
* A block that ends in `break` inside `do { } while (x)` can be moved in front of the loop. Registers that fit "this block first" point to such a loop, even if the ROM has no jump back.
* If a function depends on the number of constants in front of it, count those of the functions before it in the ROM. `speech_update` of the prototype needs 12 or 13; `state_00_title_menu` has 12, so the two share a file here. Whether they did at Rare is not known.
* `while (1)` with a `break` at its end leaves traces in the code, `do {} while (0)` does not. The end of a loop in front of a label keeps the compiler from following a jump there, so the address of a global can stay in its register.
* If a value is in another register than in the ROM, look which variable had that register before and is no longer needed: the source may use it again. In `obj_draw_all` the sine and cosine of the pitch are used again for the side a body shows; that alone took 245 differing lines to 196.
* `a = b = x;` in front of two `if`s can put the registers of a whole loop right (the sort in `obj_draw_all`).
* The compiler merges the same calculation in both arms and behind them into one, and that can cost an induction variable. A variable that is set at the end of each arm and used behind them avoids it. In `obj_draw_all` that is `offset = count * 8`. The bytes prove that something like it was there, not that it was written this way.
* `offset + (u32)oam` and `(u32)oam + offset` give another order of operands in the ROM.
* If nothing but the numbers of the stack slots differs, the source has a few instructions too many or too few. In `obj_draw_all` a variable for the third halfword had to go.
* A better total does not prove a wording. `& 3` in place of `% 4` made `planeControl` closer by the number of lines, but the ROM has the signed division in that place. Look at the place itself.
* A `switch` on an unsigned value is compared with `bhi`/`blo`, on a signed one with `bgt`/`blt`: the shop's result in `speech_update` is unsigned.
* agbcc: a variable that is set, used up and set again (`d = a; d = sqrt_abs(d << 8);`) keeps its own register instead of sharing its input's. If everything matches but the numbers of the stack slots, a few instructions that vanish later are missing, for example an `s16` where the draft has `s32` (`player_update` of the voxel build).
* A flag tested with `== 1` is guessed to be less likely than a plain test of the flag, which changes the order of the blocks. Variables that several branches use are declared once for the whole function: copies in inlined helpers each get stack slots of their own (`act_comp_player`).
* That guess reaches far. In `act_comp_player` the `== 1` of a single test took the differing lines from 3514 to 2752 without changing an instruction by itself. Listing the form of every flag test in the ROM (shift and sign, `tst` with a mask, compared with 1) next to those of the draft shows which wordings are possible at all. Rare's code is shared by three builds, so a change that helps one and spoils another is suspect (`act_player_boss`).
* Swapping the two arms of an `if` also moves blocks. In `act_player_boss` the fall after a hit, with the late part (`fallTimer >= 80`) first, took 2548 lines to 1289.
* **`goto` changes what the compiler guesses.** GCC 3.4 takes a block with a `goto` in it for unlikely (70 %) and puts it out of line. In `obj_check_hits` a value was kept in a register *and* the code behind the test stood out of line, which no `if` gives; a `goto` to the end of the loop body gives both, and took the differing instructions from 30 to 13.
* A variable that is used again for something else can hold a copy of another one. In `planePlayer` the throttle works on `next = speed`; with that the registers and stack slots are those of the ROM. A copy that is used for nothing else is removed by the compiler and changes nothing. (A false start value, `speed = 0`, puts `speed` on the stack too but leaves other instructions than the ROM.)
* Which variable gets which register follows from its uses, how often they run, and how long it lives. A compiler built with a line that prints these numbers shows at once why a register is lost.
* The order of the declarations breaks ties between variables that are used about equally often. In `obj_check_hits` the plain `if (a || b)` for a boost was right all along, but it looked worse until `impulse` was declared before `impulseB`. A wording that makes things worse alone can be right together with another.
* A helper that returns `x && y` can cost registers: the compiler knows the result is 0 on one side and uses it again for the `0` of the caller, so a compared value is counted five times instead of three.
* If two copies of an inline function use the same registers for the same values, the variables probably belong to the caller and are shared. In `obj_check_hits` the six limits of the second box are declared once for both loops and passed to the test; thousands of wordings of the test itself had not helped.
* A 1 that is set after some loads and before a test is a flag set at the end of an `if` block. A later `= 1` uses its register again.
* An array of two values (`s32 saved[2]`) stays in registers, and the two get neighbouring ones early. Two separate variables do not (`pal_rotate`).
* Folding constants shows how a call was written. `player_boss_advance` multiplied `speed * 2 * 1480` in one step until the doubled speed was passed to the inline function as an argument; then all instructions were right at once.
* Count the instructions without looking at the registers, the addresses of constants and the targets of branches. Then one swapped register no longer hides that two passages are the same, and it shows where the code really differs. In `obj_check_hits` and `init_start_pos` this led to real differences between the versions.
* A macro that takes the address of a struct (`(&s->a[0])->field`) makes all its fields share one base register. Where the ROM works out the address of each field, the source named the field directly (`s->a[0].field`).
* `cmp` with 0 followed by an unsigned branch is a range test with both ends in the source, `x >= 0 && x <= n`.
* A parameter that is used again for another value shares its register (`c` in `text_sprite_create_custom`). The first of several spilled variables declared gets the highest stack slot. A `case` with only `break` vanishes, one with a dead assignment stays (`text_icons_update`).
* Blocks of ARM code that are copied to RAM are measured by labels at their ends. Where such an address already has a name, the second one is in `config/<version>/aliases.txt`.
* agbcc: a variable whose address is taken, for example by an inline helper, is left out of the common subexpression pass (`sfx3d_update` of the voxel build). Signed `n / 4` of a value known to be positive gives a copy and a shift, unsigned or `>> 2` only the shift.
* GCC orders blocks by guessed probability: `x > 0` counts as likely, `x != 0` gives no guess. Code that the ROM keeps behind the end of a function is a clue to how the condition was written. An enum field is not reloaded after a store through an `s32` (`feobj_create`).
* Stack slots are handed out downwards as values are created, so they show the order of the declarations and which values never had a name.
* Values used in only one block get their registers first. If they take `fp` or `r8` there, a variable that lives through the whole function goes to the stack (`racer` in `planeControl`). Of two variables with the same priority, the one declared first gets the lower register.
* In ARM code, registers and stack slots follow the declaration order of the variables when nothing else decides.
* A store that is kept although a later one overwrites it means `volatile`.
* `width * row` and `row * width` give different operand orders.
* A store through a `u8 *` makes the compiler load global pointers again, which shows the order of the statements.
* The compiler removes calls to an empty function of the same file, so if the ROM calls one, it was in another file.
* `sprintf` is the game's own and returns nothing: declare it `extern void sprintf(char *dst, const char *fmt, ...);`. The compiler warns about it; that is fine.
* A constant in the ROM that is loaded again after a call must be declared without `const`.
* Strings and constant tables stay at their address in the ROM: declare them `extern`. A function that would bring its own data along (apart from switch tables) is refused.

Functions that do not match yet stay out of `src/`; they are not counted.

## Mistakes in the game

Seen while reading the code; none of them was looked for on the screen.

* `palobj_blend_finish` copies the final palette to `slot * 8` instead of `slot * 16`.
* `link_xfer_update` copies the larger of 4 and the remaining bytes, not the smaller, so it can read past the end of a word.
* `stats_name_text` allocates 4 bytes and writes a fifth.
* `name_entry_default` tests the three letters for 0, -1 and -1; three times -1 was probably meant.
* `save_erase`, which nothing calls, passes the address of the buffer pointer instead of the buffer.
* `wipe_hold_update_to` loads a scale in its case 2 and never uses it.
* `text_icon_place` never counts up the slot it looks at, so with more than four icons it writes past the end of the array.
* `sfx_request_insert` writes through a null pointer when a request goes to the front of the list. The address is in the BIOS, so the write is lost and nothing happens.
* `init_comp_player` has no speed table for game modes 1, 3 and above 4, and reads the factor from address 0. Whether computer racers appear in such a mode was not checked.
* `fe_time_sprite` with kind 1 (the lap record) makes a text sprite from the empty buffer and then overwrites its number, so that sprite is never freed there.
* `race_draw_view_b` starts the second ground layer at one line but computes its distance and position for another.
* `gamesfx_update` gives the end callback of a request that timed out the argument of the last voice instead of the request's own.
* `obj_draw_all` skips a part of an enlarged sprite that lies above the screen without going on to the next part, so the rest of that sprite is lost too.
* `obj_check_hits` collects contacts in an array of ten without checking its end.
* In a boss fight `act_tnt_barrel` tests the barrel's own state for the flags that protect a racer, where the other modes test the racer's.
* `act_comp_player` (`0x0800ED56`) fades one of the wobble offsets with `>> 30` where the others use `>> 3`, so that one hardly fades.
* `act_player_boss`: at the end of the fall after a hit the plane is moved by `obj->y - low`, away from the lower limit instead of back to it. This looks like a swapped sign.
* `feobj_cull_list` jumps to its callback through a register that has been overwritten with a value of the object. It would crash; the pointer to the routine is dropped after it is copied to RAM, so it is probably never called.
* `charsel_update` tests the address of an array where one of its entries was meant, so the test is always true.
* `bg_open` works out the extra screen block of a wide layer but never stores it, and the fast path of `bg_stream_rows` writes 31 of 32 columns.
* European release: the players' labels in the results of a link race (`results_rows_create`) are always the English ones, though the race start (`fe_big_race.c`) picks them by language.
* `text_sprite_create_custom` asks `char_is_upper` about the number of the letter's tile instead of the letter, to choose the height of an accent.
* `heap_alloc` clears the flag `MEM_SPLIT` before it tests it, so the test never succeeds.
* Prototype of September 2004: `objtile_compact` copies the picture of a sprite back to its old place in video memory after it has given the sprite a new one. The release copies it to the new place.
* Prototype of September 2004: Cheato's Rare times (`speech_update`) come with the race record names and the lap record names the wrong way round.
