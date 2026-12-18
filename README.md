# THE SILENT SWORD (SNES)

A dark fantasy side-scrolling action game for the **Super Nintendo**, built with **PVSnesLib**.

## Visual identity: WS Color Trio #179
Sanzo Wada's *Dictionary of Color Combinations*, combination 179:

| Role | Name | Hex |
|------|------|-----|
| Field / world | Deep Lyons Blue | `#1c4286` |
| Danger / accent | Red Orange | `#dd4027` |
| Light / reward | Golden Yellow | `#f3a257` |

Everything is drawn from one 16-color palette (`HEX` in `tools_art.py`): the trio plus
tints and shades of those same three hues (and ink/cream for outlines and text).
Blue is the world, red marks threat (eyes, banners, telegraphs), gold marks light and the hero.
Palette slots 1-3 are light on purpose so the BG3 text HUD reads in-game.

## Controls
- **D-Pad**: move
- **B**: jump (hold for height)
- **Y**: sword
- **R**: guard. Pressing R just before a hit is a **parry**: no damage, the enemy is stunned
- **Start**: pause / confirm

## Gameplay
- Enemies telegraph attacks by blinking white, then strike once. Dodge, guard or parry.
- Hollow Soldier (spear), Ashen Wraith (hover + swoop), Iron Hound (pounce), the Gatekeeper
  (slam + charge, enrages below half health, super-armor while attacking).
- Each swing hits an enemy at most once. Hits freeze the game briefly and shake the screen.
- Kills restore a little health.

## Building
Requires PVSnesLib (`816-tcc`, `wlalink`, `snesbrr`), Python 3, Pillow.
```bash
export PVSNESLIB_HOME=/path/to/pvsneslib
make assets   # tools_art.py -> .pic/.map/.pal ; snesbrr -> .brr
make
```
Output: `the_silent_sword.sfc`. GitHub Actions does the same (`.github/workflows/build-rom.yml`).

## Asset pipeline
- `tools_art.py` generates every graphic (PNG previews + SNES-native binaries, no gfx4snes).
- `tools_make_audio.py` (numpy) synthesizes the original theme and SFX WAVs; the Makefile
  resamples the theme to 6 kHz and encodes BRR. WAVs are committed.

## Build status
Source has been syntax-checked and the generated graphics round-trip-verified, but the
ROM has **not** been compiled or run in an emulator by the author of this revision.
