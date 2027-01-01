"""The sea of an empty canvas: one colour, one depth, everywhere. Every file is painted into a copy of the game's own file of that name."""
import os
import re
import struct

import book
import out
from game import other_form

DEPTH = -70.0        # the sea bed of the canvas, in metres
SQUARES_EAST = 17    # the game's sea pictures cover its own land; this many squares of 512 m further east they cover the canvas
WATER = (-19456, -17408, 11264, 17408)      # the piece of sea: west, south, east, north; beyond it the game makes sea by itself
COLOUR = 'textures/waterfogatlas/waterfogatlas'
DEEP = 'levels/americas/watersystemheightmap/watersystemheightmap'


def colour(game, world):
    """what the water looks like: the game's own colour for the open sea in every square and in the two pictures of the whole sea"""
    d = game.take('textures.rpf', COLOUR)
    b = book.Book(os.path.join(d, 'waterfogatlas-fallback'))
    sea = {p.name: b.plain(p) for p in b.pictures}
    if len(sea) != 2 or not all(sea.values()):
        raise other_form('the picture of the open sea')
    tiles = sorted(f for f in os.listdir(d) if re.fullmatch(r'waterfogatlas-\d+', f))
    data = {}
    for f in tiles:
        b = book.Book(os.path.join(d, f))
        if b.system not in data:
            for p in b.pictures:
                b.fill(p, sea[p.name])
            data[b.system] = b.data()
        out.stream(world, f + '.ztd', data[b.system])
    out.stream(world, 'waterfogatlas-fallback.ztd', book.Book(os.path.join(d, 'waterfogatlas-fallback')).data())
    whole = 0
    for f in sorted(os.listdir(d)):
        b = book.Book(os.path.join(d, f))
        p = b.pictures[0]
        if p.name in ('waterfogatlas_gfb', 'waterfogatlas_gfb2'):
            b.fill(p, sea['waterfog2' if p.name.endswith('2') else 'waterfog'])
            out.stream(world, p.name + '.ztd', b.data())
            whole += 1
    if whole != 2:
        raise other_form('the picture of the whole sea')
    return len(tiles) + 3


def depth(game, world):
    """how deep the water is: the same everywhere. Only squares the game has itself; elsewhere the picture of the whole sea counts"""
    d = game.take('levels.rpf', DEEP)
    piece = struct.pack('<H', round(DEPTH * 40) + 32768)
    n, data = 0, {}
    for f in sorted(os.listdir(d)):
        b = book.Book(os.path.join(d, f))
        p = b.pictures[0]
        tile = re.fullmatch(r'watersystemheightmap-\d+', f)
        if not tile and p.name != 'watersystemheightmap_gfb':
            continue
        if b.system not in data:
            b.fill(p, piece)
            data[b.system] = b.data()
        out.stream(world, (f if tile else p.name) + '.ztd', data[b.system])
        n += 1
    return n


def frames(game, world):
    """where the sea pictures lie: three lists of the game with another starting point"""
    n = 0
    for f in ('watersystemheightmap.meta', 'waterfogatlas_gridinfo.meta', 'waterfogatlas_gridinfo2.meta'):
        f = 'data/levels/americas/water/' + f
        s = game.file('common.rpf', f).decode('utf-8')
        m = re.findall(r'<origin x="(-?[\d.]+)"', s)
        if len(m) != 1:
            raise other_form('a list of the sea')
        s = s.replace('<origin x="%s"' % m[0], '<origin x="%.1f"' % (float(m[0]) + 512 * SQUARES_EAST))
        n += out.setting(world, f, s.encode('utf-8'))
    return n


def water(game, world, east=0):
    """where there is water at all: one big piece of sea instead of the game's 2,600 pieces of sea, lakes and rivers. east: so many squares of 512 m farther east lies the grid of its pictures"""
    u, first, size = struct.unpack_from, 0x30, 44
    b = game.file('levels.rpf', 'levels/americas/water')
    n = u('<I', b, 12)[0] // size
    best = None
    for i in range(n):
        q = b[first + size * i:first + size * (i + 1)]
        x0, y0, x1, y1 = u('<4h', q)
        if q[28] == 0 and .15 <= u('<f', q, 24)[0] <= .5 and (best is None or (x1 - x0) * (y1 - y0) > best[0]):      # a full rectangle at sea level
            best = (x1 - x0) * (y1 - y0), q[8:]
    if best is None:
        raise other_form('the list of the water')
    pieces = struct.pack('<4h', WATER[0] + 512 * east, WATER[1], WATER[2] + 512 * east, WATER[3]) + best[1] + (bytes(8) + best[1]) * (n - 1)
    return out.data(world, 'levels/americas/water', b[:first] + pieces + b[first + size * n:])


STEPS = [('the colour of the sea', colour), ('the depth of the sea', depth), ('where the sea pictures lie', frames), ('the water itself', water)]
