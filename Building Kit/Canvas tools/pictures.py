"""Pictures of the whole map that the game shades and paints the far view with: flat ground, no towns, open-sea waves everywhere."""
import os
import struct

import book
import out
import sea
from game import other_form

BLACK = {95: bytes([3]) + bytes(15)}       # nothing at all, in the kind of picture that cannot hold plain zeros


def ground(game, world):
    """the two height pictures (the far haze is painted from them)"""
    d = game.take('textures.rpf', 'textures/heightmaps')
    piece = struct.pack('<H', round((sea.DEPTH + 302) * 65535 / 706))
    for f, name in (('terrainheight', 'terrainheight'), ('hash_03d53dd9260fd29d', 'terrainheightwithbuildings')):
        b = book.Book(os.path.join(d, f))
        b.fill(b.pictures[0], piece)
        out.stream(world, name + '.ztd', b.data())
    return 2


def waves(game, world):
    """how rough, how high and how clear the sea is, and where waves break: everywhere what the game has most often, the open sea"""
    for inner, f, name in (('levels/americas/water/ocean_control_maps', 'hash_49965e000f219bab', 'ocean_control_maps'),
                           ('levels/americas/water/shorewave/shorewave', 'hash_fbdb586b429cd6a4', 'shore_wave_placement_set1_gfb')):
        b = book.Book(os.path.join(game.take('levels.rpf', inner), f))
        for p in b.pictures:
            b.fill(p, b.usual(p))
        out.stream(world, name + '.ztd', b.data())
    return 2


def light(game, world):
    """the ground for haze and shadows, what stands on it, and the glow of the towns at night: nothing"""
    names = {'light_pollution_map', 'height_occlusion_map', 'fogbaseheightmap', 'lightocclusionbaseheightmap'}
    b = book.Book(os.path.join(game.take('textures.rpf', 'textures/graphics'), 'graphics'), names)
    if len(b.pictures) != 4:
        raise other_form('the picture for haze and shadows')
    for p in b.pictures:
        b.fill(p, BLACK.get(p.fmt, bytes(p.piece)))
    out.stream(world, 'graphics.ztd', b.data())
    return 1


STEPS = [('flat ground for the far view', ground), ('the waves of the open sea', waves), ('haze, shadows and night glow', light)]
