"""How high the world is, as the game's own lists have it: 512 m tiles with 64 x 64 highest and lowest points, and one rough list of the whole map."""
import math
import os

import out
import sea
from game import other_form

LOWEST, STEP = -302.0, 706 / 255      # what 0 means, and one step, in metres (heights are one byte each)
SEA_TOP = 110                         # the top of the waves, in those steps
HEAD, POINTS = 556, 64 * 64
TILES = 'levels/americas/terrain/heightmap'


def low():
    return max(0, math.floor((sea.DEPTH - LOWEST) / STEP))


def tiles(game, world):
    d = game.take('levels.rpf', TILES)
    n = 0
    for f in sorted(os.listdir(d)):
        with open(os.path.join(d, f), 'rb') as h:
            b = h.read()
        if len(b) != HEAD + 2 * POINTS:
            continue
        out.stream(world, f.split('.')[0] + '.zhdat', b[:HEAD] + bytes([SEA_TOP]) * POINTS + bytes([low()]) * POINTS)
        n += 1
    if not n:
        raise other_form('the list of heights')
    return n


def rough(game, world):
    name = 'data/levels/americas/fallback_heightmap.dat'
    b = game.file('common.rpf', name)
    across, down = 144, 164
    start = 44 + 8 * down
    if len(b) < start + 2 * across * down:
        raise other_form('the rough list of heights')
    b = b[:start] + bytes([SEA_TOP]) * (across * down) + bytes([low()]) * (across * down) + b[start + 2 * across * down:]
    return out.setting(world, name, b)


STEPS = [('how high the world is, tiles', tiles), ('how high the world is, rough list', rough)]
