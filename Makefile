# THE SILENT SWORD - PVSnesLib SNES ROM Makefile

ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "Please set PVSNESLIB_HOME in your environment.")
endif

# ---- Project configuration (used by snes_rules) ----
export ROMNAME  := the_silent_sword
export ROMTITLE := THE SILENT SWORD

# Optional (defaults are usually fine)
# export HIROM      := 0
# export FASTROM    := 0
# export ROMSIZE    := 08
# export SRAMSIZE   := 00
# export COUNTRY    := 01

# Source directory (snes_rules defaults to "src" if unset)
SRC := src

# Pull in the official build rules
include ${PVSNESLIB_HOME}/devkitsnes/snes_rules

# ---- Required targets ----
# snes_rules expects these two rules when using the summary wrapper
.PHONY: all cleanLogs

all: buildWithSummary

# This is what actually builds the ROM
buildActual: $(OFILES) $(ROMNAME).sfc

# ---- Optional: graphics conversion ----
.PHONY: assets
assets:
	$(GFXCONV) -s 8  -o 16 -u 16 -p -e 0 -m -i assets/title/title_bg.png
	$(GFXCONV) -s 8  -o 16 -u 16 -p -e 0 -m -i assets/tiles/forgotten_pass.png
	$(GFXCONV) -s 16 -o 16 -u 16 -p -e 0 -i assets/sprites/player.png
	$(GFXCONV) -s 16 -o 16 -u 16 -p -e 0 -i assets/sprites/enemies.png

# Standard clean target
clean: cleanBuildRes cleanRom cleanGfx cleanLogs