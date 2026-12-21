# Banjo-Pilot disassembly: one source tree of tools and names, four builds.
#   make VERSION=usa|eur|proto|voxel compare     rebuild one ROM and check it
#   make all                                     all four
VERSION  ?= usa
VERSIONS := usa eur proto voxel

GEN      := generated/$(VERSION)
ROM      := bpilot_$(VERSION).gba
BASEROM  := baserom_$(VERSION).gba
ELF      := build/$(VERSION)/bpilot.elf

PREFIX   ?= arm-none-eabi-
AS       := $(PREFIX)as
LD       := $(PREFIX)ld
OBJCOPY  := $(PREFIX)objcopy

ifneq ($(filter compare $(ROM),$(or $(MAKECMDGOALS),none)),)
include $(GEN)/objects.mk
endif

.PHONY: all compare regen progress docs clean $(VERSIONS)
.DEFAULT_GOAL := all

all: $(VERSIONS)
$(VERSIONS):
	@$(MAKE) --no-print-directory VERSION=$@ compare

# The assembly is a translation of the game, so it is generated from your own
# ROM and never committed.
$(GEN)/objects.mk $(GEN)/ld_script.ld &: $(BASEROM) config/$(VERSION)/rom.cfg config/$(VERSION)/symbols.txt \
		config/$(VERSION)/ram_symbols.txt config/$(VERSION)/files.txt tools/analyze.py tools/gen_asm.py
	sh tools/regen.sh $(VERSION)

$(BASEROM):
	@echo "$(BASEROM) is missing: see README.md for the ROM it must be"; exit 1

regen:
	sh tools/regen.sh $(VERSION)

compare: $(ROM)
	@sha1sum -c config/$(VERSION)/rom.sha1

$(ROM): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(ELF): $(OBJS) $(GEN)/ld_script.ld
	$(LD) -T $(GEN)/ld_script.ld -Map build/$(VERSION)/bpilot.map --no-warn-rwx-segments -o $@ $(OBJS)

build/$(VERSION)/%.o: $(GEN)/%.s asm/macros.inc $(BASEROM)
	@mkdir -p $(dir $@)
	$(AS) -mcpu=arm7tdmi -I . -o $@ $<

progress:
	python3 tools/progress.py

clean:
	rm -rf build generated $(foreach v,$(VERSIONS),bpilot_$(v).gba)
