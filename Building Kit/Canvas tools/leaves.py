"""leaves.py <a new folder> <paths.ini> [--roads]: green meadows, green jungle leaves and golden sand for the ground, made from your own game.

The game's own pictures of the ground are olive and brown. This takes four of them out of your game (grass, leaves, sand, sand with moss), gives them fresher colours and writes each into a small file (0.7 MB)
for VISE's plugin vise-textures, which shows them in the place of the old ones (the files belong into mods\\textures). The game's own files stay as they are, and no picture is part of this tool: only the way to the colours.
A picture lies on the land a thousand times. Whatever stands out in it (a light spot, a dark hollow, a stalk) stands there in rows, seen from above. So something quiet from the same picture is laid over the places
that stand out most (_moved()), and what is left is evened out (_even()). The same goes for the two other pictures of each ground, its bumps and its heights: twelve files.
Jungle leaves can also be other leaves of the game (LOOKS). Every map asks for the same three pictures, so a map has another look from its next start on, without a save: only these files change.
With --roads it makes three others instead: the moss of cobblestone roads (its colour, its heights, its bumps), just as it is in the game. The game shows it blurred from near by on such a road, as a file of its own it is sharp.
The order of the blocks in a picture follows VISE's scripts stream-texture\\ttpf.py and dgtex.py (MIT License, letilav0)."""
import colorsys
import ctypes
import math
import msvcrt
import os
import struct
import sys
import tempfile
from itertools import accumulate

import settings
import sizes
from game import Game, Trouble, other_form

POOL = 'data\\ttdb\\terrain\\ttdb_terrain_image_based_%s.ttpf'
PICTURES = {'leaves': (0xB9672769AAE6AA3D, '1_1'), 'grass': (0x5F4F90797712B5D3, '1_1'), 'sand': (0x1DE9B2B6FDED084B, '1_1'), 'moss': (0x51F1FE31267621C0, '0_1'),      # number, and which of the game's files it lies in
            'leaves-bumps': (0x99552B85441AE464, '0_1'), 'grass-bumps': (0x8789371C91F6BDE8, '0_1'), 'sand-bumps': (0x859FD77D81EC1D56, '0_1'), 'moss-bumps': (0xDB09C836D1D00D9B, '1_1'),
            'leaves-heights': (0x729A7B7FE99DDB1A, '0_1'), 'grass-heights': (0x3E0C09BC3C53E997, '1_1'), 'sand-heights': (0xDC0E77720AA10DE2, '0_1'), 'moss-heights': (0x63938B0F18F177EB, '1_1')}
ROADS = {'road-moss': (0x82A45A379EBB61A8, '0_3', 72), 'road-moss-heights': (0x1FD38DAAB26487AC, '0_3', 71), 'road-moss-bumps': (0xF0B52A3571129739, '1_3', 71)}      # number, file, form
PROPS = 'data\\ttdb\\props\\ttdb_props_%s.ttpf'
SIDE, SIZES, KIND, BUMPS, ASIS = 1024, 9, 72, 71, 98        # what a picture must be: 1024 dots, 9 sizes, BC1 (the same form for the bumps, but they are plain numbers and not light); what is taken as it is: BC7
ACROSS, DOWN, TILE = 32, 16, 4096                            # blocks in one tile of 4 KB
ORDER = [0, 0, 0, 1, -1, -2, 2, 3, -3, 4, -4, 5]             # which bit of the place comes from which bit of x (above 0) or y (below 0)


