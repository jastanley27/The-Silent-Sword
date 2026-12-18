# THE SILENT SWORD - PVSnesLib Makefile

ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "Please set PVSNESLIB_HOME in your environment.")
endif

export ROMNAME  := the_silent_sword
export ROMTITLE := THE SILENT SWORD

GFX ?= ${PVSNESLIB_HOME}/devkitsnes/tools/gfx4snes

include ${PVSNESLIB_HOME}/devkitsnes/snes_rules

.PHONY: all assets clean
all: $(OFILES) $(ROMNAME).sfc

assets:
	@mkdir -p .asset-build
	@for img in forgotten_pass.png title_bg.png player.png enemies.png; do \
		[ -f "$$img" ] || { echo "MISSING: $$img"; exit 1; }; \
		convert "$$img" -alpha off -colors 16 -type Palette PNG8:.asset-build/"$$img"; \
		colors=$$(identify -format '%k' .asset-build/"$$img"); \
		[ "$$colors" -le 16 ] || { echo "$$img has $$colors colors; maximum is 16"; exit 1; }; \
	done
	cd .asset-build && \
		"$(GFX)" -s 8 -o 16 -u 16 -p -e 0 -m -i forgotten_pass.png && \
		"$(GFX)" -s 8 -o 16 -u 16 -p -e 1 -m -i title_bg.png && \
		"$(GFX)" -s 16 -o 16 -u 16 -p -e 0 -i player.png && \
		"$(GFX)" -s 16 -o 16 -u 16 -p -e 0 -i enemies.png
	mv .asset-build/forgotten_pass.pic .asset-build/forgotten_pass.map .asset-build/forgotten_pass.pal .
	mv .asset-build/title_bg.pic .asset-build/title_bg.map .asset-build/title_bg.pal .
	mv .asset-build/player.pic .asset-build/player.pal .
	mv .asset-build/enemies.pic .asset-build/enemies.pal .
	rm -rf .asset-build
	"$(PVSNESLIB_HOME)/devkitsnes/tools/snesbrr" -e sfx_sword.wav sfx_sword.brr
	"$(PVSNESLIB_HOME)/devkitsnes/tools/snesbrr" -e sfx_hit.wav sfx_hit.brr
	python3 tools_prepare_music.py forgotten_pass_theme.wav forgotten_pass_theme_6k.wav
	"$(PVSNESLIB_HOME)/devkitsnes/tools/snesbrr" -e -l 0 forgotten_pass_theme_6k.wav forgotten_pass_theme.brr

clean: cleanBuildRes cleanRom cleanGfx
	rm -rf .asset-build
	rm -f sfx_sword.brr sfx_hit.brr forgotten_pass_theme_6k.wav forgotten_pass_theme_8k.wav forgotten_pass_theme.brr
