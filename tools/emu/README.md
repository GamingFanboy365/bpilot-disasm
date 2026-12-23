# Headless emulator

`bprun` runs a ROM in mGBA without a window and takes commands on standard input: press keys, save and load states, read and write memory, take screenshots, record the sound, log reads and record which code runs.

```
sudo apt-get install libmgba-dev libpng-dev
gcc -O2 -std=gnu11 -o build/emu/bprun tools/emu/bprun.c -lmgba -lpng -lm
```

```
build/emu/bprun baserom_usa.gba <<'EOF'
run 240
tap START
run 200
shot title.png
peek 0x02017478 4
EOF
```

All commands are listed at the top of `bprun.c`. Built against mGBA 0.10.2. Set `BP_SAV` to use a save file.

# Linked consoles

`bplink` runs two to four consoles with the same ROM on one link cable, in lockstep. The commands are at the top of `bplink.c`.

```
gcc -O2 -std=gnu11 -o build/emu/bplink tools/emu/bplink.c -lmgba -lpng -lm
```
