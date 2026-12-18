# THE SILENT SWORD (SNES)

A dark fantasy 16-bit side-scrolling action battle game built for the **Super Nintendo Entertainment System (SNES)** using **PVSnesLib**.

## Visual Identity
- **#dd4027** - Red
- **#f3a257** - Orange
- **#1c4286** - Blue
- Supporting shades: navy `#0d1526`, `#14203d`, `#2f5fa8`, `#9c3b2e`, cream `#fbe3c4`

Art is committed as indexed PNGs. To change colors, edit `tools_recolor.py` and run `python3 tools_recolor.py`.

## Controls
- **D-Pad Left / Right**: Move
- **B**: Jump
- **Y**: Sword Attack
- **R**: Block / Guard
- **Start**: Pause / Confirm

## Building the ROM
Requires `PVSnesLib` (`816-tcc`, `wlalink`, `gfx4snes`, `snesbrr`), ImageMagick, and Python 3.
```bash
export PVSNESLIB_HOME=/path/to/pvsneslib
make assets
make
```
Output: `the_silent_sword.sfc` (playable in bsnes, Mesen, Snes9x).

The title screen uses `title_bg.png`; the looping background theme is resampled
to 6 kHz and encoded from `forgotten_pass_theme.wav` during `make assets`.
