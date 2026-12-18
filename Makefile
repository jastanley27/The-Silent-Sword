# KUROGANE: THE SILENT SWORD - PVSnesLib Makefile

ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "Please set PVSNESLIB_HOME in your environment.")
endif

export ROMNAME  := the_silent_sword
export ROMTITLE := KUROGANE SWORD

# Must precede snes_rules so smconv bank placement and linking stay aligned.
AUDIOFILES      := forgotten_pass.it
export SOUNDBANK := soundbank
SMCONVFLAGS     := -s -o $(SOUNDBANK) -V -b 5

include $(PVSNESLIB_HOME)/devkitsnes/snes_rules

SMCONV  := "$(PVSNESLIB_HOME)/devkitsnes/tools/smconv"
SNESBRR := "$(PVSNESLIB_HOME)/devkitsnes/tools/snesbrr"

.PHONY: all assets clean musics check-bank
musics: $(SOUNDBANK).obj

all: musics $(OFILES) $(ROMNAME).sfc

assets:
	python3 tools_art.py
	$(SNESBRR) -e sfx_sword.wav sfx_sword.brr
	$(SNESBRR) -e sfx_hit.wav sfx_hit.brr
	python3 tools_prepare_music.py forgotten_pass_theme.wav forgotten_pass_theme_6k.wav
	python3 tools_make_it.py forgotten_pass_theme_6k.wav forgotten_pass.it
	$(SMCONV) $(SMCONVFLAGS) $(AUDIOFILES)

check-bank:
	@ls -la soundbank* 2>/dev/null || true

clean: cleanBuildRes cleanRom cleanGfx
	rm -f sfx_sword.brr sfx_hit.brr forgotten_pass_theme_6k.wav forgotten_pass.it
	rm -f $(SOUNDBANK).asm $(SOUNDBANK).h $(SOUNDBANK).bnk $(SOUNDBANK).obj