def _soft(a, b, x):
    t = max(0.0, min(1.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def _mix(p, q, k):
    return tuple(max(0.0, min(1.0, a * (1 - k) + b * k)) for a, b in zip(p, q))


def _fresh(r, g, b):
    """olive and straw become a deep fresh green, dry leaves and dark earth a mossy one"""
    h, s, v = colorsys.rgb_to_hsv(r, g, b)
    h *= 360
    olive = _soft(43, 55, h) * (1 - _soft(125, 150, h)) * _soft(.10, .24, s)
    earth = _soft(20, 32, h) * (1 - _soft(44, 54, h)) * _soft(.12, .22, s) * (1 - _soft(.50, .66, s)) * (1 - _soft(.36, .52, v)) * .75
    pale = _soft(18, 30, h) * (1 - _soft(52, 60, h)) * _soft(.05, .12, s) * (1 - _soft(.40, .52, s)) * _soft(.52, .66, v)
    if olive > 0:
        h += (98 - h) * .60 * olive if h < 98 else 0
        s = min(1, s * (1 + .06 * olive) + .03 * olive) if s < .78 else s
        v *= 1 - .07 * olive
    if earth > 0:
        h += (88 - h) * earth
        s = min(1, s * (1 + .15 * earth))
        v *= 1 - .08 * earth
    if pale > 0:
        h += (41 - h) * .7 * pale
        s = min(1, s * (1 + .35 * pale) + .05 * pale)
        v = min(1, v * (1 + .05 * pale))
    r, g, b = colorsys.hsv_to_rgb(h / 360, s, v)
    return round(r * 31) / 31, round(g * 63) / 63, round(b * 31) / 31


def sand(r, g, b):
    """pale and grey sand becomes warm and golden, as bright as before"""
    light = .3 * r + .59 * g + .11 * b
    return _mix((r, g, b), (min(1, light * 1.13 + .02), light * .985 + .005, light * .74), .8 * _soft(.12, .35, light))


def green(r, g, b):
    """brown and olive become a lush green as bright as before; what is grey, red or blue stays so, and the palest straws turn to gold"""
    light = .3 * r + .59 * g + .11 * b
    h, s, v = colorsys.rgb_to_hsv(r, g, b)
    h = h * 360 - (360 if h * 360 > 330 else 0)

    def between(a, b, c, d):
        return _soft(a, b, h) * (1 - _soft(c, d, h))
    pale = _soft(.52, .64, v) * (1 - _soft(.24, .32, s))
    grey = (1 - _soft(.08, .16, s)) * (1 - pale * _soft(.03, .06, s))
    gold = max(pale * between(8, 16, 52, 60), _soft(.68, .84, v) * (1 - _soft(.50, .64, s)) * between(16, 24, 41, 47)) * (1 - grey)
    red, blue = _soft(.70, .80, s) * _soft(.55, .7, v) * (1 - _soft(18, 26, h)), _soft(165, 185, h) * _soft(.12, .2, s)
    q = .115 + .44 * light
    new = _mix((q * .80, q * 1.20, q * .36), _fresh(r, g, b), between(50, 66, 150, 172))
    return _mix(_mix(new, sand(r, g, b), gold), (r, g, b), min(1.0, max(grey, red, blue)))


def _light(v):
    return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4


def _calm(colour, most, much, dark):
    """a colour that is lighter than most loses so much of what it has more (0 to 1); then all of it becomes a little darker"""
    r, g, b = colour
    light = .2125 * _light(r) + .7154 * _light(g) + .0721 * _light(b)
    k = max(1.0, light / most) ** (-much / 2.4) * dark
    return tuple(max(0.0, min(1.0, (v + .055) * k - .055)) for v in (r, g, b))


def leafy(r, g, b):
    """the palm leaves of the paint itself, as they were. Only their pale straws lose a part of their light: they were a white star every few metres. What the ground loses by that all its leaves get back: make()"""
    return _calm(green(r, g, b), .28, .35, 1)


def palm(r, g, b):
    """the same leaves in deep green. Their pale straws are green too: they were a white dot every few metres"""
    r, g, b = green(r, g, b)
    return _calm((r * .88, g, b * .95), .16, .75, .94)


def small(r, g, b):
    """a carpet of small leaves, deep green; its white and pink flowers become leaves, or they would stand in rows"""
    h, s, v = colorsys.rgb_to_hsv(r, g, b)
    if s < .22 and v > .35 or not .10 < h < .45:
        g = max(r, g, b) * .80
        r, b = g * .93, g * .52
    r, g, b = green(r, g, b)
    return _calm((r * .84, g, b * .85), .16, .8, .92)


def fallen(r, g, b):
    """brown leaves under trees, a little darker and warmer; the few that are still green wither"""
    h, s, v = colorsys.rgb_to_hsv(r, g, b)
    if .17 < h < .45 and s > .25:
        r, g, b = colorsys.hsv_to_rgb(.09, s * .7, v * .8)
    return _calm((min(1, r * 1.02), g * .97, b * .88), .30, .7, .86)


# the looks of the jungle leaves: how the colours change, then the numbers of the picture, of its heights and of its bumps, and which of the game's files each lies in (None: what the paint asks for anyway)
LOOKS = {'now': (leafy, None), 'palm': (palm, None), 'small': (small, ((0xF54609D914AD766B, '1_1'), (0x3084FC5379FCFACB, '1_1'), (0xBC0D36C81830EE93, '1_1'))), 'fallen': (fallen, ((0xAB332215ABB8CE6C, '0_1'), (0x66CC22C09350188A, '0_1'), (0x8C5467920ECD175E, '0_1')))}
LOOK = 'now'         # <- the one line to change. On the sheet with the letters: A = 'small', B = 'fallen', C = 'palm'. 'now' = the leaves people know, without the white stars
RULE = {'leaves': green, 'grass': green, 'sand': sand, 'moss': sand}      # the colours people have painted with. A big piece of land keeps them, whatever is done to the pictures: make()
# the places of a picture that stand out (x, y, how far round; in blocks of 4 dots, 256 a side) and how far from there something quiet lies that is laid over them. Found once with tools\spots.cpp, for the game's pictures are the same on every PC
MOVES = {
    'sand': [(2, 37, 6, 0, 16), (117, 92, 20, 112, 64), (93, 222, 20, 48, 224), (125, 67, 16, 176, 192), (199, 211, 20, 160, 48), (171, 69, 10, 0, 224), (162, 73, 6, 48, 64), (135, 218, 6, 112, 80), (126, 244, 8, 160, 144), (226, 125, 6, 112, 0), (15, 147, 9, 192, 176), (176, 84, 20, 0, 48),
        (28, 45, 15, 128, 176), (199, 35, 6, 112, 96), (29, 16, 9, 32, 128), (238, 67, 7, 224, 176), (11, 197, 14, 192, 160), (44, 156, 16, 192, 208), (70, 219, 10, 144, 224), (216, 30, 16, 64, 80), (60, 216, 6, 144, 160), (165, 103, 11, 64, 160), (58, 110, 6, 208, 208), (222, 219, 6, 160, 48),
        (40, 51, 20, 224, 208), (59, 187, 6, 32, 96), (115, 208, 15, 32, 96), (101, 204, 6, 176, 208), (252, 131, 12, 32, 208), (102, 63, 6, 128, 128), (68, 11, 6, 192, 16), (193, 54, 6, 48, 0), (37, 234, 6, 16, 48), (157, 72, 6, 96, 160), (26, 184, 6, 64, 112), (2, 223, 6, 64, 192),
        (206, 226, 6, 112, 16), (151, 10, 6, 192, 48), (162, 74, 6, 224, 80), (58, 39, 19, 48, 128), (176, 214, 6, 96, 16), (75, 75, 20, 0, 112), (1, 204, 8, 96, 160), (215, 2, 6, 192, 144), (175, 104, 7, 208, 16)],
    'moss': [(153, 100, 20, 16, 80), (42, 129, 20, 192, 16), (0, 188, 6, 16, 64), (225, 98, 20, 112, 144), (33, 197, 20, 96, 48), (182, 219, 20, 64, 96), (150, 120, 20, 0, 176), (126, 30, 20, 160, 16), (82, 149, 20, 96, 176), (163, 214, 20, 80, 16), (181, 133, 20, 192, 0), (96, 132, 20, 32, 48),
        (99, 111, 20, 80, 160), (208, 41, 20, 64, 112), (216, 69, 20, 32, 128), (182, 237, 20, 80, 112), (178, 37, 18, 144, 240), (207, 5, 20, 176, 64)],
    'grass': [(153, 180, 11, 64, 0), (25, 52, 9, 128, 208), (13, 134, 13, 208, 128), (9, 42, 8, 16, 128), (72, 174, 18, 16, 96), (157, 103, 9, 160, 176), (139, 207, 8, 96, 144), (196, 154, 18, 144, 176), (210, 156, 14, 48, 48), (242, 71, 13, 176, 144), (183, 223, 19, 128, 16), (133, 103, 16, 32, 224),
        (102, 233, 20, 0, 176), (124, 152, 6, 160, 48), (206, 208, 6, 240, 144), (155, 161, 8, 128, 112), (231, 155, 13, 80, 240), (109, 212, 9, 64, 64), (156, 233, 8, 32, 32), (50, 109, 9, 192, 0), (72, 44, 17, 208, 176), (17, 114, 6, 160, 16), (203, 25, 6, 32, 160), (80, 245, 9, 128, 96),
        (117, 46, 11, 240, 144), (106, 178, 6, 32, 112), (221, 116, 14, 160, 64), (98, 203, 8, 16, 64), (169, 127, 7, 96, 32), (191, 188, 6, 16, 192), (29, 103, 6, 48, 32), (47, 45, 11, 32, 160), (18, 3, 6, 176, 240), (188, 35, 9, 160, 64), (72, 118, 20, 176, 144), (57, 122, 6, 176, 80)],
    'palm': [(75, 255, 12, 16, 208), (153, 251, 13, 0, 160), (230, 52, 8, 112, 64), (246, 176, 8, 64, 160), (23, 74, 22, 160, 64), (0, 2, 20, 128, 64), (246, 224, 6, 16, 208), (216, 35, 8, 240, 208), (16, 157, 8, 160, 16), (76, 76, 9, 208, 32), (15, 14, 6, 64, 16), (182, 194, 6, 144, 0),
        (24, 244, 20, 144, 32), (1, 102, 6, 144, 16), (238, 0, 6, 160, 128), (84, 133, 8, 16, 16), (209, 172, 6, 64, 128), (243, 60, 8, 96, 128), (144, 184, 6, 128, 240), (8, 241, 6, 192, 48), (43, 56, 6, 96, 144), (160, 111, 6, 48, 208), (40, 9, 20, 192, 192), (127, 180, 8, 192, 0),
        (219, 119, 6, 0, 160), (205, 161, 10, 128, 144), (231, 32, 8, 160, 224), (212, 76, 22, 96, 192), (111, 43, 22, 160, 208), (8, 109, 22, 208, 208), (23, 25, 19, 64, 48), (124, 99, 22, 160, 208), (18, 218, 11, 160, 0), (60, 213, 17, 96, 144), (105, 133, 16, 160, 224), (56, 103, 14, 160, 0),
        (194, 203, 20, 112, 144), (41, 117, 19, 80, 240), (147, 169, 11, 128, 224), (191, 21, 13, 0, 176), (78, 104, 17, 160, 64), (13, 199, 15, 96, 96), (176, 232, 22, 160, 144), (44, 139, 10, 80, 0), (217, 246, 11, 80, 144), (217, 12, 21, 96, 192), (204, 123, 18, 64, 80), (94, 24, 19, 112, 224),
        (187, 67, 14, 160, 208), (59, 167, 22, 112, 144), (240, 108, 11, 176, 128), (213, 223, 15, 32, 80), (79, 239, 16, 224, 176), (193, 88, 14, 144, 80), (175, 90, 14, 64, 176), (112, 233, 9, 224, 16), (54, 49, 14, 80, 128), (119, 207, 13, 80, 80), (192, 176, 12, 192, 32), (231, 87, 17, 160, 176),
        (99, 252, 12, 96, 96), (102, 235, 15, 144, 144), (53, 232, 9, 48, 0), (3, 59, 14, 64, 176), (125, 28, 14, 80, 192), (138, 147, 16, 112, 192), (254, 147, 9, 112, 16), (146, 221, 14, 64, 208), (181, 161, 14, 208, 128), (219, 206, 12, 96, 96), (31, 172, 12, 144, 0), (170, 202, 9, 96, 208)],
    'small': [(197, 188, 8, 160, 0), (110, 140, 20, 192, 112), (163, 84, 6, 128, 80), (248, 167, 7, 160, 128), (193, 173, 12, 128, 48), (97, 71, 12, 128, 48), (44, 224, 6, 64, 208), (240, 193, 9, 48, 144), (188, 26, 8, 208, 224), (172, 184, 18, 80, 176), (221, 165, 18, 128, 48), (36, 203, 11, 16, 96),
        (182, 155, 8, 96, 64), (246, 69, 6, 144, 224), (138, 233, 19, 224, 64)],
    'fallen': [(254, 8, 20, 48, 32), (234, 29, 20, 128, 128), (159, 206, 20, 48, 48), (239, 206, 20, 64, 48), (82, 9, 20, 112, 80), (44, 158, 20, 96, 176), (240, 231, 20, 144, 0), (65, 190, 20, 32, 128), (87, 142, 20, 144, 224), (147, 151, 20, 208, 48), (82, 226, 20, 32, 48), (40, 223, 20, 112, 144),
        (255, 241, 20, 192, 64), (19, 235, 15, 128, 64), (6, 48, 15, 176, 176), (255, 80, 20, 160, 176), (14, 98, 18, 192, 96), (132, 201, 8, 144, 80), (245, 172, 20, 208, 240), (178, 170, 17, 48, 144), (226, 7, 6, 192, 224), (87, 177, 19, 48, 0), (65, 52, 10, 208, 128), (75, 55, 16, 32, 48),
        (8, 205, 20, 0, 192), (231, 252, 9, 64, 96), (232, 78, 6, 192, 208), (60, 111, 20, 64, 16), (210, 32, 7, 224, 80), (28, 67, 13, 32, 16), (191, 121, 7, 128, 16), (96, 33, 6, 208, 32), (171, 43, 7, 64, 96), (15, 161, 20, 16, 208), (175, 140, 20, 128, 64), (132, 1, 19, 96, 176),
        (82, 89, 20, 176, 208), (215, 163, 9, 208, 160), (180, 206, 19, 160, 176), (205, 176, 20, 144, 64)],
}
WIDTHS = [(12, 4), (5, 2), (2, 1), (1, 1), (0, 1)]           # five widths of light and dark in a picture, from a quarter of it down to one block of 4 dots: how many blocks to look round, and how many to take together for that
# how much of each width goes (1: all of it), and how many times its usual size what is left of it may be; that number again for the last width, of which nothing goes but what is too much
EVEN = {'leaves': (.9, .75, .4, .15, 1.6, 2.2), 'grass': (.85, .5, .2, .05, 1.7, 2.4), 'sand': (.94, .85, .6, .3, 1.3, 2.2), 'moss': (.95, .9, .78, .5, 1.1, 1.6),
        'leaves-bumps': (.9, .7, .4, .2, 1.4, 2.4), 'grass-bumps': (.95, .8, .6, .3, 1.2, 2.2), 'sand-bumps': (.95, .8, .6, .3, 1.3, 2.4), 'moss-bumps': (.9, .7, .4, .2, 1.5, 2.6)}
# the same for the largest sizes of a picture (how many of them), that are only seen from near by: there golden sand keeps some of its small dark twigs, moss its tufts and the leaves theirs. Below 0: a width gets stronger, but nothing in it much
# stronger than the rest, so that no tuft can be told from another one. The further sizes are calmer, or there would be rows of dots, seen from above
NEAR = {'sand': (3, (.92, .75, .4, .1, 1.5, 3)), 'moss': (4, (.9, .5, -1.2, -1, 1.2, 1.7)), 'palm': (4, (.85, .5, -.2, -.2, 1.3, 1.8)), 'small': (4, (.85, .5, -.2, -.2, 1.3, 1.8)), 'fallen': (4, (.85, .5, -.2, -.2, 1.3, 1.8))}
COUNT = [sum(1 << 8 * (v >> 2 * e & 3) for e in range(4)) for v in range(256)]      # how often each of a block's four steps is in four of its dots, eight bits for each step
LIGHT = [_light(v / 4095) for v in range(4096)]


def _colour(c, rule, seen={}):
    if (c, rule) not in seen:
        r, g, b = (c >> 11) / 31, (c >> 5 & 63) / 63, (c & 31) / 31
        seen[c, rule] = rule(r, g, b) if rule else (r, g, b)
    return seen[c, rule]


def _round(rows, far):
    """every number becomes the mean of those round it, three times over. The picture goes on at its other side"""
    w = 2 * far + 1
    for _ in range(2):                                       # along the rows, then along the columns
        out = []
        for q in rows:
            for _ in range(3):
                s = list(accumulate(q[-far - 1:] + q + q[:far]))
                q = [(b - a) / w for a, b in zip(s, s[w:])]
            out.append(q)
        rows = [list(c) for c in zip(*out)]
    return rows


def _halves(rows):
    return [[(a + b + c + d) / 4 for a, b, c, d in zip(p[::2], p[1::2], q[::2], q[1::2])] for p, q in zip(rows[::2], rows[1::2])] if len(rows) > 1 else rows


def _ragged(x, y):
    h = (x & 1023) * 374761393 + (y & 1023) * 668265263 & 0xFFFFFFFF
    h = (h ^ h >> 13) * 1274126177 & 0xFFFFFFFF
    return ((h ^ h >> 16) & 255) / 255


def _moved(levels, places, size):
    """lays quiet blocks over the places that stand out, in all sizes of a picture down to 64 dots. Whole blocks are moved as they are, so this is right for every form. The edge of a place is ragged like torn paper: no straight cut to be seen"""
    levels = [bytearray(b) for b in levels]
    for x, y, r, right, down in places:
        for k in range(5):
            n, b, step = SIDE // 4 >> k, levels[k], 1 << k
            for v in range((y - r) // step - 1, (y + r) // step + 2):
                for u in range((x - r) // step - 1, (x + r) // step + 2):
                    p, q = (u + .5) * step, (v + .5) * step
                    if math.hypot(p - x, q - y) < r * (.72 + .36 * _ragged(math.floor((p % 256) / 2), math.floor((q % 256) / 2))):
                        to, at = ((v % n) * n + u % n) * size, ((v + down // step) % n * n + (u + right // step) % n) * size
                        b[to:to + size] = b[at:at + size]
    return [bytes(b) for b in levels]


def _means(blocks, rule):
    """how light each block of 4 x 4 dots is, in the colours of the rule: red, green and blue (of bumps, that are plain numbers: the first two). The steps between a block's two colours are mixed as the graphics card does it, before they become
    light: mixed as light, blocks with dark leaves on bright sand seemed 5 % lighter than they are"""
    first, second, dots = zip(*struct.iter_unpack('<HHI', blocks))
    count = [COUNT[d & 255] + COUNT[d >> 8 & 255] + COUNT[d >> 16 & 255] + COUNT[d >> 24] for d in dots]
    n, out = math.isqrt(len(first)), []
    for e in range(3 if rule else 2):
        of, flat = {c: max(0, min(1, _colour(c, rule)[e])) for c in {*first, *second}}, []
        for a, b, c in zip(first, second, count):
            p, q = of[a], of[b]
            r, s = ((2 * p + q) / 3, (p + 2 * q) / 3) if a > b else ((p + q) / 2, 0)
            if rule:
                p, q, r, s = LIGHT[int(4095 * p + .5)], LIGHT[int(4095 * q + .5)], LIGHT[int(4095 * r + .5)], LIGHT[int(4095 * s + .5)]
            flat.append(((c & 255) * p + (c >> 8 & 255) * q + (c >> 16 & 255) * r + (c >> 24) * s) / 16)
        out.append([flat[i:i + n] for i in range(0, n * n, n)])
    return out


def _even(flats, how, rule):
    """what has to be done to a picture so that nothing in it stands out: for red, green and blue and for each block of its largest size how many times as light it becomes (for bumps: how much is added to red and green).
    It goes through the widths of light and dark from wide to narrow: most of what is wide goes, and what is left of a width is nowhere much stronger than it usually is. Blades, stones and leaves are finer than that and stay"""
    n, out = len(flats[0]), []
    for rows in flats:
        mean, sizes = sum(map(sum, rows)) / (n * n), [rows]
        sizes += [_halves(sizes[0])]
        sizes += [_halves(sizes[1])]
        low = .25 * mean                                     # what is nearly black in one colour (grass has hardly any blue) must not count as a hole
        shown = (lambda v: math.log(v + low)) if rule else float
        last, go = [[shown(mean)] * n] * n, [[0.0] * n] * n
        for k, (far, many) in enumerate(WIDTHS):
            wide = _round(sizes[many // 2], round(far / many)) if far else sizes[0]
            if many > 1:                                     # back to the full size, softly
                wide = _round([[v for v in q for _ in range(many)] for q in wide for _ in range(many)], many // 2)
            now = [[shown(v) for v in q] for q in wide]
            usual, goes = math.sqrt(sum((v - w) ** 2 for q, r in zip(now, last) for v, w in zip(q, r)) / (n * n)) + 1e-9, how[k] if far else 0
            top = how[4 if far else 5] * usual * (1 - goes)
            go = [[g + (v - w) - top * math.tanh((v - w) * (1 - goes) / top) for g, v, w in zip(p, q, r)] for p, q, r in zip(go, now, last)]
            last = now
        if rule:                                             # the whole picture stays as light as it was
            go = [[math.exp(max(-.9, min(.9, -g))) for g in q] for q in go]
            k = mean * n * n / sum(v * g for q, r in zip(sizes[0], go) for v, g in zip(q, r))
            out.append([[g * k for g in q] for q in go])
        else:
            k = sum(map(sum, go)) / (n * n)
            out.append([[k - g for g in q] for q in go])
    return out


def _small(lights):
    """the blocks of a smaller size, out of how light each of its dots is: made anew, as the average of what the large picture became. The game's own small sizes are averages already, and a rule that makes leaves darker made these far too dark:
    rows of dark dots, seen from above. A block has two colours, its lightest and its darkest, and two steps between them: the dots take turns, and all together they are right"""
    n, out, left = len(lights[0]), bytearray(), 0.0
    rows = [[[12.92 * v if v <= .0031308 else 1.055 * max(0, v) ** (1 / 2.4) - .055 for v in q] for q in e] for e in lights]
    for y in range(0, n, 4):
        for x in range(0, n, 4):
            dots = [[v for q in e[y:y + 4] for v in q[x:x + 4]] for e in rows]
            light = [.3 * r + .59 * g + .11 * b for r, g, b in zip(*dots)]
            mid, t = sum(light) / 16, (.7548777 * (x // 4) + .5698403 * (y // 4)) % 1
            spread, up, down, two = sum((v - mid) ** 2 for v in light), max(light) - mid, min(light) - mid, [0, 0]
            for e, most, at in ((0, 31, 11), (1, 63, 5), (2, 31, 0)):
                m = sum(dots[e]) / 16
                k = sum((v - m) * (w - mid) for v, w in zip(dots[e], light)) / spread if spread > 1e-9 else 0
                for i, far in enumerate((up, down)):
                    two[i] |= int(min(most, max(0, (m + k * far) * most + (t + i * .5) % 1))) << at
            c, d = max(two), min(two)
            if c == d:
                c, d = (c, c - 1) if c else (1, 0)
            r, q = ([(v >> 11) / 31, (v >> 5 & 63) / 63, (v & 31) / 31] for v in (c, d))
            r, q = (.3 * v[0] + .59 * v[1] + .11 * v[2] for v in (r, q))
            steps, bits = (r, q, (2 * r + q) / 3, (r + 2 * q) / 3), 0
            for i, v in enumerate(light):
                v += max(-.03, min(.03, left))
                j = min(range(4), key=lambda j: abs(steps[j] - v))
                left = v - steps[j]
                bits |= j << 2 * i
            out += struct.pack('<HHI', c, d, bits)
    return bytes(out)


def _paint(blocks, rule, go):
    """new colours for blocks of 4 x 4 dots: two colours each and which dot lies where between them; the order of the two says how many steps there are, so it stays. go: from _even, for this size of the picture.
    Red and blue have 32 steps here, green 64, and most of what is to be done is less than one: so the blocks take turns in rounding up and down, and all together they are right"""
    out, n = bytearray(), len(go[0])
    if rule:
        go = [[[g ** (1 / 2.4) for g in q] for q in e] for e in go]
    go = [list(zip(*q)) for q in zip(*go)]                   # row after row, all colours of a block together

    def new(c, g, t):
        r, s, q = _colour(c, rule)
        if rule:
            r, s, q = ((r + .055) * g[0] - .055) * 31 + t, ((s + .055) * g[1] - .055) * 63 + t, ((q + .055) * g[2] - .055) * 31 + t
        else:
            r, s, q = (r + g[0]) * 31 + t, (s + g[1]) * 63 + t, q * 31 + .5
        return int(min(31, max(0, r))) << 11 | int(min(63, max(0, s))) << 5 | int(min(31, max(0, q)))
    for i, (a, b, dots) in enumerate(struct.iter_unpack('<HHI', blocks)):
        y, x = divmod(i, n)
        t = (.7548777 * x + .5698403 * y) % 1
        c, d = new(a, go[y][x], t), new(b, go[y][x], t)
        if a > b:
            if c == d:
                c, d, dots = (c, c - 1, 0) if c else (1, 0, 0x55555555)
            elif c < d:
                c, d, dots = d, c, dots ^ 0x55555555
        elif c > d:
            c, d, dots = d, c, dots ^ (~(dots >> 1) & 0x55555555)
        out += struct.pack('<HHI', c, d, dots)
    return bytes(out)


def _place(v, x):
    return sum((v >> (abs(s) - 1) & 1) << bit for bit, s in enumerate(ORDER) if (s > 0) == x and s)


def _laid(levels):
    """the sizes of the picture in the order the game reads them: the smallest ones share the first tile, then from small to big"""
    X, Y = [_place(x, True) for x in range(ACROSS)], [_place(y, False) for y in range(DOWN)]
    sides = [max(1, SIDE // 4 >> i) for i in range(SIZES)]
    small = next(i for i, n in enumerate(sides) if n <= ACROSS // 2 and n <= DOWN)
    first, rest = bytearray(TILE), []
    for i in range(small, SIZES):
        entry = 7 - (i - small)
        place = 16 << entry if entry > 6 else entry << 8
        x0, y0 = (8 * sum((place >> (9 + 2 * k) & 1) << k for k in range(6)), 4 * sum((place >> (8 + 2 * k) & 1) << k for k in range(6)))
        n = sides[i]
        for y in range(n):
            for x in range(n):
                at = _place(x + x0, True) | _place(y + y0, False)
                first[at:at + 8] = levels[i][(y * n + x) * 8:][:8]
    for i in reversed(range(small)):
        n = sides[i]
        wide = -(-n // ACROSS)
        size = bytearray(wide * -(-n // DOWN) * TILE)
        for y in range(n):
            for x in range(n):
                at = (y // DOWN * wide + x // ACROSS) * TILE + (X[x % ACROSS] | Y[y % DOWN])
                size[at:at + 8] = levels[i][(y * n + x) * 8:][:8]
        rest.append(bytes(size))
    return [bytes(first)] + rest


WIDE = [0, 0, 0, 0, 1, -1, 2, -2, -3, 3, -4, 4, -5, 5, -6, 6]                    # the same for the other form (BC7: blocks of 16 bytes, 64 x 64 of them in a tile of 64 KB)
CORNER = {32: (32, 0), 16: (0, 32), 8: (16, 0), 4: (0, 16), 2: (8, 0), 1: (4, 8)}  # where the small sizes lie in the first tile


def _laid_wide(levels):
    """the same for heights and bumps in the other form. The six smallest sizes share the first tile"""
    def place(v, x):
        return sum((v >> (abs(s) - 1) & 1) << bit for bit, s in enumerate(WIDE) if s and (s > 0) == x)
    X, Y, first, rest = [place(v, True) for v in range(64)], [place(v, False) for v in range(64)], bytearray(65536), []
    for i, blocks in enumerate(levels):
        n = max(1, SIDE // 4 >> i)
        wide, (right, down) = -(-n // 64), CORNER.get(n, (0, 0))
        size = first if n < 64 else bytearray(wide * wide * 65536)
        for y in range(n):
            for x in range(n):
                at = (y // 64 * wide + x // 64) * 65536 + (X[x + right & 63] | Y[y + down & 63])
                size[at:at + 16] = blocks[(y * n + x) * 16:][:16]
        if n >= 64:
            rest.insert(0, bytes(size))
    return [bytes(first)] + rest


def _picture(file, number, form):
    """where the picture stands in the game's file: its row, its number among the others, the sizes of the pieces it is read in"""
    with open(file, 'rb') as f:
        kind, many, room = struct.unpack('<4sIQ', f.read(16))
        if kind != b'RDS5' or not 3 <= many <= 4000000:
            raise other_form('the file with the pictures of the ground')
        rows = struct.unpack('<%dQ' % many, f.read(8 * many))
        f.seek((24 + (many - 1) * 8 + 255) // 256 * 256)
        kind, _, count, _ = struct.unpack('<4sIII', f.read(16))
        if kind != b'ETPF' or not count < 1000000:
            raise other_form('the file with the pictures of the ground')
        records, keys = f.read(16 * count), struct.unpack('<%dQ' % count, f.read(8 * count))
    if number not in keys:
        raise other_form('a picture of the ground')
    i = keys.index(number)
    row = records[16 * i:16 * i + 16]
    a, b, c = struct.unpack_from('<III', row)
    if ((a & 0x3FFF) + 1, (a >> 14 & 0x3FFF) + 1, (a >> 28) + (b & 7), b >> 3 & 0x7F, b >> 23) != (SIDE, SIDE, SIZES, form, 4 if form != ASIS else 0):
        raise other_form('a picture of the ground')
    at, need, pieces = (c & 0x1FFFFF) * 4096, _room() if form != ASIS else 22 * 65536, []
    starts = [(v >> 30 & 0x3FFFFF) * 4096 for v in rows]
    if at not in starts:
        raise other_form('a picture of the ground')
    k = starts.index(at)
    while sum(pieces) < need:
        pieces.append(starts[k + 1] - starts[k])
        k += 1
    if sum(pieces) != need:
        raise other_form('a picture of the ground')
    return row, i, pieces


def _room():
    sides = [SIDE // 4 >> i for i in range(SIZES) if SIDE // 4 >> i > ACROSS // 2]
    return TILE * (1 + sum(-(-n // ACROSS) * -(-n // DOWN) for n in sides))


def _sizes(game, pool, number, form):
    """a picture out of the game: its row, the sizes of its pieces, and its blocks, size after size"""
    if not os.path.isfile(pool):
        raise other_form('the file with the pictures of the ground')
    row, i, pieces = _picture(pool, number, form)
    with tempfile.TemporaryDirectory() as t:
        game._run('ttpf', 'export', pool, t, '--format', 'dds', '--index', str(i))
        found = [f for f in os.listdir(t) if f.endswith('.dds')]
        if len(found) != 1:
            raise other_form('a picture of the ground')
        with open(os.path.join(t, found[0]), 'rb') as f:
            d = f.read()
    want = [max(1, SIDE // 4 >> i) ** 2 * (16 if form == ASIS else 8) for i in range(SIZES)]
    at, levels = len(d) - sum(want), []
    if d[:4] != b'DDS ' or at not in (128, 148):
        raise other_form('a picture of the ground')
    for n in want:
        levels.append(d[at:at + n])
        at += n
    return row, pieces, levels


def make(game, name, file, look=None):
    """writes one picture (a name of PICTURES) as it shall be into this file"""
    look, (number, book), ground, part = look or LOOK, PICTURES[name], *(name + '-').split('-')[:2]      # the paint asks for this number
    other, rule = LOOKS[look][1] if ground == 'leaves' else None, None if part else LOOKS[look][0] if ground == 'leaves' else RULE[ground]
    which = (look if other else 'palm') if ground == 'leaves' else ground
    there, book_there = other[('', 'heights', 'bumps').index(part)] if other else (number, book)          # and this picture of the game is shown
    form = KIND if rule else BUMPS if part == 'bumps' and not other else ASIS
    row, pieces, levels = _sizes(game, os.path.join(game.s.game, POOL % book_there), there, form)
    whole, levels = levels[0], _moved(levels, MOVES.get(which, ()), 16 if form == ASIS else 8)
    if form != ASIS:
        flats, new = _means(levels[0], rule), []
        go, (many, near) = _even(flats, EVEN[name], rule), NEAR.get(which + name[len(ground):], (0, None))
        near = _even(flats, near, rule) if many else go
        if rule and (ground != 'leaves' or look == 'now'):   # as light and of the same colour as the plain picture, all together: what was covered or calmed is made good
            much = [sum(map(sum, a)) / sum(map(sum, b)) for a, b in zip(_means(whole, RULE[ground]), flats)]
            go, near = [[[[v * k for v in q] for q in e] for e, k in zip(g, much)] for g in (go, near)]
        light = [[[[v * k for v, k in zip(*q)] for q in zip(*e)] for e in zip(flats, g)] for g in (go, near)] if rule else (None, None)      # how light each block of the largest size becomes: as large as a dot of the third
        for i, blocks in enumerate(levels):
            g, there = (near, light[1]) if i < many else (go, light[0])
            if rule and i > 1:
                new.append(_small(there))
                light = [[_halves(e) for e in q] for q in light]
                continue
            if rule and i:                                   # the second size: as light as the largest one is there
                g = [[[max(.3, min(3, w / max(1e-4, v))) for v, w in zip(*q)] for q in zip(e, _halves(f))] for e, f in zip(_means(blocks, rule), there)]
            new.append(_paint(blocks, rule, g))
            go, near = [_halves(e) for e in go], [_halves(e) for e in near]
        levels = new
    _write(file, number, POOL % book, row, pieces, b''.join(_laid(levels) if form != ASIS else _laid_wide(levels)))


def road(game, name, file):
    """writes one of the pictures of ROADS into this file"""
    number, book, form = ROADS[name]
    row, pieces, levels = _sizes(game, os.path.join(game.s.game, PROPS % book), number, form)
    _write(file, number, PROPS % book, row, pieces, b''.join(_laid(levels)))


def _write(file, number, book, row, pieces, data):
    head, row = bytearray(512), bytearray(row)
    struct.pack_into('<I', row, 8, struct.unpack_from('<I', row, 8)[0] & ~0x1FFFFF)      # the plugin finds a place of its own for it
    head[:24] = struct.pack('<4sIIIQ', b'DGTX', 2, 1, 65536, number)
    head[24:40] = row
    struct.pack_into('<II%dI' % len(pieces), head, 40, len(data), len(pieces), *pieces)
    struct.pack_into('<H', head, 176, len(book))
    head[178:178 + len(book)] = book.encode('ascii')
    os.makedirs(os.path.dirname(os.path.abspath(file)), exist_ok=True)
    with open(file + '.new', 'wb') as f:
        f.write(head + data)
    os.replace(file + '.new', file)


def contents(game, home):
    for book in sorted({b for _, b in PICTURES.values()}):
        _contents(game, home, POOL % book)


def _contents(game, home, book):
    """vise-textures wants to read the table of contents of the picture file in <the folder that holds the door>\\game\\data. This writes only that table there (0.1 MB), into a file that says it is as big as
    the game's own: Windows keeps no room for the empty rest. So nothing there leads into the person's game. A game that lies there for real stays as it is"""
    pool, to = os.path.join(game.s.game, book), os.path.join(home, 'game', book)
    size = os.path.getsize(pool)
    with open(pool, 'rb') as f:
        many = struct.unpack('<4sI', f.read(8))[1]
        head = (24 + (many - 1) * 8 + 255) // 256 * 256
        f.seek(head + 8)
        count = struct.unpack('<I', f.read(4))[0]
        f.seek(0)
        table = f.read(head + 16 + 24 * count)
    if os.path.exists(to):
        with open(to, 'rb') as f:
            if os.path.getsize(to) == size and f.read(len(table)) == table:
                return
        if os.path.exists(os.path.join(home, 'game', 'game_scarlett_master.exe')):
            return
    os.makedirs(os.path.dirname(to), exist_ok=True)
    with open(to + '.new', 'wb') as f:
        k, n, at = ctypes.WinDLL('kernel32'), ctypes.c_uint32(), msvcrt.get_osfhandle(f.fileno())
        k.DeviceIoControl.argtypes = [ctypes.c_void_p, ctypes.c_uint32] + [ctypes.c_void_p, ctypes.c_uint32] * 2 + [ctypes.c_void_p] * 2
        k.SetFilePointerEx.argtypes, k.SetEndOfFile.argtypes = [ctypes.c_void_p, ctypes.c_int64, ctypes.c_void_p, ctypes.c_uint32], [ctypes.c_void_p]
        f.write(table)
        f.flush()
        # "keep no room for what is empty", then the end far behind the table (Python's own way would write zeros)
        if not (k.DeviceIoControl(at, 0x900C4, None, 0, None, 0, ctypes.byref(n), None) and k.SetFilePointerEx(at, size, None, 0) and k.SetEndOfFile(at)):
            raise Trouble('The small files for the green ground could not be made. The drive of AtlasVI must be an NTFS drive.')
    os.replace(to + '.new', to)


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if a != '--roads']
    if not 1 <= len(args) <= 2:
        raise SystemExit(__doc__)
    try:
        g = Game(settings.Settings(settings.find_ini(*args[1:])), sizes.Sizes(), None)
        for n, write in [(n, road) for n in ROADS] if '--roads' in sys.argv else [(n, make) for n in PICTURES]:
            write(g, n, os.path.join(args[0], n + '.dgtex'))
        print('Done: ' + args[0])
    except Trouble as e:
        raise SystemExit('Stopped: %s' % e)
