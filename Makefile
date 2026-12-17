# THE SILENT SWORD - PVSnesLib SNES ROM Makefile
ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "Please set PVSNESLIB_HOME in your environment.")
endif

TARGET   := the_silent_sword
BUILD    := build
SRC      := src
CFILES   := $(wildcard $(SRC)/*.c)
ASMFILES := data.asm hdr.asm
OBJFILES := $(patsubst $(SRC)/%.c, $(BUILD)/%.obj, $(CFILES))

CC       := $(PVSNESLIB_HOME)/devkitsnes/bin/816-tcc
AS       := $(PVSNESLIB_HOME)/devkitsnes/bin/wla-65816
LD       := $(PVSNESLIB_HOME)/devkitsnes/bin/wlalink
GFX4SNES := $(PVSNESLIB_HOME)/devkitsnes/bin/gfx4snes
SMCONV   := $(PVSNESLIB_HOME)/devkitsnes/bin/smconv

CFLAGS   := -Wall -I$(PVSNESLIB_HOME)/pvsneslib/include -I$(SRC) -O2

.PHONY: all clean assets

all: $(BUILD) $(TARGET).sfc

$(BUILD):
	mkdir -p $(BUILD)

assets:
	$(GFX4SNES) -s 8 -o 16 -u 16 -p -m -t -i assets/title/title_bg.png
	$(GFX4SNES) -s 16 -o 16 -u 16 -p -i assets/sprites/player.png
	$(GFX4SNES) -s 16 -o 16 -u 16 -p -i assets/sprites/enemies.png
	$(GFX4SNES) -s 8 -o 16 -u 16 -p -m -t -i assets/tiles/forgotten_pass.png

$(BUILD)/%.obj: $(SRC)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).sfc: $(OBJFILES)
	@echo "Linking $(TARGET).sfc via wlalink..."
	$(LD) -d -s -v linkfile $(TARGET).sfc

clean:
	rm -rf $(BUILD) $(TARGET).sfc *.obj
