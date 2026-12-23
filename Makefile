# Banjo-Pilot disassembly: one source tree of tools and names, four builds.
#   make VERSION=usa|eur|proto|voxel compare     rebuild one ROM and check it
#   make all                                     all four
#   make c                                       all four, with the functions of src/ compiled
#                                                from C (first: sh tools/setup_compiler.sh)
VERSION  ?= usa
VERSIONS := usa eur proto voxel

# C=1: use the C of src/ where it matches
C        ?=
OUT      := $(VERSION)$(if $(C),-c)
GEN      := generated/$(OUT)
ROM      := bpilot_$(OUT).gba
BASEROM  := baserom_$(VERSION).gba
ELF      := build/$(OUT)/bpilot.elf
CSRC     := $(if $(C),src include $(wildcard src/*.c include/*.h) tools/cbuild.py)

PREFIX   ?= arm-none-eabi-
AS       := $(PREFIX)as
LD       := $(PREFIX)ld
OBJCOPY  := $(PREFIX)objcopy

ifneq ($(filter compare $(ROM),$(or $(MAKECMDGOALS),none)),)
include $(GEN)/objects.mk
endif

.PHONY: all c compare regen progress extract mod docs clean $(VERSIONS) $(addsuffix -c,$(VERSIONS))
.DEFAULT_GOAL := all

all: $(VERSIONS)
$(VERSIONS):
	@$(MAKE) --no-print-directory VERSION=$@ compare

CBUILDS  := $(addsuffix -c,$(VERSIONS))
c: $(CBUILDS)
$(CBUILDS): %-c:
	@$(MAKE) --no-print-directory VERSION=$* C=1 compare

# The assembly is a translation of the game, so it is generated from your own
# ROM and never committed.
$(GEN)/objects.mk $(GEN)/ld_script.ld &: $(BASEROM) config/$(VERSION)/rom.cfg config/$(VERSION)/symbols.txt \
		config/$(VERSION)/ram_symbols.txt config/$(VERSION)/files.txt tools/analyze.py tools/gen_asm.py $(CSRC)
	sh tools/regen.sh $(VERSION) $(if $(C),c)

$(BASEROM):
	@echo "$(BASEROM) is missing: see README.md for the ROM it must be"; exit 1

regen:
	sh tools/regen.sh $(VERSION)

compare: $(ROM)
	@sed 's/ [^ ]*$$/ $(ROM)/' config/$(VERSION)/rom.sha1 | sha1sum -c

$(ROM): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(ELF): $(OBJS) $(GEN)/ld_script.ld
	$(LD) -T $(GEN)/ld_script.ld -Map build/$(OUT)/bpilot.map --no-warn-rwx-segments -o $@ $(OBJS)

build/$(OUT)/%.o: $(GEN)/%.s asm/macros.inc $(BASEROM)
	@mkdir -p $(dir $@)
	$(AS) -mcpu=arm7tdmi -I . -o $@ $<

progress:
	python3 tools/progress.py

# graphics, music, sounds, text and courses as files; mod puts edited ones into bpilot_<version>-mod.gba
extract mod:
	python3 tools/assets.py $(if $(filter mod,$@),build,extract) $(VERSION)

clean:
	rm -rf $(foreach v,$(VERSIONS),build/$(v) build/$(v)-c) generated $(foreach v,$(VERSIONS),bpilot_$(v).gba bpilot_$(v)-c.gba)
