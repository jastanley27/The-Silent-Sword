#!/usr/bin/env python3
"""THE SILENT SWORD - art pipeline (needs Pillow).

Generates every graphic asset and writes SNES-native binaries directly
(4bpp planar tiles, BGR555 palettes, 16-bit tilemaps), so the build does not
depend on re-quantising PNGs. Run from the repo root:  python3 tools_art.py

Palette = WS Color Trio #179 (Wada Sanzo):  Red Orange #dd4027,
Golden Yellow #f3a257, Deep Lyons Blue #1c4286, plus tints/shades of those
three hues. Index 0 is transparent for sprites and the backdrop for BGs.
Indices 1-3 are light on purpose: the BG3 text layer reads colors 1-3.
"""
import math
import random
import sys
from PIL import Image, ImageDraw

HEX = [
    '#0d1526',  # 0  void (transparent / backdrop)
    '#fbe3c4',  # 1  cream
    '#f8c98e',  # 2  gold highlight
    '#f3a257',  # 3  GOLDEN YELLOW  (trio)
    '#c9763f',  # 4  gold shade
    '#9c3b2e',  # 5  rust
    '#dd4027',  # 6  RED ORANGE     (trio)
    '#ee6a45',  # 7  red highlight
    '#5e1f24',  # 8  ember (dark red)
    '#1c4286',  # 9  DEEP LYONS BLUE (trio)
    '#2f5fa8',  # 10 blue light
    '#5a86c8',  # 11 blue highlight
    '#152f61',  # 12 blue shade
    '#14203d',  # 13 deep night
    '#86a3d2',  # 14 mist
    '#070b14',  # 15 ink (outlines)
]
V, CR, GH, OR, OD, RU, RD, RH, EM, BL, BH, BX, BD, DP, MI, IK = range(16)


def rgb(h):
    h = h.lstrip('#')
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


PAL_RGB = [rgb(h) for h in HEX]


def new_img(w, h, fill=0):
    im = Image.new('P', (w, h), fill)
    flat = []
    for r, g, b in PAL_RGB:
        flat += [r, g, b]
    flat += [0] * (768 - len(flat))
    im.putpalette(flat)
    return im


