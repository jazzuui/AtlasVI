"""coast.py: the sea round any land: turquoise shallows, how deep it is, calm water at the shores, waves that roll in on the beaches, and the places of a plan where the sea is calm, coloured or rough.

The sea's pictures lie in 32 x 66 squares like the game's own, but 768 m wide instead of 512: the same files and numbers cover 24.6 x 50.7 km. fast\\sea.cpp works out every dot, this file puts them into the game's files.
colours.bin: 17 x 17 x 17 picked colours and what the water must get so that one sees them (the sky lies on the sea too), measured in the game."""
import array
import collections
import ctypes
import json
import math
import os
import random
import re
import struct

import place
from formats import Trouble, resource
from pieces import fast

HERE = os.path.dirname(os.path.abspath(__file__))
X0, Y0, SIZE, TOP, SQUARE = -10240, -11264, 24576, 26368, 768      # as in fast\sea.cpp: the land it knows, the north edge of the squares, one square
GRID = X0 + 16 * SQUARE, TOP - 33 * SQUARE                         # the middle of all squares
EDGES = -19456, 11264                                              # from where to where the game's own sea lies, west to east; beyond it there is only a flat colour
COLOUR = 'textures.rpf', 'textures/waterfogatlas/waterfogatlas'
DEEP = 'levels.rpf', 'levels/americas/watersystemheightmap/watersystemheightmap'
WAVES = 'levels.rpf', 'levels/americas/water/shorewave/shorewave'
STRONG = 'levels.rpf', 'levels/americas/water/ocean_control_maps'
SETS = {'waterfogatlas': 'fog', 'watersystemheightmap': 'deep', 'shorewave': 'beach'}      # the small pictures, one for each square
SMALL = re.compile(r'(waterfogatlas|watersystemheightmap|shorewave)-(\d+)\.ztd')
KIND = {'calm': 0, 'colour': 1, 'waves': 2}
BEACH = {'own': -1, 'none': 0, 'small': 1, 'normal': 2, 'big': 3}
EMPTY = bytes((0, 128, 0, 128)) * 65536                            # a square without beach waves
POOLS, SHARE = 2600, 70                                            # so many pieces of lakes the file of the water has room for, beside the sea; and so many of them the game takes in one square of 512 m
OURS = 0x2A5                                                       # the last bits of a lake's height, far less than a centimetre: by them AtlasVI knows its own lakes in the game's list
#       metres from the beach, the glow (red, green, blue), the dimming of each metre
RAMP = [(-1e9, (.0022, .0185, .0165), (.40, .052, .042)), (0, (.0024, .0215, .0190), (.40, .050, .038)), (140, (.0022, .0205, .0190), (.42, .048, .034)), (520, (.0014, .0150, .0162), (.46, .047, .030)),
        (1300, (.0009, .0095, .0125), (.36, .037, .024)), (3200, (.00035, .0024, .0042), (.09, .014, .011)), (6000, (.0001, .0004, .0010), (.0080, .0066, .0066)), (1e9, (.0001, .0004, .0010), (.0080, .0066, .0066))]


