#!/usr/bin/env python3
"""Recolor the grey source art into the game palette and write indexed PNGs.

Usage: python3 tools_recolor.py   (run from the repo root; needs Pillow)
Edit PALETTE / REMAP to change colors, then re-run and commit the PNGs.
Index 0 is transparent on SNES sprites, so sprites put the old magenta
backdrop at palette index 0.
"""
from PIL import Image

def hexrgb(h): h = h.lstrip('#'); return tuple(int(h[i:i+2], 16) for i in (0, 2, 4))

# Your three colors + supporting shades
C = dict(
    void   = '#0d1526',  # near-black navy (old #111111)
    dark2  = '#14203d',  # sky stripe       (old #1a1d24)
    blue   = '#1c4286',  # YOUR blue        (old #333333)
    blue2  = '#2f5fa8',  # lighter blue     (old #555555)
    rust   = '#9c3b2e',  # dark red-brown   (old #777777)
    orange = '#f3a257',  # YOUR orange      (old #999999)
    cream  = '#fbe3c4',  # highlight        (old #cccccc)
    red    = '#dd4027',  # YOUR red         (old #cc4411 / #881122)
)
REMAP = {  # source RGB -> palette key
    '#111111': 'void', '#1a1d24': 'dark2', '#333333': 'blue', '#555555': 'blue2',
    '#777777': 'rust', '#999999': 'orange', '#cccccc': 'cream',
    '#cc4411': 'red',  '#881122': 'red',
}
KEY = '#ff00ff'  # sprite backdrop -> transparent index 0

def build(src, dst, sprite, img=None):
    im = (img or Image.open(src)).convert('RGB')
    keys = (['key'] if sprite else []) + list(C)
    pal = ([hexrgb(KEY)] if sprite else []) + [hexrgb(C[k]) for k in C]
    idx = {k: i for i, k in enumerate(keys)}
    out = Image.new('P', im.size)
    flat = []
    for r, g, b in pal: flat += [r, g, b]
    flat += [0] * (768 - len(flat))
    out.putpalette(flat)
    px = im.load(); op = out.load()
    for y in range(im.height):
        for x in range(im.width):
            h = '#%02x%02x%02x' % px[x, y]
            if sprite and h == KEY: op[x, y] = idx['key']
            else: op[x, y] = idx[REMAP[h]]
    out.save(dst, optimize=False)
    print(dst, out.size, 'colors used:', len(set(out.getdata())))

build('art_src/player_original.png',  'player.png',  True)
build('art_src/enemies_original.png', 'enemies.png', True)
build('art_src/title_bg_original.png','title_bg.png', False)

# Level background: the original 128x32 file is only a 4-block tile atlas.
# Compose a real 256x256 screen from it (wraps every 256px as the camera scrolls).
atlas = Image.open('art_src/forgotten_pass_atlas_original.png').convert('RGB')
blk = lambda i: atlas.crop((i*32, 0, i*32+32, 32))
DARK, BRICK, ARCH = blk(0), blk(1), blk(2)
lvl = Image.new('RGB', (256, 256))
for gy in range(8):
    for gx in range(8):
        if gy < 5:            t = DARK
        elif gy == 5:         t = ARCH if gx % 4 == 0 else DARK   # arches/pillars
        else:                 t = BRICK                           # ground (y>=192)
        lvl.paste(t, (gx*32, gy*32))
build(None, 'forgotten_pass.png', False, img=lvl)