class Cv:
    """Tiny index-color drawing helper."""

    def __init__(self, w, h, fill=0):
        self.im = new_img(w, h, fill)
        self.d = ImageDraw.Draw(self.im)
        self.w, self.h = w, h

    def px(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.im.putpixel((x, y), c)

    def rect(self, x0, y0, x1, y1, c):
        self.d.rectangle([x0, y0, x1, y1], fill=c)

    def line(self, x0, y0, x1, y1, c, w=1):
        self.d.line([x0, y0, x1, y1], fill=c, width=w)

    def poly(self, pts, c):
        self.d.polygon(pts, fill=c)

    def ell(self, x0, y0, x1, y1, c):
        self.d.ellipse([x0, y0, x1, y1], fill=c)

    def arc(self, box, a0, a1, c, w=1):
        self.d.arc(box, a0, a1, fill=c, width=w)


# --------------------------------------------------------------------------
# PLAYER  (32x32 cells, facing right, feet on y=31)
# --------------------------------------------------------------------------
def player_frame(f):
    c = Cv(32, 32)
    bob = 1 if f in (1, 2) else 0
    crouch = 3 if f == 7 else 0
    jump = f == 6
    ox = 0
    if f == 3:
        ox = -1
    if f == 4:
        ox = 2
    # cape (behind everything)
    sway = {0: 0, 1: 1, 2: -1, 3: 2, 4: -2, 6: -3, 7: 0}.get(f, 0)
    top = 13 + crouch - bob
    if jump:
        cape = [(13, top), (11, top + 6), (5 + sway, top + 4), (2 + sway, top + 9),
                (6 + sway, top + 10), (3 + sway, top + 14), (9, top + 12), (13, top + 9)]
    else:
        cape = [(13 + ox, top), (11 + ox, top + 8), (6 + sway + ox, 28), (8 + sway + ox, 31),
                (10 + sway + ox, 29), (12 + ox, 31), (14 + ox, 28), (15 + ox, top + 9)]
    c.poly(cape, RD)
    c.poly([(13 + ox, top), (11 + ox, top + 8), (8 + sway + ox, 28), (11 + ox, top + 10)], RU)
    c.line(13 + ox, top, 15 + ox, top + 9, RH)
    # legs
    if jump:
        lx = [(12, 25, 15, 28), (16, 23, 20, 26)]
    elif f in (1,):
        lx = [(10, 23, 12, 30), (17, 23, 20, 30)]
    elif f in (2,):
        lx = [(14, 23, 16, 30), (13, 23, 15, 30)]
    elif f == 4:
        lx = [(8, 24, 11, 31), (19, 24, 22, 31)]
    elif f == 7:
        lx = [(10, 26, 14, 31), (16, 26, 21, 31)]
    else:
        lx = [(12, 23, 14, 30), (17, 23, 19, 30)]
    for k, (a, b, cc, d) in enumerate(lx):
        c.rect(a + ox, b, cc + ox, d, BD if k == 0 else BL)
        c.rect(a + ox, max(b, d - 1), cc + 1 + ox, d + (1 if d < 31 else 0), IK)
    # torso
    ty = 12 + crouch - bob
    c.rect(12 + ox, ty, 20 + ox, ty + 9, BL)
    c.rect(12 + ox, ty, 13 + ox, ty + 9, BH)
    c.rect(19 + ox, ty + 2, 20 + ox, ty + 9, BD)
    c.rect(12 + ox, ty + 8, 20 + ox, ty + 9, OD)        # belt
    c.rect(15 + ox, ty + 8, 17 + ox, ty + 9, GH)        # buckle
    c.rect(19 + ox, ty - 1, 23 + ox, ty + 2, OR)        # pauldron
    c.rect(19 + ox, ty - 1, 22 + ox, ty, GH)
    c.px(23 + ox, ty + 2, OD)
    # head: tall helm, glowing eye, long plume
    hy = 3 + crouch - bob
    c.rect(13 + ox, hy, 20 + ox, hy + 8, IK)
    c.rect(14 + ox, hy + 1, 19 + ox, hy + 7, DP)
    c.rect(14 + ox, hy + 1, 15 + ox, hy + 7, BD)
    c.rect(16 + ox, hy + 4, 20 + ox, hy + 4, IK)
    c.rect(17 + ox, hy + 4, 19 + ox, hy + 4, OR)        # eye slit (glow)
    c.px(18 + ox, hy + 4, CR)
    c.rect(15 + ox, hy - 1, 18 + ox, hy, OD)            # crest
    plume = {0: 0, 1: 1, 2: 1, 3: 2, 4: -2, 6: -2, 7: 0}.get(f, 0)
    c.poly([(14 + ox, hy), (9 + ox, hy - 1 - (plume > 0)), (4 + ox + plume, hy + 3 + abs(plume)),
            (8 + ox, hy + 3), (13 + ox, hy + 2)], RD)
    c.line(14 + ox, hy, 6 + ox + plume, hy + 2, RH)
    # arm + sword
    hand_y = ty + 6
    if f == 3:       # wind-up: blade swept back over the shoulder
        hand = (21, ty + 1)
        tip = (7, 0)
    elif f == 4:     # strike: thrust forward
        hand = (23 + ox, ty + 4)
        tip = (31, ty + 1)
    elif f == 7:     # guard: blade held vertical in front
        hand = (22, ty + 5)
        tip = (24, 1)
    elif jump:
        hand = (22, ty + 5)
        tip = (29, ty - 6)
    else:
        hand = (22 + ox, hand_y)
        tip = (29 + ox, ty - 4)
    c.line(19 + ox, ty + 3, hand[0], hand[1], BX, 2)    # forearm
    c.line(hand[0], hand[1], tip[0], tip[1], MI, 2)     # blade
    c.line(hand[0], hand[1] - 1, tip[0], tip[1] - 1, CR, 1)
    # cross guard
    gx, gy = hand
    if f == 4:
        c.rect(gx, gy - 3, gx + 1, gy + 3, OR)
    else:
        c.rect(gx - 2, gy - 1, gx + 2, gy, OR)
    c.px(gx, gy + 1, GH)
    if f == 7:                                           # guard glint
        c.px(26, 8, CR); c.px(25, 7, CR); c.px(27, 9, GH); c.px(25, 9, GH)
    return c.im


def slash_fx():
    c = Cv(32, 32)
    for r, col in ((15, OR), (14, GH), (13, CR)):
        c.arc([14 - r, 14 - r, 14 + r, 14 + r], -70, 55, col, 2 if r == 15 else 1)
    c.arc([2, 2, 26, 26], -60, 45, RH, 1)
    c.px(30, 14, CR); c.px(29, 22, GH)
    return c.im


# --------------------------------------------------------------------------
# ENEMIES (facing right). Two frames each: A (row 0) / B (row 1).
# --------------------------------------------------------------------------
def soldier(b):
    c = Cv(32, 32)
    s = 1 if b else 0
    c.rect(11, 23, 14, 30 - s, BD); c.rect(17, 23, 20, 30 - (1 - s), BD)
    c.rect(10, 29 - s, 15, 31 - s, IK); c.rect(16, 29 - (1 - s), 21, 31 - (1 - s), IK)
    c.rect(9, 11 + s, 22, 23, BL)                        # bulky torso
    c.rect(9, 11 + s, 11, 23, BH); c.rect(20, 14, 22, 23, BD)
    c.rect(8, 9 + s, 13, 13 + s, BH); c.rect(18, 9 + s, 24, 13 + s, BL)   # pauldrons
    c.rect(9, 20, 22, 21, OD)
    for x in (10, 14, 18, 21):
        c.px(x, 16, OR)                                   # rivets
    c.rect(11, 2 + s, 20, 11 + s, IK); c.rect(12, 3 + s, 19, 10 + s, DP)   # hollow helm
    c.rect(13, 6 + s, 14, 7 + s, RD); c.rect(17, 6 + s, 18, 7 + s, RD)     # eyes
    c.px(13, 6 + s, RH); c.px(17, 6 + s, RH)
    c.poly([(15, 2 + s), (16, -1 + s), (17, 2 + s)], RU) if s == 0 else None
    # spear
    c.line(18, 16, 31, 14 + s, OD, 2)
    c.poly([(28, 12 + s), (31, 14 + s), (28, 16 + s)], MI)
    return c.im


def wraith(b):
    c = Cv(32, 32)
    s = 2 if b else 0
    pts = [(16, 2 + s), (23, 8 + s), (25, 18), (27, 27 + s), (22, 24), (20, 30 + s), (16, 25),
           (12, 30 + s), (10, 24), (5, 27 + s), (7, 18), (9, 8 + s)]
    c.poly(pts, IK)
    c.poly([(16, 3 + s), (23, 9 + s), (24, 18), (26, 26 + s), (21, 23), (20, 28 + s), (16, 24), (12, 28 + s), (11, 23), (6, 26 + s), (8, 18), (9, 9 + s)], BL)
    c.poly([(16, 5 + s), (21, 10 + s), (22, 18), (16, 22), (10, 18), (11, 10 + s)], BD)
    c.line(16, 3 + s, 23, 9 + s, MI); c.line(16, 3 + s, 9, 9 + s, MI)
    c.rect(12, 10 + s, 20, 15 + s, IK)                    # shadowed face
    c.rect(13, 12 + s, 14, 13 + s, RH); c.rect(18, 12 + s, 19, 13 + s, RH)  # eyes
    c.px(14, 12 + s, CR); c.px(19, 12 + s, CR)
    # clawed hands
    c.line(24, 16, 30, 14 + s, MI, 1)
    for k in (0, 1, 2):
        c.px(30 + (k > 1), 12 + s + k * 2, OR)
    c.line(8, 17, 3, 16 + s, MI, 1)
    return c.im


def hound(b):
    c = Cv(32, 32)
    s = 1 if b else 0
    c.poly([(3, 18), (9, 13), (21, 12), (28, 16), (28, 25), (5, 25)], IK)
    c.poly([(4, 18), (9, 14), (21, 13), (27, 17), (27, 24), (6, 24)], BL)   # body
    c.rect(8, 15, 22, 17, BH); c.rect(8, 22, 24, 24, BD)
    c.poly([(23, 15), (30, 15), (31, 20), (28, 23), (23, 22)], BL)           # head
    c.rect(24, 19, 31, 21, IK)                                               # maw
    c.rect(26, 21, 29, 22, CR) if b else None                                # fangs
    c.px(26, 16, RH); c.px(27, 16, RD)                                       # eye
    c.poly([(23, 15), (24, 11), (26, 15)], BD)                               # ear
    for i, x in enumerate((9, 12, 15, 18)):                                  # spikes
        c.poly([(x, 14), (x + 1, 9 - (i % 2)), (x + 2, 14)], OR)
    c.line(5, 18, 1, 14 + s, BD, 2)                                          # tail
    # legs (two poses)
    legs = [(7, 24, 9, 30), (11, 24, 13, 30), (19, 24, 21, 30), (24, 24, 26, 30)] if not b else \
           [(5, 24, 7, 30), (13, 24, 15, 30), (17, 24, 19, 30), (26, 24, 28, 30)]
    for a, y0, cc, y1 in legs:
        c.rect(a, y0, cc, y1, BD)
        c.rect(a, y1, cc + 1, 31, IK)
    return c.im


def boss(b):
    c = Cv(32, 32)
    s = 1 if b else 0
    c.rect(8, 23, 13, 30, BD); c.rect(18, 23, 23, 30, BD)
    c.rect(6, 29, 14, 31, IK); c.rect(17, 29, 25, 31, IK)
    c.poly([(7, 12), (4, 31 - s), (11, 28), (10, 14)], RD)                   # cape
    c.rect(7, 10 + s, 24, 24, BL)                                            # massive plate
    c.rect(7, 10 + s, 10, 24, BH); c.rect(21, 14, 24, 24, BD)
    c.rect(5, 7 + s, 12, 13 + s, OR); c.rect(19, 7 + s, 26, 13 + s, OR)      # gilded pauldrons
    c.rect(5, 7 + s, 11, 8 + s, GH); c.rect(20, 7 + s, 26, 8 + s, GH)
    c.rect(10, 19, 21, 21, OD)
    c.ell(13, 14, 18, 19, RD); c.px(15, 16, RH); c.px(16, 16, CR)            # sigil
    c.rect(10, 1 + s, 21, 10 + s, IK); c.rect(11, 2 + s, 20, 9 + s, DP)      # horned helm
    c.poly([(10, 3 + s), (6, 0), (9, -1), (12, 2 + s)], OR)
    c.poly([(21, 3 + s), (25, 0), (22, -1), (19, 2 + s)], OR)
    c.rect(12, 5 + s, 19, 6 + s, RD); c.px(13, 5 + s, CR); c.px(18, 5 + s, CR)
    # tower shield (front) and greatsword
    c.rect(22, 14, 28, 28, IK); c.rect(23, 15, 27, 27, BD); c.rect(24, 17, 26, 25, OR)
    c.px(25, 21, RD)
    c.line(9, 20, 3, 0 + 3 * s, MI, 2)
    c.rect(1, 13, 7, 14, OR)
    return c.im


def sheet(fn_list, fn_b_list):
    sh = Cv(128, 64)
    for i, fn in enumerate(fn_list):
        sh.im.paste(fn(False), (i * 32, 0))
        sh.im.paste(fn_b_list[i](True), (i * 32, 32))
    return sh.im


def player_sheet():
    sh = new_img(128, 64)
    frames = [player_frame(i) for i in range(8)]
    frames[5] = slash_fx()
    for i, im in enumerate(frames):
        sh.paste(im, ((i & 3) * 32, (i >> 2) * 32))
    return sh


def enemy_sheet():
    sh = new_img(128, 64)
    fns = [soldier, wraith, hound, boss]
    for i, fn in enumerate(fns):
        sh.paste(fn(False), (i * 32, 0))
        sh.paste(fn(True), (i * 32, 32))
    return sh


# --------------------------------------------------------------------------
# BACKGROUNDS
# --------------------------------------------------------------------------
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def dither(c, y0, y1, ca, cb):
    """Fill rows y0..y1 with an ordered dither from color ca (top) to cb (bottom)."""
    for y in range(y0, y1 + 1):
        t = (y - y0) / max(1, (y1 - y0))
        for x in range(c.w):
            c.px(x, y, cb if BAYER[y & 3][x & 3] / 16.0 < t else ca)


def sky_layer():
    """BG2: 256x224 parallax sky, periodic every 256 px."""
    c = Cv(256, 256)
    # night -> blue -> ember horizon glow
    dither(c, 0, 40, DP, BD)
    dither(c, 40, 90, BD, BL)
    dither(c, 90, 140, BL, BH)
    dither(c, 140, 168, BH, RU)
    dither(c, 168, 192, RU, RD)
    c.rect(0, 193, 255, 223, EM)
    rnd = random.Random(179)
    for _ in range(26):
        x, y = rnd.randrange(256), rnd.randrange(2, 88)
        c.px(x, y, CR if rnd.random() < .35 else MI)
    # moon with ember slits
    mx, my = 196, 58
    c.ell(mx - 26, my - 26, mx + 26, my + 26, BX)
    c.ell(mx - 20, my - 20, mx + 20, my + 20, OD)
    c.ell(mx - 17, my - 17, mx + 17, my + 17, OR)
    c.ell(mx - 12, my - 14, mx + 10, my + 8, GH)
    for k in range(5):
        yy = my + 6 + k * 4
        c.rect(mx - 22, yy, mx + 22, yy, BL if k < 3 else RD)
    # far mountains (periodic)
    for x in range(256):
        h = 150 + 9 * math.sin(2 * math.pi * x / 256 * 2 + 1) + 5 * math.sin(2 * math.pi * x / 256 * 5)
        for y in range(int(h), 193):
            c.px(x, y, BD)
        c.px(x, int(h), BX)
    # castle silhouette
    def tower(x0, x1, top, roof):
        c.rect(x0, top, x1, 192, IK)
        c.rect(x0, top, x0, 192, DP)
        c.poly([(x0 - 2, top), ((x0 + x1) // 2, top - roof), (x1 + 2, top)], IK)
    tower(22, 40, 120, 20); tower(62, 82, 98, 28); tower(104, 118, 128, 16)
    tower(130, 160, 112, 0)
    c.rect(40, 134, 62, 192, IK); c.rect(82, 142, 104, 192, IK); c.rect(118, 132, 130, 192, IK)
    for x in range(130, 161, 6):
        c.rect(x, 108, x + 2, 112, IK)                       # battlements
    for (x, y) in ((70, 120), (70, 128), (140, 130), (148, 146), (28, 140), (110, 144)):
        c.rect(x, y, x + 1, y + 3, RH)
        c.px(x, y, OR)
    # drifting ash/embers near the horizon
    for _ in range(16):
        c.px(rnd.randrange(256), rnd.randrange(150, 192), OR if rnd.random() < .5 else RH)
    return c.im


def ground_layer():
    """BG1: 256x256 foreground (sky is transparent index 0), periodic every 256 px."""
    c = Cv(256, 256)
    # brick floor
    c.rect(0, 192, 255, 223, BD)
    for row in range(4):
        y = 194 + row * 8
        c.rect(0, y, 255, y + 6, BL)
        off = 0 if row % 2 == 0 else 8
        for x in range(-16 + off, 256, 16):
            c.rect(x, y, x, y + 6, BD)
        c.rect(0, y + 7, 255, y + 7, BD)
        c.rect(0, y, 255, y, BH)
    c.rect(0, 192, 255, 193, OR)
    c.rect(0, 193, 255, 193, OD)
    for x in (23, 91, 152, 210):
        c.rect(x, 196, x + 5, 197, RU); c.px(x + 2, 198, RD)
    # ruined pillar L
    c.rect(18, 118, 36, 191, IK); c.rect(19, 118, 35, 191, DP)
    c.rect(19, 118, 22, 191, BD); c.rect(34, 126, 35, 191, IK)
    c.rect(15, 112, 40, 120, BD); c.rect(15, 112, 40, 113, BH); c.rect(15, 120, 40, 120, IK)
    for y in range(130, 190, 12):
        c.rect(19, y, 35, y, IK)
    # broken arch
    c.rect(100, 120, 114, 191, IK); c.rect(101, 120, 113, 191, DP); c.rect(101, 120, 103, 191, BD)
    c.rect(146, 140, 158, 191, IK); c.rect(147, 140, 157, 191, DP)
    c.arc([100, 96, 158, 156], 180, 292, IK, 6)
    c.arc([103, 99, 155, 153], 180, 292, BX, 1)
    c.rect(150, 128, 152, 139, DP)
    # banner between
    c.rect(122, 100, 142, 101, IK)
    c.poly([(123, 101), (141, 101), (141, 124), (132, 118), (123, 126)], RD)
    c.poly([(123, 101), (128, 101), (128, 118), (123, 126)], RU)
    c.rect(130, 106, 134, 111, OR); c.rect(131, 107, 133, 110, GH)
    # iron brazier + flame
    c.rect(197, 163, 199, 191, IK)
    c.rect(190, 158, 206, 163, IK); c.rect(192, 160, 204, 162, OD)
    c.poly([(194, 158), (198, 142), (202, 158)], RD)
    c.poly([(195, 158), (198, 146), (201, 158)], OR)
    c.poly([(196, 158), (198, 150), (200, 158)], CR)
    c.px(205, 148, RH); c.px(191, 146, OR)
    # rubble + broken blade
    for (x0, y0, x1) in ((222, 182, 238), (228, 176, 240), (216, 186, 226)):
        c.poly([(x0, 191), ((x0 + x1) // 2, y0), (x1, 191)], IK)
        c.line(x0 + 2, 190, (x0 + x1) // 2, y0 + 1, BX)
    c.line(66, 191, 70, 170, MI, 1); c.px(70, 169, CR)                       # sword in the ground
    c.rect(64, 176, 72, 177, OD)
    return c.im


def title_art():
    """Title screen: the committed source art, remapped + enriched in the trio."""
    src = Image.open('title_bg_original.png').convert('RGB')
    remap = {(0x11, 0x11, 0x11): V, (0x1a, 0x1d, 0x24): DP, (0x33, 0x33, 0x33): BL,
             (0x55, 0x55, 0x55): BH, (0x77, 0x77, 0x77): RU, (0x99, 0x99, 0x99): OR,
             (0xcc, 0xcc, 0xcc): CR, (0xcc, 0x44, 0x11): RD}
    c = Cv(256, 224)
    px = src.load()
    for y in range(224):
        for x in range(256):
            c.px(x, y, remap[px[x, y]])
    # stars in the sky + warmer horizon band
    rnd = random.Random(7)
    for _ in range(40):
        x, y = rnd.randrange(256), rnd.randrange(0, 40)
        if c.im.getpixel((x, y)) in (V, DP):
            c.px(x, y, CR if rnd.random() < .3 else BX)
    # vignette bars keep the text rows readable
    for y in range(8, 36):
        for x in range(256):
            if c.im.getpixel((x, y)) == BL and BAYER[y & 3][x & 3] < 6:
                c.px(x, y, BD)
    return c.im


# --------------------------------------------------------------------------
# LEVEL 2: THE ASHEN KEEP  (red-dominant take on the same trio)
# --------------------------------------------------------------------------
def ash_sky_layer():
    """BG2: the keep's great hall back wall, periodic every 64 px."""
    c = Cv(256, 256)
    dither(c, 0, 60, DP, BD)
    dither(c, 60, 120, BD, DP)
    dither(c, 120, 160, DP, EM)
    dither(c, 160, 192, EM, RU)
    c.rect(0, 193, 255, 223, EM)
    for x0 in range(0, 256, 64):
        # stone courses
        for y in range(8, 190, 16):
            c.rect(x0, y, x0 + 63, y, IK)
        # tall gothic window with moonlight
        c.rect(x0 + 18, 70, x0 + 45, 150, IK)
        c.ell(x0 + 18, 56, x0 + 45, 84, IK)
        c.rect(x0 + 21, 72, x0 + 42, 148, BD)
        c.ell(x0 + 21, 59, x0 + 42, 81, BD)
        for y in range(62, 148):
            for x in range(x0 + 21, x0 + 43):
                if c.im.getpixel((x, y)) == BD:
                    t = (y - 62) / 86.0
                    c.px(x, y, BL if BAYER[y & 3][x & 3] / 16.0 < 0.65 - 0.4 * t else BX)
        c.rect(x0 + 31, 62, x0 + 32, 148, IK)                       # mullion
        c.rect(x0 + 21, 100, x0 + 42, 101, IK)
        c.rect(x0 + 18, 150, x0 + 45, 153, BD)                      # sill
        # buttress pillar between windows
        c.rect(x0 + 52, 20, x0 + 63, 192, IK)
        c.rect(x0 + 54, 20, x0 + 56, 192, DP)
        c.rect(x0 + 50, 14, x0 + 63, 20, BD)
        # ember glow washing up the wall
    for y in range(150, 192):
        for x in range(256):
            if c.im.getpixel((x, y)) in (IK, DP, BD) and BAYER[y & 3][x & 3] / 16.0 < (y - 150) / 70.0:
                c.px(x, y, RU if (x & 1) else EM)
    return c.im


def ash_ground_layer():
    """BG1 foreground for the keep: columns, chains, banners, cracked ember floor."""
    c = Cv(256, 256)
    # floor of cracked flagstones with ember seams
    c.rect(0, 192, 255, 223, DP)
    for row in range(4):
        y = 194 + row * 8
        c.rect(0, y, 255, y + 6, BD)
        off = 0 if row % 2 == 0 else 12
        for x in range(-24 + off, 256, 24):
            c.rect(x, y, x, y + 6, IK)
        c.rect(0, y + 7, 255, y + 7, IK)
        c.rect(0, y, 255, y, BL)
    c.rect(0, 192, 255, 193, RD)
    c.rect(0, 193, 255, 193, RU)
    for (x, y, ln) in ((14, 198, 9), (70, 206, 11), (122, 196, 7), (180, 210, 13), (231, 200, 8)):
        c.line(x, y, x + ln, y + 1, OR)
        c.line(x + 2, y + 1, x + ln - 2, y + 2, RD)
    # great columns with gilded capitals
    for cx in (26, 154):
        c.rect(cx - 12, 70, cx + 12, 191, IK)
        c.rect(cx - 10, 70, cx + 10, 191, BD)
        c.rect(cx - 10, 70, cx - 6, 191, BL)
        c.rect(cx + 6, 80, cx + 10, 191, DP)
        for y in range(84, 190, 14):
            c.rect(cx - 10, y, cx + 10, y, IK)
        c.rect(cx - 16, 62, cx + 16, 72, OD)
        c.rect(cx - 16, 62, cx + 16, 64, GH)
        c.rect(cx - 14, 72, cx + 14, 74, IK)
        c.rect(cx - 15, 180, cx + 15, 191, OD)
        c.rect(cx - 15, 180, cx + 15, 181, GH)
        # wall sconce with a flame
        c.rect(cx + 11, 118, cx + 15, 120, IK)
        c.poly([(cx + 11, 118), (cx + 13, 108), (cx + 15, 118)], RD)
        c.poly([(cx + 12, 118), (cx + 13, 111), (cx + 14, 118)], OR)
    # chains and a hanging iron cage
    for x in (96, 214):
        for y in range(0, 62, 4):
            c.rect(x, y, x + 1, y + 2, MI)
    c.rect(206, 62, 222, 82, IK)
    c.rect(208, 64, 220, 80, DP)
    for x in range(210, 220, 3):
        c.rect(x, 64, x, 80, IK)
    c.rect(208, 70, 220, 70, IK)
    # banners
    for bx in (84, 100):
        c.rect(bx - 2, 20, bx + 18, 22, IK)
    c.poly([(84, 22), (100, 22), (100, 66), (92, 58), (84, 68)], RD)
    c.poly([(84, 22), (89, 22), (89, 58), (84, 68)], RU)
    c.rect(90, 30, 94, 40, OR); c.rect(91, 32, 93, 38, GH)
    # braziers on the floor
    for bx in (88, 232):
        c.rect(bx - 1, 170, bx + 1, 191, IK)
        c.rect(bx - 8, 164, bx + 8, 170, IK); c.rect(bx - 6, 166, bx + 6, 168, OD)
        c.poly([(bx - 6, 164), (bx, 146), (bx + 6, 164)], RD)
        c.poly([(bx - 4, 164), (bx, 150), (bx + 4, 164)], OR)
        c.poly([(bx - 2, 164), (bx, 154), (bx + 2, 164)], CR)
    # toppled blade
    c.line(204, 191, 196, 178, MI, 1); c.rect(200, 184, 206, 185, OD)
    return c.im


def ash_enemy_sheet():
    """Level 2 skins: same silhouettes recolored toward red/gold, plus new crests."""
    base = enemy_sheet()
    mp = {BL: RD, BH: RH, BD: RU, DP: EM, BX: OD, MI: GH, RD: OR, RH: GH, RU: BD}
    sh = new_img(128, 64)
    for y in range(64):
        for x in range(128):
            v = base.getpixel((x, y))
            sh.putpixel((x, y), mp.get(v, v))
    for r in (0, 32):                       # Hollow King's cape -> deep blue
        for y in range(15 + r, 32 + r):
            for x in range(99, 108):
                if sh.getpixel((x, y)) == OR:
                    sh.putpixel((x, y), BL if x > 101 else BD)
    c = Cv(128, 64)
    c.im = sh
    c.d = ImageDraw.Draw(sh)
    for r in (0, 32):
        s = 1 if r else 0
        # Ember Knight: blue-flame spear tip + crest
        c.poly([(13, 3 + s + r), (15, r - 1 + max(0, s)), (18, 3 + s + r)], BX) if r + s >= 0 else None
        c.px(30, 13 + s + r, BH); c.px(31, 14 + s + r, BX); c.px(30, 15 + s + r, BH)
        # Cinder Wraith: three flame tendrils on the hood
        for fx in (44, 48, 52):
            c.poly([(fx, 4 + r + s * 2), (fx + 1, 0 + r + s * 2), (fx + 2, 4 + r + s * 2)], OR)
        # Ash Hound: blue-flame tail
        c.poly([(64 + 1, 14 + r), (64 + 5, 10 + r), (64 + 9, 15 + r)], BX)
        c.poly([(64 + 3, 14 + r), (64 + 5, 12 + r), (64 + 7, 15 + r)], BH)
        # Hollow King: crown of spikes + blue cape
        for k, fx in enumerate((100, 104, 108, 112, 116)):
            c.poly([(fx, 3 + s + r), (fx + 1, 0 + r), (fx + 2, 3 + s + r)], GH)
    return sh


# --------------------------------------------------------------------------
# SNES export
# --------------------------------------------------------------------------
def bgr555(rgbv):
    r, g, b = rgbv
    return ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)


def tile_bytes(im, tx, ty):
    t = [[im.getpixel((tx * 8 + x, ty * 8 + y)) for x in range(8)] for y in range(8)]
    out = bytearray()
    for plane_pair in ((0, 1), (2, 3)):
        for y in range(8):
            for p in plane_pair:
                v = 0
                for x in range(8):
                    v |= ((t[y][x] >> p) & 1) << (7 - x)
                out.append(v)
    return bytes(out)


def export_sprites(im, name):
    w, h = im.size
    data = bytearray()
    for ty in range(h // 8):
        for tx in range(w // 8):
            data += tile_bytes(im, tx, ty)
    open(name + '.pic', 'wb').write(data)


def export_bg(im, name, pal_slot, rows=28, tile_limit=1024):
    w, h = im.size
    tiles = [bytes(32)]            # tile 0 is always blank
    lookup = {tiles[0]: 0}
    entries = []
    for ty in range(32):
        for tx in range(32):
            if ty < rows and tx < w // 8 and ty < h // 8:
                tb = tile_bytes(im, tx, ty)
            else:
                tb = tiles[0]
            if tb not in lookup:
                lookup[tb] = len(tiles)
                tiles.append(tb)
            entries.append(lookup[tb] | (pal_slot << 10))
    if len(tiles) > tile_limit:
        sys.exit('%s: %d unique tiles exceeds %d' % (name, len(tiles), tile_limit))
    open(name + '.pic', 'wb').write(b''.join(tiles))
    open(name + '.map', 'wb').write(b''.join(e.to_bytes(2, 'little') for e in entries))
    print('%-14s %4d unique tiles (%d bytes)' % (name, len(tiles), 32 * len(tiles)))


def write_pal(name, colors):
    words = [bgr555(c) for c in colors] + [0] * (16 - len(colors))
    open(name, 'wb').write(b''.join(w.to_bytes(2, 'little') for w in words))


def main():
    arts = {
        'player.png': player_sheet(), 'enemies.png': enemy_sheet(),
        'forgotten_pass.png': ground_layer(), 'forgotten_sky.png': sky_layer(),
        'title_bg.png': title_art(),
        'ashen_pass.png': ash_ground_layer(), 'ashen_sky.png': ash_sky_layer(),
        'enemies2.png': ash_enemy_sheet(),
    }
    for fn, im in arts.items():
        im.save(fn)
    export_sprites(arts['player.png'], 'player')
    export_sprites(arts['enemies.png'], 'enemies')
    export_bg(arts['forgotten_pass.png'], 'forgotten_pass', 0, rows=28, tile_limit=1024)
    export_bg(arts['forgotten_sky.png'], 'forgotten_sky', 0, rows=28, tile_limit=255)
    export_bg(arts['title_bg.png'], 'title_bg', 0, rows=28, tile_limit=1024)
    export_sprites(arts['enemies2.png'], 'enemies2')
    export_bg(arts['ashen_pass.png'], 'ashen_pass', 0, rows=28, tile_limit=1024)
    export_bg(arts['ashen_sky.png'], 'ashen_sky', 0, rows=28, tile_limit=255)
    write_pal('master.pal', PAL_RGB)
    write_pal('flash.pal', [PAL_RGB[0]] + [PAL_RGB[CR]] * 15)   # hit-flash sprite palette
    print('assets written')


if __name__ == '__main__':
    main()