# ---- once: the moulds
def moulds(take, Book, folder):
    """take(archive, pack) -> the folder with an unpacked pack; Book: the reader of picture files. Keeps the head of one file of each kind and the order in which the game stores its dots"""
    def named(where, picture):
        d = take(*where)
        for f in sorted(os.listdir(d)):
            if not SMALL.fullmatch(f.split('.')[0] + '.ztd'):
                b = Book(os.path.join(d, f))
                if b.pictures[0].name == picture:
                    return b
        raise Trouble('A picture of the sea was not found in your game (%s).' % picture)

    def first(where, start):
        d = take(*where)
        f = [n for n in os.listdir(d) if SMALL.fullmatch(n.split('.')[0] + '.ztd')]
        want = start + '-1300'
        return Book(os.path.join(d, next((n for n in f if n.split('.')[0] == want), min(f))))
    strong = Book(os.path.join(take(*STRONG), 'hash_49965e000f219bab'))
    books = {'fog': first(COLOUR, 'waterfogatlas'), 'fog0': named(COLOUR, 'waterfogatlas_gfb'), 'fog1': named(COLOUR, 'waterfogatlas_gfb2'), 'deep': first(DEEP, 'watersystemheightmap'), 'deep0': named(DEEP, 'watersystemheightmap_gfb'),
             'beach': first(WAVES, 'shorewave'), 'beach0': Book(os.path.join(take(*WAVES), 'hash_fbdb586b429cd6a4')), 'strong': strong}
    table = {}
    for kind, b in books.items():
        with open(os.path.join(folder, 'sea-%s.bin' % kind), 'wb') as h:
            h.write(b.system)
        table[kind] = dict(size=len(b.graphics), pictures=[])
        for p in b.pictures:
            if kind == 'strong' and p.name != 'ocean_wave_control':
                continue
            order = 'order-%dx%d-%d.bin' % (p.across, p.down, p.piece)
            if not os.path.exists(os.path.join(folder, order)):
                with open(os.path.join(folder, order), 'wb') as h:
                    h.write(array.array('I', (a // p.piece for a in p._places())).tobytes())
            table[kind]['pictures'].append((p.name, p.at, p.size, p.piece, order))
    with open(os.path.join(folder, 'sea.json'), 'w') as h:
        json.dump(table, h)


class Files:
    """makes the loose picture files of the sea out of the moulds"""

    def __init__(self, folder):
        self.folder, self.kept, self.d = folder, {}, fast()
        with open(os.path.join(folder, 'sea.json')) as h:
            self.table = json.load(h)

    def _read(self, name):
        if name not in self.kept:
            with open(os.path.join(self.folder, name), 'rb') as h:
                self.kept[name] = h.read()
        return self.kept[name]

    def head(self, kind):
        return self._read('sea-%s.bin' % kind)

    def _level(self, g, dots):
        """how high the water stands, laid into the file of the waves' strength: where that picture lies stands in the head. Its dots have the order of the depth's squares, one after the other downwards"""
        b, u = self.head('strong'), struct.unpack_from
        first = u('<Q', b, 0x30)[0] & 0xFFFFFFF
        for i in range(u('<H', b, 0x28)[0]):
            o = u('<Q', b, first + 8 * i)[0] & 0xFFFFFFF
            n = u('<Q', b, o + 0x30)[0] & 0xFFFFFFF
            if b'mean_sea_level\0' in (b[n:n + 15], b[n + 8:n + 23]) and u('<2H', b, o + 0x38) == (512, 1056):
                at, order = u('<Q', b, o + 0x18)[0] & 0xFFFFFFF, self._read('order-512x512-2.bin')
                for k in range(0, len(dots), 524288):
                    part = dots[k:k + 524288]
                    new = ctypes.create_string_buffer(len(part))
                    self.d.lay(new, order, len(part) // 2, 2, part)
                    g[at + k:at + k + len(part)] = new.raw
                return

    def make(self, kind, dots, base=None, level=None):
        """dots: the bytes of each picture, row by row; base: the second part of an older file whose other pictures stay; level: for 'strong', how high the water stands"""
        t = self.table[kind]
        g = bytearray(t['size'] if base is None else base)
        if kind == 'fog':                                          # the game keeps the dimming's picture first
            dots = [dots[p[0] == 'waterfog2'] for p in t['pictures']]
        for (name, at, size, piece, order), d in zip(t['pictures'], dots, strict=True):
            o = self._read(order)
            if len(d) != len(o) // 4 * piece:
                raise ValueError('the picture %s has another size than expected' % name)
            new = ctypes.create_string_buffer(size)
            self.d.lay(new, o, len(o) // 4, piece, d)
            g[at:at + size] = new.raw
        if level is not None:
            self._level(g, level)
        return resource(self.head(kind), g, 0, 3)

    def second(self, raw):
        """the second part of a finished ocean_control_maps.ztd"""
        return raw[16 + len(self.head('strong')):]


# ---- the painter
def _ramp(d):
    for (a, g0, e0), (b, g1, e1) in zip(RAMP, RAMP[1:]):
        if d <= b:
            t = 0.0 if a < -1e8 or b > 1e8 else (d - a) / (b - a)
            t = t * t * (3 - 2 * t)
            return [math.exp(math.log(x) * (1 - t) + math.log(y) * t) for p, q in ((g0, g1), (e0, e1)) for x, y in zip(p, q)]


def _light(v):
    """a colour of the screen (0..1) as light"""
    return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4


def _buffer(a):
    return (ctypes.c_char * (len(a) * a.itemsize)).from_buffer(a) if len(a) else None


def _declare(d):
    V, I, D = ctypes.c_void_p, ctypes.c_int, ctypes.c_double
    for n, r, a in (('sea_new', V, (I, V, V, D, I, V)), ('sea_free', None, (V,)), ('sea_lakes', None, (V, I, V)), ('sea_set', None, (V, V, V, I, I, I, V, I, V)), ('sea_fog', None, (V, I, V, V)), ('sea_fog_all', None, (V, V)), ('sea_deep', None, (V, I, V, V, V)), ('sea_deep_all', None, (V, V)),
                    ('sea_strength', None, (V, V)), ('sea_level', None, (V, V)), ('sea_waves', I, (V,)), ('sea_wave', I, (V, I, V, V)), ('sea_beach', I, (V, I, V, V, V)), ('lay', None, (V, V, I, I, V))):
        f = getattr(d, n)
        f.restype, f.argtypes = r, a
    return d


class Sea:
    def __init__(self, fields=(), metres=b'', calm=True, zones=(), lakes=()):
        """fields: the 64 m fields with strokes, counted from the world's middle, and their metres to add; calm: calm water at every shore; zones: the plan's places in the sea; lakes: as lakes() gives them"""
        self.d = _declare(fast())
        f = array.array('i', [v for i, j in fields for v in (i - X0 // 64, j - Y0 // 64)])
        b = self._boxes(lakes)
        self.p = self.d.sea_new(len(fields), _buffer(f), metres or b'\0', float(X0), len(b) // 5, _buffer(b))
        if not self.p:
            raise ValueError('a stroke lies outside of the map')
        r = random.Random(7)
        self.noise, self.ramp = array.array('d', [r.random() for _ in range(66 * 130)]), array.array('d')
        for i in range(4001):
            self.ramp.extend(_ramp(2.0 * i))
        self.turn(calm, zones)

    @staticmethod
    def _boxes(lakes):
        return array.array('d', [float(v) for z, L in lakes for b in L for v in (*b, z)])

    def turn(self, calm, zones, lakes=None):
        """another set of places on the same sea, and other lakes: their water is calm then, their shores stay those of the last build"""
        if lakes is not None:
            b = self._boxes(lakes)
            self.d.sea_lakes(self.p, len(b) // 5, _buffer(b))
        Z = array.array('d')
        for z in zones:
            k = KIND.get(z['kind'])
            if k is None:                                          # a kind that is not known yet changes nothing
                continue
            if k == 1:
                c = [_light(v) for v in self._water([min(255, max(0, v)) / 255 for v in z.get('colour', (0, 0, 0))])]
            else:
                c = [min(1.0, max(0.0, z.get('strength', .35))), float(BEACH.get(z.get('beach', 'own'), -1)), 0.0]
            Z.extend([float(k), *z['at'][:2], z['radius'], z.get('soft', .5), z.get('strength', 1.0) if k < 2 else 1.0] + c)
        self.d.sea_set(self.p, _buffer(self.noise), _buffer(self.ramp), calm, False, len(Z) // 9, _buffer(Z), 0, None)

    @staticmethod
    def _water(c):
        """the colour the water has to get so that one sees the picked one"""
        with open(os.path.join(HERE, 'colours.bin'), 'rb') as h:
            table = struct.unpack('<14739f', h.read())
        i = [min(15, int(16 * v)) for v in c]
        f, out = [16 * v - a for v, a in zip(c, i)], [0.0] * 3
        for k in range(8):
            w, n = 1.0, 0
            for e in range(3):
                b = k >> e & 1
                w *= f[e] if b else 1 - f[e]
                n = 17 * n + i[e] + b
            for q in range(3):
                out[q] += w * table[3 * n + q]
        return out

    def close(self):
        if self.p:
            self.d.sea_free(self.p)
        self.p = None

    def _many(self, call, numbers, size, *more):
        o = ctypes.create_string_buffer(size * max(1, len(numbers)))
        call(self.p, len(numbers), _buffer(array.array('i', numbers)), o, *more)
        return [o.raw[size * i:size * (i + 1)] for i in range(len(numbers))] if len(numbers) < 9 else [bytes(memoryview(o)[size * i:size * (i + 1)]) for i in range(len(numbers))]

    def _one(self, call, size):
        o = ctypes.create_string_buffer(size)
        call(self.p, o)
        return o.raw

    def colour(self, numbers):
        """{square: (dots of the glow, dots of the dimming)}"""
        return {n: (v[:16384], v[16384:]) for n, v in zip(numbers, self._many(self.d.sea_fog, numbers, 32768))}

    def colour_all(self):
        o = self._one(self.d.sea_fog_all, 2 * 540672)
        return o[:540672], o[540672:]

    def deep(self, numbers):
        """{square: (dots, the highest point)}"""
        top = (ctypes.c_float * max(1, len(numbers)))()
        return {n: (v, top[i]) for i, (n, v) in enumerate(zip(numbers, self._many(self.d.sea_deep, numbers, 524288, top)))}

    def deep_all(self):
        return self._one(self.d.sea_deep_all, 2 * 1024 * 2112)

    def strength(self):
        return self._one(self.d.sea_strength, 256 * 528 * 8)

    def level(self):
        """how high the water stands at each place: the sea and the lakes above it"""
        return self._one(self.d.sea_level, 2 * 512 * 1056)

    def waves(self):
        """[(kind, [(x, y, the way to the land, metres along / 512, how far out)])]"""
        out = []
        for i in range(self.d.sea_waves(self.p)):
            k = ctypes.c_int()
            n = self.d.sea_wave(self.p, i, ctypes.byref(k), None)
            b = (ctypes.c_double * (6 * n))()
            self.d.sea_wave(self.p, i, ctypes.byref(k), b)
            out.append((k.value, [tuple(b[6 * j:6 * j + 6]) for j in range(n)]))
        return out

    def beach(self, room=700):
        """after waves(): ({square: dots}, the overview)"""
        t, L, o = (ctypes.c_int32 * room)(), ctypes.create_string_buffer(262144 * room), ctypes.create_string_buffer(256 * 528 * 16)
        n = self.d.sea_beach(self.p, room, t, L, o)
        if n < 0:
            raise ValueError('there are too many beaches on this map')
        v = memoryview(L)
        return {t[i]: bytes(v[262144 * i:262144 * (i + 1)]) for i in range(n)}, o.raw


# ---- the list of the beach waves
def nothing():
    """a map without beaches: one small wave far outside the world, so that the game's list is never empty"""
    return [(1, [(-30000.0 + 25 * i, -30000.0, 0.0, 1.0, 25 * i / 512, 40.0) for i in range(12)])]


def as_text(waves):
    """the list as the game reads it at its start"""
    out = ["<?xml version='1.0' encoding='utf-8'?>\n<ShoreWavePlacementData>\n  <Context />\n  <Patches>\n"]
    for kind, P in waves:
        out.append('    <item>\n      <loop value="false" />\n      <waveType value="%d" />\n      <ControlPoints>\n' % kind)
        for x, y, u, v, along, far in P:
            out.append('        <item>\n          <position x="%.3f" y="%.3f" />\n          <direction x="%.6f" y="%.6f" />\n          <lateralCoord value="%.6f" />\n          <maxDistance value="%.3f" />\n          <amplitude value="1.0" />\n        </item>\n' % (x, y, u, v, along, far))
        out.append('      </ControlPoints>\n    </item>\n')
    return ''.join(out) + '  </Patches>\n</ShoreWavePlacementData>\n'


def as_memory(waves):
    """the same list as the game keeps it in memory, for the running game: each wave has a box round its points and round the places 20 m further out, along the way from its first point to its last"""
    W, Q, k = b'', b'', 0
    for kind, P in waves:
        a, z = P[0], P[-1]
        m = math.dist(a[:2], z[:2]) or 1
        ux, uy = (z[0] - a[0]) / m, (z[1] - a[1]) / m
        q = [v[:2] for v in P] + [(v[0] - 20 * v[2], v[1] - 20 * v[3]) for v in P]
        s, t = [x * ux + y * uy for x, y in q], [y * ux - x * uy for x, y in q]
        W += struct.pack('<IIQHHI6f', 0, kind, k, len(P), len(P), 0, (max(s) + min(s)) / 2, (max(t) + min(t)) / 2, (max(s) - min(s)) / 2, (max(t) - min(t)) / 2, ux, uy)
        Q += b''.join(struct.pack('<5f', *v[:5]) for v in P)
        k += len(P)
    return b'SHORE001' + struct.pack('<III', 0, len(waves), k) + W + Q


# ---- a plan's sea
def squares(x0, y0, x1, y1):
    return {b * 32 + a for a in range(max(0, (x0 - X0) // SQUARE), min(31, (x1 - X0) // SQUARE) + 1) for b in range(max(0, (TOP - y1) // SQUARE), min(65, (TOP - y0) // SQUARE) + 1)}


FRAME = squares(X0, Y0, X0 + SIZE - 1, Y0 + SIZE - 1)                # every square one can get to: the ground and 4 km more all round


def tinted(zones):
    """the squares under the coloured places"""
    return set().union(*(squares(*(int(math.floor(v)) for v in (z['at'][0] - z['radius'], z['at'][1] - z['radius'], z['at'][0] + z['radius'], z['at'][1] + z['radius']))) for z in zones if z['kind'] == 'colour'))


def places(sea):
    """the places in a plan's sea, looked over"""
    zones = sea.get('zones', [])
    if len(zones) > 500 or not all(z['radius'] > 0 for z in zones):
        raise ValueError('a place in the sea has a size that does not work')
    return zones


def lakes(sea):
    """the lakes of a plan: [(how high the water stands, [(west, south, east, north), ...])]. The rectangles of a lake cover its hollow, and no lower land beside it"""
    out = []
    for w in sea.get('lakes') or []:
        z, L = float(w['level']), [tuple(int(v) for v in b) for b in w.get('water') or []]
        if not .3 < z < 1500 or any(len(b) != 4 or not (-32768 <= b[0] < b[2] <= 32767 and -32768 <= b[1] < b[3] <= 32767) for b in L):
            raise ValueError('a lake has a size that does not work')
        if L:
            out.append((z, L))
    return out


def wet(waters):
    """the squares that lakes reach into"""
    return set().union(*(squares(*b) for _, L in waters for b in L))


def paint(plan, add, world, out, moulds):
    """paints the sea twice, for the untouched sea bed and for the plan, and writes only the files that differ, and every square an earlier build made new, so that nothing of an island that was taken back stays.
    add: {field: metres}. <out>\\stream gets the pictures, <out>\\water the list of the beach waves in both forms. Gives back how many squares changed"""
    F = list(add)
    sea = plan.get('sea') or {}
    zones = places(sea)
    stream, keep = os.path.join(world, 'stream'), os.path.join(world, 'before-edits')
    has, born = ({k: set() for k in SETS.values()} for _ in range(2))
    for e in os.scandir(stream):
        if e.name.endswith('.ztd') and (m := SMALL.fullmatch(e.name)):
            has[SETS[m[1]]].add(int(m[2]))
    p = os.path.join(keep, 'new-files.txt')
    if os.path.exists(p):
        with open(p) as h:
            for f in h.read().split():
                if m := SMALL.fullmatch(f):
                    born[SETS[m[1]]].add(int(m[2]))
    files, n = Files(moulds), 0
    a, b = Sea(), Sea(F, b''.join(add.values()), bool(sea.get('calm_coast', True)), zones, lakes(sea))

    def put(name, data):
        with open(os.path.join(out, 'stream', name), 'wb') as h:
            h.write(data)
        return 1
    try:
        # the colour: a picture for every square one can get to. The game copies the squares round the viewer into one big picture, and where a square has none of its own, the one that was there before stays: the open sea had single squares with the colour of a beach
        A, B, under = a.colour_all(), b.colour_all(), tinted(zones)
        if A != B or under or born['fog']:
            N = sorted(has['fog'] | born['fog'] | under | FRAME)
            u, v = a.colour(N), b.colour(N)
            for k in N:
                if k in born['fog'] or k not in has['fog'] or u[k] != v[k]:
                    n += put('waterfogatlas-%d.ztd' % k, files.make('fog', v[k]))
        for i, f in enumerate(('waterfogatlas_gfb.ztd', 'waterfogatlas_gfb2.ztd')):
            if A[i] != B[i]:
                put(f, files.make('fog%d' % i, [B[i]]))
        # how deep it is: the squares under the strokes
        N = sorted(set().union(born['deep'], *(squares(64 * i, 64 * j, 64 * i + 63, 64 * j + 63) for i, j in F)))
        u, v = a.deep(N), b.deep(N)
        for k in N:
            if k in born['deep'] or (u[k][0] != v[k][0] and (k in has['deep'] or v[k][1] >= -15)):
                n += put('watersystemheightmap-%d.ztd' % k, files.make('deep', [v[k][0]]))
        A, B = a.deep_all(), b.deep_all()
        if A != B:
            put('watersystemheightmap_gfb.ztd', files.make('deep0', [B]))
        # how strong it moves and how high it stands; the other pictures of that file stay the world's
        A, B = (a.strength(), a.level()), (b.strength(), b.level())
        if A != B:
            f = 'ocean_control_maps.ztd'
            with open(next(q for q in (os.path.join(keep, f), os.path.join(stream, f)) if os.path.exists(q)), 'rb') as h:
                put(f, files.make('strong', [B[0]], files.second(h.read()), B[1]))
        # the waves on the beaches: one list for the whole map
        A, B = a.waves(), b.waves()
        if A != B or born['beach']:
            L, all_ = b.beach()
            for k in (has['beach'] | born['beach']) - set(L):
                L[k] = EMPTY
            for k, v in L.items():
                n += put('shorewave-%d.ztd' % k, files.make('beach', [v]))
            put('shore_wave_placement_set1_gfb.ztd', files.make('beach0', [all_]))
            lists(os.path.join(out, 'water'), B or nothing())
    finally:
        a.close()
        b.close()
    return n


def widen(world):
    """the water itself has to lie as far east as the grid of its pictures (the line W of heights.txt says how many squares of 512 m). On maps made before AtlasVI 1.15 it ends 6 km too early: a straight line in the sea, seen from above.
    The game reads this file once, so it counts from the map's next start. True: it was mended now"""
    p, east = os.path.join(world, 'platform', 'levels', 'americas', 'water.zmt'), 0
    for q in place.lines(os.path.join(world, 'heights.txt')):
        if q.startswith('W '):
            east = 512 * int(float(q.split()[1]))
    if not east or not os.path.exists(p):
        return False
    with open(p, 'rb') as h:
        b = bytearray(h.read())
    changed = False
    for o in range(0x30, 0x30 + struct.unpack_from('<I', b, 12)[0] // 44 * 44, 44):
        x0, _, x1, _ = struct.unpack_from('<4h', b, o)
        if x1 > x0 and x1 == EDGES[1] and struct.unpack_from('<I', b, o + 24)[0] & 0x3FF != OURS:
            struct.pack_into('<h', b, o + 4, x1 + east)
            if x0 == EDGES[0]:
                struct.pack_into('<h', b, o, x0 + east)
            changed = True
    if changed:
        try:
            with open(p + '.new', 'wb') as h:
                h.write(b)
            os.replace(p + '.new', p)                              # never into the old file: many maps share it
        except OSError:                                            # a running game holds it: the next time then
            return False
    return changed


def our_water(z):
    """the height of a lake with our mark in its last bits"""
    return struct.unpack('<f', struct.pack('<I', struct.unpack('<I', struct.pack('<f', z))[0] & ~0x3FF | OURS))[0]


def pools(waters):
    """[(west, south, east, north, height)] for the file of the water: the large pieces first. What the game would not take is left out: too many in one square of 512 m, or in all. -> the pieces, how many are missing"""
    many, out, missing = collections.Counter(), [], 0
    for z, (x0, y0, x1, y1) in sorted(((z, b) for z, L in waters for b in L), key=lambda q: ((q[1][0] - q[1][2]) * (q[1][3] - q[1][1]), q)):
        S = [(i, j) for i in range(x0 >> 9, (x1 - 1 >> 9) + 1) for j in range(y0 >> 9, (y1 - 1 >> 9) + 1)]
        if sum(many.values()) + len(S) > POOLS or any(many[s] >= SHARE for s in S):
            missing += 1
            continue
        many.update(S)
        out.append((x0, y0, x1, y1, z))
    return out, missing


def fill(world, waters=None, over=None):
    """the lakes of the plan the world was built from (or these) in the file of the game's water, which has more than 2,600 free places. They come before the sea: the game takes the first water that fits a place, and the sea fits up to
    200 m above itself, so behind it nobody could swim in them. over: the pieces with a tunnel under them. They count only 6 m deep, or people and cars would swim in the tunnel.
    The game reads the file once, so it counts from the map's next start. -> how many pieces of water lie in it now that were not there before or were others, -1: a running game holds the file: the next time then"""
    p, plan = os.path.join(world, 'platform', 'levels', 'americas', 'water.zmt'), os.path.join(world, 'built', 'plan.json')
    if not os.path.exists(p):
        return 0
    if waters is None:
        waters = []
        if os.path.exists(plan):
            with open(plan, encoding='utf-8') as h:
                q = json.load(h)
            waters, over = lakes(q.get('sea') or {}), q.get('over')
    over = {tuple(int(v) for v in q) for q in over or []}
    with open(p, 'rb') as h:
        was = h.read()
    b, many, ours, others, free = bytearray(was), struct.unpack_from('<I', was, 12)[0] // 44, set(), [], []
    for o in range(0x30, 0x30 + many * 44, 44):
        e, (x0, y0, x1, y1) = was[o:o + 44], struct.unpack_from('<4h', was, o)
        if x1 <= x0 or y1 <= y0:
            free.append(e)
        elif struct.unpack_from('<I', e, 24)[0] & 0x3FF == OURS:
            ours.add(e)
        else:
            others.append(e)
    if not others:
        return 0
    sea, new = others[0], []
    for q in pools(waters)[0][:many - len(others)]:                # two pieces side by side would become one in the game: a piece over a tunnel stays alone, because it can be seen through a trace less
        deep = q[:4] in over
        new.append(struct.pack('<4h', *q[:4]) + (b'\x1b' if deep else b'\x1a') * 4 + sea[12:24] + struct.pack('<f', our_water(q[4])) + bytes(1) + sea[29:41] + bytes([sea[41] & ~1 | deep]) + sea[42:])
    free += [bytes(8) + sea[8:28] + bytes(1) + sea[29:]] * many    # a free place: no size
    b[0x30:0x30 + many * 44] = b''.join((new + others + free)[:many])
    new = sum(e not in ours for e in new)
    if b == was:
        return 0
    try:
        with open(p + '.new', 'wb') as h:
            h.write(b)
        os.replace(p + '.new', p)                                  # never into the old file: many maps share it
    except OSError:
        return -1
    return new


def lists(folder, waves):
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, 'shorewaveplacementdata.xml'), 'w', encoding='utf-8', newline='\n') as h:
        h.write(as_text(waves))
    with open(os.path.join(folder, 'waves.bin'), 'wb') as h:
        h.write(as_memory(waves))
