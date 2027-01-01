"""pieces.py: one ground piece, and one file of them. Every piece hangs at sea level and is a grid: the two small sizes 64 x 64 squares, the three big ones 128 x 128."""
import ctypes
import functools
import hashlib
import json
import os
import struct

import sharp
from formats import GFX, PUT, SYS, U, resource, short

HERE = os.path.dirname(os.path.abspath(__file__))
SKIRT = {'lod': 5, 'slod': 9, 'slod2': 18, 'slod3': 32, 'slod4': 60}      # how far the edge of a piece hangs down, so that no gap shows beside a coarser one
V, I, FL, D = ctypes.c_void_p, ctypes.c_int, ctypes.c_float, ctypes.c_double


@functools.lru_cache(None)
def fast():
    """the quick part of the work (fast\\*.cpp)"""
    d = ctypes.CDLL(os.path.join(HERE, 'fast', 'fast.dll'))
    C = ctypes.c_char_p
    d.ground_grid.argtypes = [V, V] + [I] * 8 + [D] * 3 + [FL, D, D] + [V, V, V, ctypes.c_int64, V, ctypes.c_int64, V, V, V]
    d.ground_shade.argtypes = [V, I, V, D, D, I, FL, V, I]
    d.ground_bend.argtypes = [V, I, V, D, D, FL]
    d.part_land.argtypes, d.part_land.restype = [V, V, I, I, I, I, FL, I, V, C, I, V, C], FL
    d.count_points.argtypes, d.count_points.restype = [I, C, I, V], None
    d.solids.argtypes = [V, V, I, I, D, D, C, ctypes.c_wchar_p, ctypes.c_wchar_p, ctypes.c_wchar_p]
    d.map_square.argtypes = [V] * 4
    d.part_lakes.argtypes, d.part_lakes.restype = [V, I, I, I, I, I, V], None
    d.set_mouths.argtypes, d.set_mouths.restype = [V, I], None
    d.ground_rock.argtypes = [V, I, V, ctypes.c_int64, V, ctypes.c_int64, D, D, V, V] + [I] * 4 + [D, I, I, I, D, V, V, ctypes.c_int64, V]
    d.rock_under.argtypes, d.rock_under.restype = [V, V, I, I, I, I, D, I, V, I, V], None
    d.loose_mesh.argtypes = [I, V, V, V, V, V, I, V, V, V, V, ctypes.c_int64, V, ctypes.c_int64, V, V, V]
    d.plant_row.argtypes, d.plant_row.restype = [C, I, V, V, FL, I, I, ctypes.c_uint64, ctypes.c_uint32, V, V, V], None
    d.plants_sort.argtypes = [C, I, V, C, I, D, D, I, I, I, V, V]
    d.plants_quarters.argtypes, d.plants_quarters.restype = [C, I, FL, FL, V, V], None
    d.plants_far.argtypes = [C, V, I, V, D, D, I, I, I, I, I, V, V, V]
    d.plant_pictures.argtypes, d.plant_pictures.restype = [C, I, V, V, V], None
    return d


class System(bytearray):
    """the first part of a model, with the lists of its pointers if they are not the shell's (a piece with rock has more parts)"""
    own = big = None


