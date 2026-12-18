# THE SILENT SWORD - PVSnesLib Makefile

ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "Please set PVSNESLIB_HOME in your environment.")
endif

export ROMNAME  := the_silent_sword
export ROMTITLE := THE SILENT SWORD

include ${PVSNESLIB_HOME}/devkitsnes/snes_rules

.PHONY: all assets clean
all: $(OFILES) $(ROMNAME).sfc

assets:
	python3 tools_art.py
	"$(PVSNESLIB_HOME)/devkitsnes/tools/snesbrr" -e sfx_sword.wav sfx_sword.brr
	"$(PVSNESLIB_HOME)/devkitsnes/tools/snesbrr" -e sfx_hit.wav sfx_hit.brr
	python3 tools_prepare_music.py forgotten_pass_theme.wav forgotten_pass_theme_6k.wav
	"$(PVSNESLIB_HOME)/devkitsnes/tools/snesbrr" -e -l 0 forgotten_pass_theme_6k.wav forgotten_pass_theme.brr

clean: cleanBuildRes cleanRom cleanGfx
	rm -f sfx_sword.brr sfx_hit.brr forgotten_pass_theme_6k.wav forgotten_pass_theme_8k.wav forgotten_pass_theme.brr
