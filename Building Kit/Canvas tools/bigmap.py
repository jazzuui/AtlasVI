"""The big map and the small one in the corner: 3D pieces of 1024 m, painted by number. Every piece of the game's land is taken out, every square gets
flat open sea, and ten more columns of sea come in the east, where the canvas has room that the game does not use."""
import os
import models
import names
import out

PACK = 'levels/americas/map/minimap'
SIDE = 1024
SETS = ('3d01_water_std', '3d01_terrain_std', '3d01_buildings_std', '3d01_buildings_ind', '3d01_routes_std', '3d01_reflections')
WATER, LAYER = SETS[0], 'maptile_3d01_water_std'
WEST, EAST, SOUTH, NORTH = -14, 16, -11, 12        # the squares of the map
GAME_EAST = 6                                      # the game's own map ends here
OPEN_SEA = bytes((40, 0, 0, 40))                   # the paint of the deepest water
LEVEL = -40.3                                      # where the game's own sea lies on this map, in metres
SEEN = 90000.0                                     # the game's own 9,998 m are too few for a map that zooms out this far
MODEL_SQUARE = (-4, 7)                             # a square of the game with a plain piece of water: the new squares are made from it


def name(x, y, which):
    return 'minimap_%s%s_%s' % ('n%02d' % (y + 1) if y >= 0 else 's%02d' % -y, 'e%02d' % (x + 1) if x >= 0 else 'w%02d' % -x, which)


def flat(x, y):
    """a square of sea: its points and triangles"""
    n, s = 4, SIDE // 4
    points, triangles, at = [], [], {}

    def point(i, j):
        if (i, j) not in at:
            at[i, j] = len(points)
            points.append((x * SIDE + s * i, y * SIDE + s * j, LEVEL))
        return at[i, j]
    for j in range(n):
        for i in range(n):
            a, b, c, d = point(i, j), point(i + 1, j), point(i + 1, j + 1), point(i, j + 1)
            triangles += [(a, b, c), (a, c, d)]
    return points, triangles


def empty(f, square):
    """takes everything out of a file; the layer for the water becomes flat sea if a square is given"""
    for m in f.models():
        f.seen_from(m, SEEN)
        if not m.name.startswith('maptile'):       # a single house or a tree
            f.hide(m)
        elif m.name == LAYER and square:
            f.replace(m, *flat(*square), OPEN_SEA)
        else:
            x, y = (m.low[0] + m.high[0]) / 2, (m.low[1] + m.high[1]) / 2
            f.replace(m, [(x, y, -60.0), (x + .5, y, -60.0), (x, y + .5, -60.0)], [(0, 1, 2)], OPEN_SEA)


def pieces(game, world):
    d = game.take('levels.rpf', PACK)
    squares = [(x, y) for x in range(WEST, EAST + 1) for y in range(SOUTH, NORTH + 1)]
    known = {names.file(name(x, y, w)): (x, y) for x, y in squares for w in SETS}
    model, done, n = os.path.join(d, names.file(name(*MODEL_SQUARE, WATER))), set(), 0
    for f in sorted(os.listdir(d)):
        if not models.is_list(os.path.join(d, f)):
            continue
        q = models.File(os.path.join(d, f))
        water = [m for m in q.models() if m.name == LAYER]
        square = water and (known.get(f) or tuple(int((a + b) / 2 // SIDE) for a, b in zip(water[0].low[:2], water[0].high[:2])))
        if f in known and water:
            done.add(square)
        empty(q, square)
        out.stream(world, f + '.zdd', q.data())
        n += 1
    for s in squares:
        if s not in done:
            q = models.File(model)
            empty(q, s)
            out.stream(world, name(*s, WATER) + '.zdd', q.data())
            n += 1
    return n


STEPS = [('the big map', pieces)]