class Maker:
    """makes pieces out of the moulds in a folder"""

    def __init__(self, moulds, flat):
        def read(n):
            with open(os.path.join(moulds, n), 'rb') as h:
                return h.read()
        self.system, self.head = sharp.right(read('piece.bin')), read('head.bin')
        q = json.loads(read('piece.json'))
        self.at, self.own, self.big, self.order, self.flags, self.last = (q[k] for k in ('at', 'own', 'big', 'order', 'flags', 'last'))
        self.ids, self.d, self.flat, self.kept = (I * 23)(*q['ids']), fast(), (FL * 1)(flat), {}
        self.rock = None                                           # rock.Rock for this block, if the plan has rock
        self.soft = (FL * len(q['soft']))(*q['soft']) if q.get('soft') else None      # moulds from before the soft greens have none: their pieces stay as they were
        self.sand, self.points, self.index = (ctypes.c_uint8 * 4)(0, 0, 0, 255), (ctypes.c_uint8 * (4 << 20))(), (ctypes.c_uint8 * (2 << 20))()

    def _fill(self, level, x, y, wide, high, land):
        n = 64 if level in ('lod', 'slod') else 128
        heights, paints, w, h, x0, y0 = land or (self.flat, self.sand, 1, 1, x, y)
        o, off, q = (I * 6)(), (I * 9)(), (FL * 6)()
        u, v = (x, -y) if land else (x % 512, 512 - y % 512)      # where the ground's pictures begin: on land everywhere at the same place of the world (one of them does not fit into 512 m and showed a straight cut there)
        k = self.d.ground_grid(heights, paints, w, h, x - x0, y - y0, n, n, wide // n, high // n, x + wide / 2 - x0, y + high / 2 - y0, 0.0, SKIRT[level], u, v, self.head, self.ids, self.points, len(self.points), self.index, len(self.index), o, off, q)
        if k <= 0:
            raise ValueError('a piece of ground could not be made (%d)' % k)
        # the untouched sea floor too: AtlasVI raises land out of it while the game runs, and its light would count twice
        if self.soft and self.d.ground_shade(self.points, k, off, x + wide / 2, y + high / 2, wide // n, self.flat[0], self.soft, len(self.soft)) != k:
            raise ValueError('the greens of a piece of ground could not be made')
        # an older map has no soft light, but its pictures shall not stand in rows either. Its flat pieces are used again every 512 m and stay straight, as the sea bed of a bent piece does (bend.hpp)
        if land and not self.soft and self.d.ground_bend(self.points, k, off, x + wide / 2, y + high / 2, self.flat[0]) != k:
            raise ValueError('the pictures of a piece of ground could not be laid')
        if land and self.rock:                                     # where the piece has rock, that is a part of its own
            got = self.rock.cut(o, off, q, x + wide / 2, y + high / 2, wide // n)
            if got:
                return got
        return self.finish(o, off, q)

    def finish(self, o, off, q, box=None):
        """the points and triangles that lie ready, in the shell. box: how big the model says it is, if that is not the size of its points"""
        P, T = ctypes.string_at(self.points, o[4]), ctypes.string_at(self.index, o[5])
        S, at, low, high_ = bytearray(self.system), self.at, q[:3], q[3:]
        graphics = bytes(256) + P
        graphics += bytes(-len(graphics) % 256)
        second = len(graphics)
        graphics += T
        graphics += bytes(-len(graphics) % 16)
        for e, a in zip(self.order, off):
            PUT('<I', S, at['format'] + 4 * e, a)
        PUT('<I', S, at['format'] + 0x138, o[0] << 10 | self.flags)
        PUT('<I', S, at['points'] + 8, len(P) // 4)
        PUT('<Q', S, at['points'] + 24, GFX + 256)
        PUT('<I', S, at['index'] + 8, len(T) // 4)
        PUT('<Q', S, at['index'] + 24, GFX + second)
        PUT('<II', S, at['desc'] + 8, o[1] | o[2] << 16, o[3] << 8 | self.last)
        PUT('<Q', S, at['part'] + 0x30, struct.unpack('<Q', hashlib.blake2b(P + T, digest_size=8).digest())[0] & ~0xFF)
        PUT('<8f', S, at['box'], *low, low[0], *high_, high_[0])
        low, high_ = box or (low, high_)
        mid = [(a + b) / 2 for a, b in zip(low, high_)]
        PUT('<4f', S, 0x20, *mid, sum((a - b) ** 2 for a, b in zip(mid, high_)) ** .5)
        PUT('<3f', S, 0x30, *low)
        PUT('<3f', S, 0x40, *high_)
        S[at['pages'] + 8], S[at['pages'] + 9] = 1, 1 if len(graphics) <= 65536 else 2
        return bytes(S), graphics

    def body(self, name, level, x, y, wide, high, land=None):
        """one piece, x and y = its south-west corner in the world: its two parts. land: None = the flat sea bed, else (heights, paints, their width and height, the world's x and y of their first point)"""
        key = (level, wide, high, x % 512, y % 512)
        again = land is None and not self.soft                     # flat pieces repeat every 512 m; those with soft light do not: their pictures lie at their own place of the world
        got = self.kept.get(key) if again else None
        if got is None:
            got = self._fill(level, x, y, wide, high, land)
            if again:
                self.kept[key] = got
        S, n, other = System(got[0]), (name + '.#dr').encode(), got[2] if len(got) > 2 else None
        assert len(n) < 32
        S[self.at['name']:self.at['name'] + 32] = n.ljust(32, b'\0')
        if other:
            S.own, S.big = other['own'], other['big']
            if len(n) < 26:
                S[self.at['name'] + 26:self.at['name'] + 32] = other['mark']
        return S, got[1]

    def file(self, models, lone=False):
        """the bytes of a file: [(name, body)] -> one model by itself, or a dictionary: its head, the names' numbers in their order, then one whole model after the other with its pointers moved along"""
        if lone:
            (_, (S, G)), = models
            return resource(S, G, 0xB, 1)
        models = sorted(models, key=lambda e: short(e[0]))
        n, S, G = len(models), bytearray(0x40), bytearray()
        PUT('<Q', S, 8, SYS + 0x40)
        PUT('<Q', S, 0x18, 1)
        S += bytes(32)
        numbers = len(S)
        S += b''.join(struct.pack('<I', short(m)) for m, _ in models)
        S += bytes(-len(S) % 16)
        ways = len(S)
        S += bytes(8 * n)
        S += bytes(-len(S) % 16)
        PUT('<QHHI', S, 0x20, SYS + numbers, n, n, 0)
        PUT('<QHHI', S, 0x30, SYS + ways, n, n, 0)
        for k, (_, (s, g)) in enumerate(models):
            S += bytes(-len(S) % 16)
            G += bytes(-len(G) % 256)
            at, far = len(S), len(G)
            for e in getattr(s, 'big', None) or self.big:
                PUT('<Q', s, e, U('<Q', s, e)[0] + far)
            for e in getattr(s, 'own', None) or self.own:
                PUT('<Q', s, e, U('<Q', s, e)[0] + at)
            PUT('<Q', s, 8, 0)                              # only the dictionary itself has a map of its pages
            PUT('<Q', S, ways + 8 * k, SYS + at)
            S += s
            G += g
        S += bytes(-len(S) % 16)
        G += bytes(-len(G) % 16)
        S[0x48], S[0x49] = 1 if len(S) <= 65536 else 2, 1 if len(G) <= 65536 else 2
        return resource(S, G, 0xB, 1)
