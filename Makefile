# THE SILENT SWORD - PVSnesLib SNES ROM Makefile

ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "Please set PVSNESLIB_HOME in your environment.")
endif

# ---- Project configuration ----
export ROMNAME  := the_silent_sword
export ROMTITLE := THE SILENT SWORD

SRC := .

include ${PVSNESLIB_HOME}/devkitsnes/snes_rules

# ---- Force a clean, visible build (no summary wrapper) ----
.PHONY: all
all: $(OFILES) $(ROMNAME).sfc

# Optional graphics conversion
.PHONY: assets
assets:
	$(GFXCONV) -s 8  -o 16 -u 16 -p -e 0 -m -i title_bg.png
	$(GFXCONV) -s 8  -o 16 -u 16 -p -e 0 -m -i forgotten_pass.png
	$(GFXCONV) -s 16 -o 16 -u 16 -p -e 0 -i player.png
	$(GFXCONV) -s 16 -o 16 -u 16 -p -e 0 -i enemies.png

clean: cleanBuildRes cleanRom cleanGfx