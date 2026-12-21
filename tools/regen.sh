#!/bin/sh
# Regenerate generated/<version>/ (asm, data, linker script) from the ROM.
set -e
cd "$(dirname "$0")/.."
v="$1"
# one name must mean one address, or the linker picks one of them
dup=$(awk '/^0x/{print $2}' "config/$v/symbols.txt" "config/$v/ram_symbols.txt" | sort | uniq -d)
if [ -n "$dup" ]; then echo "config/$v: names used twice:" $dup >&2; exit 1; fi
mkdir -p "build/$v" "generated/$v"
python3 tools/analyze.py "baserom_$v.gba" "config/$v/rom.cfg" "build/$v/db.json"
rm -rf "generated/$v/asm" "generated/$v/data"
python3 tools/gen_asm.py "baserom_$v.gba" "build/$v/db.json" "config/$v/rom.cfg" "generated/$v"
