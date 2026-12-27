"""coast.py: the sea round any land: turquoise shallows, how deep it is, calm water at the shores, waves that roll in on the beaches, and the places of a plan where the sea is calm, coloured or rough.

The sea's pictures lie in 32 x 66 squares like the game's own, but 768 m wide instead of 512: the same files and numbers cover 24.6 x 50.7 km. fast\\sea.cpp works out every dot, this file puts them into the game's files.
colours.bin: 17 x 17 x 17 picked colours and what the water must get so that one sees them (the sky lies on the sea too), measured in the game."""
import array
import ctypes
import json
import math
import os
import random
import re
import struct

from formats import Trouble, resource
from pieces import fast

HERE = os.path.dirname(os.path.abspath(__file__))
X0, Y0, SIZE, TOP, SQUARE = -10240, -11264, 24576, 26368, 768      # as in fast\sea.cpp: the land it knows, the north edge of the squares, one square
GRID = X0 + 16 * SQUARE, TOP - 33 * SQUARE                         # the middle of all squares
COLOUR = 'textures.rpf', 'textures/waterfogatlas/waterfogatlas'
DEEP = 'levels.rpf', 'levels/americas/watersystemheightmap/watersystemheightmap'
WAVES = 'levels.rpf', 'levels/americas/water/shorewave/shorewave'
STRONG = 'levels.rpf', 'levels/americas/water/ocean_control_maps'
SETS = {'waterfogatlas': 'fog', 'watersystemheightmap': 'deep', 'shorewave': 'beach'}      # the small pictures, one for each square
SMALL = re.compile(r'(waterfogatlas|watersystemheightmap|shorewave)-(\d+)\.ztd')
KIND = {'calm': 0, 'colour': 1, 'waves': 2}
BEACH = {'own': -1, 'none': 0, 'small': 1, 'normal': 2, 'big': 3}
EMPTY = bytes((0, 128, 0, 128)) * 65536                            # a square without beach waves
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

    def make(self, kind, dots, base=None):
        """dots: the bytes of each picture, row by row; base: the second part of an older file whose other pictures stay"""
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
    for n, r, a in (('sea_new', V, (I, V, V, D)), ('sea_free', None, (V,)), ('sea_set', None, (V, V, V, I, I, I, V, I, V)), ('sea_fog', None, (V, I, V, V)), ('sea_fog_all', None, (V, V)), ('sea_deep', None, (V, I, V, V, V)), ('sea_deep_all', None, (V, V)),
                    ('sea_strength', None, (V, V)), ('sea_waves', I, (V,)), ('sea_wave', I, (V, I, V, V)), ('sea_beach', I, (V, I, V, V, V)), ('sea_near', None, (V, D, V)), ('lay', None, (V, V, I, I, V))):
        f = getattr(d, n)
        f.restype, f.argtypes = r, a
    return d


class Sea:
    def __init__(self, fields=(), metres=b'', calm=True, zones=()):
        """fields: the 64 m fields with strokes, counted from the world's middle, and their metres to add; calm: calm water at every shore; zones: the plan's places in the sea"""
        self.d = _declare(fast())
        f = array.array('i', [v for i, j in fields for v in (i - X0 // 64, j - Y0 // 64)])
        self.p = self.d.sea_new(len(fields), _buffer(f), metres or b'\0', float(X0))
        if not self.p:
            raise ValueError('a stroke lies outside of the map')
        r = random.Random(7)
        self.noise, self.ramp = array.array('d', [r.random() for _ in range(66 * 130)]), array.array('d')
        for i in range(4001):
            self.ramp.extend(_ramp(2.0 * i))
        self.turn(calm, zones)

    def turn(self, calm, zones):
        """another set of places on the same sea"""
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

    def near(self, metres):
        """the squares with a shore that near"""
        o = (ctypes.c_uint8 * 2112)()
        self.d.sea_near(self.p, metres, o)
        return {n for n in range(2112) if o[n]}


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


def tinted(zones):
    """the squares under the coloured places"""
    return set().union(*(squares(*(int(math.floor(v)) for v in (z['at'][0] - z['radius'], z['at'][1] - z['radius'], z['at'][0] + z['radius'], z['at'][1] + z['radius']))) for z in zones if z['kind'] == 'colour'))


def places(sea):
    """the places in a plan's sea, looked over"""
    zones = sea.get('zones', [])
    if len(zones) > 500 or not all(z['radius'] > 0 for z in zones):
        raise ValueError('a place in the sea has a size that does not work')
    return zones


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
    a, b = Sea(), Sea(F, b''.join(add.values()), bool(sea.get('calm_coast', True)), zones)

    def put(name, data):
        with open(os.path.join(out, 'stream', name), 'wb') as h:
            h.write(data)
        return 1
    try:
        # the colour: small pictures where a shore or a coloured place is near, and wherever the world has one already
        A, B, under = a.colour_all(), b.colour_all(), tinted(zones)
        want = (b.near(1000) if F else set()) | under
        if A != B or under or born['fog']:
            N = sorted(has['fog'] | want | born['fog'])
            u, v = a.colour(N), b.colour(N)
            for k in N:
                if k in born['fog'] or u[k] != v[k]:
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
        # how strong it moves; the other pictures of that file stay the world's
        A, B = a.strength(), b.strength()
        if A != B:
            f = 'ocean_control_maps.ztd'
            with open(next(q for q in (os.path.join(keep, f), os.path.join(stream, f)) if os.path.exists(q)), 'rb') as h:
                put(f, files.make('strong', [B], files.second(h.read())))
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


def lists(folder, waves):
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, 'shorewaveplacementdata.xml'), 'w', encoding='utf-8', newline='\n') as h:
        h.write(as_text(waves))
    with open(os.path.join(folder, 'waves.bin'), 'wb') as h:
        h.write(as_memory(waves))
