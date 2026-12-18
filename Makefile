ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "Please set PVSNESLIB_HOME in your environment.")
endif

export ROMNAME  := the_silent_sword
export ROMTITLE := THE SILENT SWORD

# Music: one Impulse Tracker module -> soundbank via smconv.
# Both AUDIOFILES, SOUNDBANK, and SMCONVFLAGS must precede snes_rules.
AUDIOFILES := forgotten_pass.it
export SOUNDBANK := soundbank
SMCONVFLAGS := -s -o $(SOUNDBANK) -V -b 5

include ${PVSNESLIB_HOME}/devkitsnes/snes_rules

.PHONY: all assets clean musics
musics: $(SOUNDBANK).obj

all: musics $(OFILES) $(ROMNAME).sfc

assets:
	python3 tools_art.py
	"$(PVSNESLIB_HOME)/devkitsnes/tools/snesbrr" -e sfx_sword.wav sfx_sword.brr
	"$(PVSNESLIB_HOME)/devkitsnes/tools/snesbrr" -e sfx_hit.wav sfx_hit.brr
	python3 tools_prepare_music.py forgotten_pass_theme.wav forgotten_pass_theme_6k.wav
	python3 tools_make_it.py forgotten_pass_theme_6k.wav forgotten_pass.it

clean: cleanBuildRes cleanRom cleanGfx
	rm -f sfx_sword.brr sfx_hit.brr forgotten_pass_theme_6k.wav forgotten_pass.it
	rm -f $(SOUNDBANK).asm $(SOUNDBANK).h $(SOUNDBANK).bnk $(SOUNDBANK).obj