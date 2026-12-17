# THE SILENT SWORD - PVSnesLib Makefile

ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "Please set PVSNESLIB_HOME in your environment.")
endif

export ROMNAME  := the_silent_sword
export ROMTITLE := THE SILENT SWORD

include ${PVSNESLIB_HOME}/devkitsnes/snes_rules

.PHONY: all
all: $(OFILES) $(ROMNAME).sfc

clean: cleanBuildRes cleanRom cleanGfx