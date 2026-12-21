#!/bin/sh
# Regenerate generated/<version>/ (asm, data, linker script) from the ROM.
set -e
cd "$(dirname "$0")/.."
v="$1"
mkdir -p "build/$v" "generated/$v"
python3 tools/analyze.py "baserom_$v.gba" "config/$v/rom.cfg" "build/$v/db.json"
rm -rf "generated/$v/asm" "generated/$v/data"
python3 tools/gen_asm.py "baserom_$v.gba" "build/$v/db.json" "config/$v/rom.cfg" "generated/$v"
