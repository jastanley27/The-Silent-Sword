# THE SILENT SWORD (SNES)

A dark fantasy 16-bit side-scrolling action battle game built for the **Super Nintendo Entertainment System (SNES)** using **PVSnesLib**.

## Visual Identity
- **#111111** — Deep black
- **#777777** — Muted silver/gray
- **#999999** — Pale silver
- Accents: Crimson (`#881122`) and ember torchlight (`#CC4411`)

## Controls
- **D-Pad Left / Right**: Move
- **B**: Jump
- **Y**: Sword Attack
- **R**: Block / Guard
- **Start**: Pause / Confirm

## Building the ROM
Requires `PVSnesLib` (`816-tcc`, `wlalink`, `gfx4snes`, `smconv`).
```bash
export PVSNESLIB_HOME=/path/to/pvsneslib
make assets
make
```
Output: `the_silent_sword.sfc` (playable in bsnes, Mesen, Snes9x).
