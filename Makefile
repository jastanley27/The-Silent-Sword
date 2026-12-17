# THE SILENT SWORD - PVSnesLib SNES ROM Makefile

ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "Please set PVSNESLIB_HOME in your environment.")
endif

# ---- Project configuration (used by snes_rules) ----
export ROMNAME  := the_silent_sword
export ROMTITLE := THE SILENT SWORD

# Optional header fields (defaults are usually fine)
# export ROMSIZE    := 08
# export SRAMSIZE   := 00
# export COUNTRY    := 01
# export HIROM      := 0
# export FASTROM    := 0

# Source directory (default is "src" if you leave this unset)
SRC := src

# Include the official rules – this gives you the full C → .obj → .sfc pipeline
include ${PVSNESLIB_HOME}/devkitsnes/snes_rules

# ---- Optional: custom targets ----

.PHONY: assets cleanLogs

# Convert graphics (run with: make assets)
# Adjust the flags to match what your code expects
assets:
	$(GFXCONV) -s 8  -o 16 -u 16 -p -e 0 -m -i assets/title/title_bg.png
	$(GFXCONV) -s 8  -o 16 -u 16 -p -e 0 -m -i assets/tiles/forgotten_pass.png
	$(GFXCONV) -s 16 -o 16 -u 16 -p -e 0 -i assets/sprites/player.png
	$(GFXCONV) -s 16 -o 16 -u 16 -p -e 0 -i assets/sprites/enemies.png

# The default "all" target from snes_rules builds $(ROMNAME).sfc
# You can keep a simple wrapper if you want:
# all: $(ROMNAME).sfc