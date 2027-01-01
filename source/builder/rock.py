"""rock.py: rock on steep land, and rock that was painted by hand. The rule is in fast\\rock.hpp (AtlasVI's editor asks the same one while land is being raised).

A piece of ground with rock in it gets a second part (a third for a second kind of rock, and so on). The first part is the ground as always. Every part has all points and all triangles; what it does not show is a point there, so the editor
can move the border while the game runs. Heights are never changed: the land is as solid as before.

The shell of such a piece is made out of the map's own one (world\\ground\\piece.bin), so the ground beside the rock is the map's ground, whatever it looks like. A map has to name the pictures of the rocks in its settings list ("U" lines of
world\\heights.txt), else the game draws them pale and smooth: ready() does that, once for a map; it counts from the map's next start."""
import ctypes
import hashlib
import json
import os
import struct

import place
from formats import GFX, PUT, SYS, U

KINDS = ['grey', 'brown', 'sandstone', 'slate', 'massive', 'craggy']
STEEP, LEAST, STEEPEST = 42.0, 20.0, 75.0
MOST = 48                                                          # so many pictures of its own a map may name (AtlasVI Loader)
FIELD, BYTES = 64, 8192                                            # rock.bin: two numbers a metre in fields of 64 x 64 m: which rock (0 = by itself, 1 and up = by hand, a place in KINDS, 255 = none here), and how much of it
PICTURES = {                                                       # colour, height and facing picture of the game: number, short number
    'grey': ((0x060E4F9E406374C4, 0xBDD94DE6), (0xA47314AB11564988, 0x8D1045EE), (0xAB392C145238AF28, 0xF7FAD782)),
    'brown': ((0x9AD9ED3146AD5F54, 0x8546FB76), (0x69A2349FBDFC1457, 0x66D6F84A), (0x4D2B59B49E2A0943, 0xB71F156D)),
    'sandstone': ((0x3556549B17268AE7, 0x918D9981), (0xA545F5B698E988C9, 0xAB86F827), (0x2BDBD99431D99E45, 0x2D3EDA59)),
    'slate': ((0x2C7F55E9F7A8E734, 0xE42C8736), (0xAEF4BD12C4EE4311, 0x07F2AA37), (0x5696F4E27E15F645, 0x29236B48)),
    'massive': ((0x0D9E09C4F29BD130, 0x0FD19630), (0xD3DCE9F77F562629, 0x049C0168), (0xA93261C6D2280F7E, 0x7DF0753B)),
    'craggy': ((0x193F17C9EB6B7839, 0xE35B20C3), (0xB6661273C41B8671, 0xBBCBF652), (0x6B7B351919DB89E6, 0x4E7720CA)),
}
SLOTS = (14, 4, 15), (12, 0, 10), (9, 5, 11), (13, 1, 7)          # where a paint names the colour, height and facing picture of its four grounds: golden sand, sand with moss, grass, leaves
SETTINGS, WAYS = 736, 23                                           # bytes of settings a paint has, and how many pictures it may name
WALL = 144.0                                                       # square metres one rock picture covers on a wall: by this the game picks how fine a picture it loads


# What the game's own ground sets for some of these rocks where it is steep (its most used paint with that picture: all its settings, and which of its four grounds the
# rock is), and the picture it lays over all of that ground. Numbers only: rock_paints.json lies beside this file. A rock's grounds get them, ground by ground.
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'rock_paints.json')) as _h:
    PAINTS = json.load(_h)
OVER = {k: (int(v['over'][0], 16), int(v['over'][1], 16)) for k, v in PAINTS.items() if v.get('over')}
GROUNDS = tuple(range(40, 112, 4)) + (132, 136, 140, 148, 152, 156)      # the settings that are one a ground (index + ground) and that a rock ground takes from the game's; 144 to 147 are four single ones


def ready(world):
    """names the pictures of the rocks in the map's settings list, once. False: this map can't have rock"""
    p = os.path.join(world, 'heights.txt')
    if not os.path.exists(p) or not os.path.exists(os.path.join(world, 'ground', 'piece.json')):
        return False
    with open(p, encoding='utf-8-sig', newline='') as h:
        lines = h.read().splitlines()
    have = {q[2:].strip().lower() for q in lines if q.startswith('U ')}
    new = [n for n in dict.fromkeys(['%016x' % number for k in KINDS for number, _ in PICTURES[k]] + ['%016x' % OVER[k][0] for k in KINDS if k in OVER]) if n not in have]
    if len(have) + len(new) > MOST:
        return False
    if new:
        at = max((i for i, q in enumerate(lines) if q.startswith('U ')), default=len(lines) - 1) + 1
        lines[at:at] = ['U ' + n for n in new]
        place.write(p, '\n'.join(lines) + '\n')
    looks(world)
    return True


def is_ready(world):
    p = os.path.join(world, 'heights.txt')
    if not os.path.exists(p):
        return False
    with open(p, encoding='utf-8-sig') as h:
        s = h.read().lower()
    return all('u %016x' % n in s for k in KINDS for n, _ in PICTURES[k]) and all('u %016x' % OVER[k][0] in s for k in KINDS if k in OVER)


def settings_at(S):
    """where in a shell (piece.bin) the settings of the ground's paint begin"""
    def lead(o):
        return U('<Q', S, o)[0] - SYS
    return lead(lead(lead(lead(0x10) + 0x10)) + 8) + 16


def paint(f, counts, kind, rocks):
    """the settings of a rock's paint, out of the ground's (f). rocks: which of its four grounds are this rock, and which of the two layouts each of them reads, {ground: layout}. The grounds that stay read layout 2 together (rock.hpp puts the same places there), so that layout 1 is the rock's alone: the picture over all of a rock always reads that one. counts: does the light of a point count in the ground's paint?
    Only sets settings and never works with what stood there: AtlasVI's editor gets what is set here as a list"""
    f = list(f)
    for e in range(4):
        f[36 + e] = float(rocks.get(e, 2))
    L = PAINTS.get(KINDS[kind])
    if L:                                                          # what the game's own rock ground has
        T, lr = L['settings'], L['layer']
        for e in rocks:
            for g in GROUNDS:
                f[g + e] = T[g + lr]
            f[160 + 4 * e:164 + 4 * e] = T[160 + 4 * lr:164 + 4 * lr]
            f[108 + e] = 0.0                                       # the picture the game lays over all of it is so large that it ends at every piece of ground. rock.hpp gives the warm tone it made
    for e in rocks:
        f[116 + e] = 2.0                                           # kOften in rock.hpp
    if not counts:                                                 # it counts for the rock only
        f[124], f[130] = 1.0, 0.0
        for e in range(4):
            f[120 + e] = 1.0 if e in rocks else 0.0
            f[112 + e] = 1.0 if e in rocks else f[112 + e]
    return f


def pictures(kind, rocks):
    """which places of a rock's paint name another picture than the ground's: {place: (number, short number)}"""
    out = {slot: p for e in rocks for slot, p in zip(SLOTS[e], PICTURES[KINDS[kind]])}
    if KINDS[kind] in OVER:
        out[16] = OVER[KINDS[kind]]                                # the picture the game lays over all of this rock
    return out


LOOKS = [{r1: 1, r2: 2} for r1, r2 in ((2, 3), (1, 3), (1, 2), (0, 3), (0, 2), (0, 1))] + [{e: 1} for e in range(4)]     # two grounds are the rock (so 0 1, 0 2, 0 3, 1 2, 1 3, 2 3 stay); or one is, and three stay


def looks(world):
    """writes <world>\\ground\\rocks.bin, for AtlasVI's editor: what every rock changes in the paint of a piece of ground. The editor puts it on a loaded piece the moment its land turns into rock; saving makes the same with a part of its own.
    'ATRK', 1, how many kinds, looks, settings and places, and WALL. Then, first for ground whose points' light does not count and then for ground where it does: golden sand that takes the light of its points, and every look of every kind.
    One of these: the settings (not a number: stays as it is) and the numbers of the pictures (0: stays)"""
    same, n = [float('nan')] * (SETTINGS // 4), SETTINGS // 4
    b = [struct.pack('<4s5If', b'ATRK', 1, len(KINDS), len(LOOKS), n, WAYS, WALL)]

    def add(f, p):
        b.append(struct.pack('<%df' % n, *f) + struct.pack('<%dQ' % WAYS, *(p[i][0] if i in p else 0 for i in range(WAYS))))
    for counts in (False, True):
        sand = list(same)
        if not counts:
            sand[124], sand[130], sand[112], sand[120:124] = 1.0, 0.0, 1.0, [1.0, 0.0, 0.0, 0.0]
        add(sand, {})
        for kind in range(len(KINDS)):
            for rocks in LOOKS:
                add(paint(same, counts, kind, rocks), pictures(kind, rocks))
    b, to = b''.join(b), os.path.join(world, 'ground', 'rocks.bin')
    if os.path.exists(to):
        with open(to, 'rb') as h:
            if h.read() == b:
                return
    with open(to + '.new', 'wb') as h:
        h.write(b)
    os.replace(to + '.new', to)


def read(folder, plan):
    """the plan's word about rock: None, or (from how many degrees on, which rock, {field: what was painted there}). Without steepness only what was painted is rock"""
    q = plan.get('rock')
    if not isinstance(q, dict):
        return None
    steep = q.get('steep')
    steep = max(LEAST, min(STEEPEST, float(steep))) if isinstance(steep, (int, float)) and not isinstance(steep, bool) else 1000.0
    kind = KINDS.index(q['kind']) if q.get('kind') in KINDS else 0
    F = [tuple(f) for f in q.get('fields') or []]
    hand = {}
    if F:
        with open(os.path.join(folder, 'rock.bin'), 'rb') as h:
            b = h.read()
        if len(b) != BYTES * len(F) or len(set(F)) != len(F) or q.get('kinds', KINDS) != KINDS:
            raise ValueError('rock.bin does not fit to its plan')
        hand = {f: b[BYTES * k:BYTES * (k + 1)] for k, f in enumerate(F)}
        hand = {f: v for f, v in hand.items() if any(v)}
    return (steep, kind, hand) if steep < 1000 or hand else None


def mould(piece, at, rocks):
    """the shell of a piece with this many rocks, out of the shell of an ordinary one: its bytes, for every part where the numbers stand that differ from piece to piece, its pointers, and for every rock where its settings and its pictures' names stand"""
    S = bytearray(piece)

    def lead(o):
        return U('<Q', S, o)[0] - SYS

    def add(b, align=16):
        S.extend(bytes(-len(S) % align))
        S.extend(b)
        return len(S) - len(b)

    def copy(o, n):
        return add(bytes(S[o:o + n]))

    def pointer(o, to):
        PUT('<Q', S, o, SYS + to)
    book, model, sizes = lead(0x10), lead(lead(lead(0x50))), lead(0xB0)
    record = lead(lead(book + 0x10))
    block, table = lead(record + 8), lead(record + 0x20)
    if U('<H', S, book + 0x18)[0] != 1 or U('<H', S, model + 0x10)[0] != 1 or U('<HH', S, sizes + 8) != (4, 4):
        raise ValueError('the ground of this map has another form than expected')
    records, parts, settings, names = [record], [{k: at[k] for k in ('format', 'points', 'index', 'desc', 'part')}], [], []
    for _ in range(rocks):
        # its paint: nothing is shared between two (the game stops if it is), so it gets its own ways to its pictures, its own settings, table and record
        ways, own = [], {}
        for i in range(WAYS):
            w = U('<Q', S, block + 16 + SETTINGS + 8 * i)[0]
            if w:
                n = copy(lead(w - SYS + 48) - 16, 32)
                pointer(n + 16, n + 5)
                w = copy(w - SYS, 80)
                pointer(w + 48, n + 16)
                own[i] = n
                w += SYS
            ways.append(w)
        b = add(bytes(16) + bytes(S[block + 16:block + 16 + SETTINGS]) + struct.pack('<%dQ' % WAYS, *ways))
        pointer(b, b + 16)
        pointer(b + 8, b + 16 + 0x70)
        t, r = copy(table, 8 + 8 * S[table + 4]), copy(record, 0x40)
        PUT('<QQQQQ', S, r + 8, SYS + b, SYS + b + 16 + SETTINGS, 0, SYS + t, 0)
        records.append(r)
        settings.append(b + 16)
        names.append(own)
        # its points, its triangles, and its own small records (the game writes into them while it loads)
        q = parts[0]
        one, two, form = copy(lead(q['points'] + 0x28), 0x20), copy(lead(q['index'] + 0x28), 0x20), copy(q['format'], 0x140)
        a, c, e, g = copy(q['points'], 0x50), copy(q['index'], 0x50), copy(q['desc'], 0x20), copy(q['part'], 0x50)
        pointer(a + 0x28, one)
        pointer(a + 0x40, form)
        pointer(c + 0x28, two)
        pointer(e, c)
        pointer(g + 8, a)
        pointer(g + 0x40, e)
        parts.append(dict(format=form, points=a, index=c, desc=e, part=g))
    # the lists that have one entry for every part, as the game's own pieces with several parts have them
    n = rocks + 1
    pointer(book + 0x10, add(struct.pack('<%dQ' % n, *(SYS + r for r in records))))
    PUT('<HH', S, book + 0x18, n, n)
    pointer(model + 8, add(struct.pack('<%dQ' % n, *(SYS + q['part'] for q in parts))))
    for o in (0x10, 0x12, 0x16, 0x36):
        PUT('<H', S, model + o, n)
    S[model + 0x35] = 2 * n
    box = add(bytes(32 * (n + 1)))                                 # the whole first, then one for each part
    pointer(model + 0x18, box)
    pointer(model + 0x20, add(struct.pack('<%dH' % n, *range(n))))
    covers, last = U('<4f', S, lead(sizes)), U('<H', S, lead(sizes + 0x30) + 2)[0]
    pointer(sizes, add(struct.pack('<4f', *covers) + struct.pack('<4f', covers[0], min(covers[1], WALL), *covers[2:]) * rocks))
    PUT('<HH', S, sizes + 8, 4 * n, 4 * n)
    pointer(sizes + 0x30, add(struct.pack('<HH', 0, last) * n))
    PUT('<HH', S, sizes + 0x38, n, n)
    S.extend(bytes(-len(S) % 16))
    big = sorted(q[k] + 24 for q in parts for k in ('points', 'index'))
    own = [o for o in range(0, len(S) - 7, 8) if o not in big and U('<Q', S, o)[0] >> 28 == 5 and (U('<Q', S, o)[0] & 0xFFFFFFF) < len(S)]
    return dict(system=bytes(S), parts=parts, box=box, own=own, big=big, settings=settings, names=names)


class Rock:
    """puts rock on the pieces of one block. stone: from read(); maker: the block's pieces.Maker; H: the block's heights, one a metre, w x h of them, the first at x0, y0 of the world"""

    def __init__(self, stone, maker, H, w, h, x0, y0):
        self.steep, self.kind, hand = stone
        self.maker, self.moulds, self.block = maker, {}, (ctypes.addressof(H), w, h, x0, y0)
        self.hand = (ctypes.c_uint8 * (2 * w * h))() if hand else None
        for (i, j), b in hand.items():
            for y in range(max(0, FIELD * j - y0), min(h, FIELD * j + FIELD - y0)):
                a, c = max(0, FIELD * i - x0), min(w, FIELD * i + FIELD - x0)
                if a < c:
                    row = 2 * FIELD * (y + y0 - FIELD * j)
                    ctypes.memmove(ctypes.addressof(self.hand) + 2 * (y * w + a), b[row + 2 * (a + x0 - FIELD * i):row + 2 * (c + x0 - FIELD * i)], 2 * (c - a))
        S = maker.system
        self.settings = settings_at(S)
        f = struct.unpack('<184f', S[self.settings:self.settings + SETTINGS])
        self.counts = f[124] > .5                                  # does the light of a point count in this map's ground?
        self.layout = [int(v) for v in f[36:40]]                   # which of the two layouts of pictures each ground reads
        self.out, self.parts = None, (ctypes.c_int * (5 * len(KINDS)))()

    def under(self, W, squares):
        """tells the block's paint W where its solid ground is rock, for feet and tires. squares: (number, x, y) of the solid squares that are made"""
        q = (ctypes.c_int * (2 * len(squares)))(*[int(v) for _, x, y in squares for v in (x, y)])
        self.maker.d.rock_under(self.block[0], self.hand, *self.block[1:], self.steep, self.kind, q, len(squares), W)

    def cut(self, o, off, q, x, y, step):
        """a piece that lies ready in the maker's buffers (o, off, q: as ground_grid left them), with its middle at x, y and its points step metres apart. None: no rock in it, it is finished as always; else its two parts, and the lists of its pointers"""
        mk = self.maker
        small = 1.0 if step < 4 else (mk.soft[-2] if mk.soft else .5) if step < 8 else (mk.soft[-1] if mk.soft else .25)      # the pieces for afar show the rock's picture larger: its repeats would be a fine grid from there
        size = o[4], o[5]
        if self.out is None:
            self.out = (ctypes.c_uint8 * ((len(KINDS) + 1) * (5 << 18)))()
        count = mk.d.ground_rock(mk.points, o[0], off, size[0], mk.index, size[1], x, y, self.block[0], self.hand, *self.block[1:], self.steep, self.kind, step, int(self.counts), small, (ctypes.c_int * 4)(*self.layout), self.out, len(self.out), self.parts)
        if count < 0:
            raise ValueError('a piece of ground with rock could not be made (%d)' % count)
        if not count:
            return None
        if count not in self.moulds:
            self.moulds[count] = mould(mk.system, mk.at, count)
        Q = self.moulds[count]
        S, G, both = bytearray(Q['system']), bytearray(256), ctypes.string_at(self.out, (count + 1) * sum(size))
        low, high = q[:3], q[3:]
        for k, at in enumerate(Q['parts']):
            P, T = both[k * sum(size):][:size[0]], both[k * sum(size) + size[0]:][:size[1]]
            G += bytes(-len(G) % 256)
            first = len(G)
            G += P
            G += bytes(-len(G) % 256)
            second = len(G)
            G += T
            for e, a in zip(mk.order, off):
                PUT('<I', S, at['format'] + 4 * e, a)
            PUT('<I', S, at['format'] + 0x138, o[0] << 10 | mk.flags)
            PUT('<I', S, at['points'] + 8, len(P) // 4)
            PUT('<Q', S, at['points'] + 24, GFX + first)
            PUT('<I', S, at['index'] + 8, len(T) // 4)
            PUT('<Q', S, at['index'] + 24, GFX + second)
            PUT('<II', S, at['desc'] + 8, o[1] | o[2] << 16, o[3] << 8 | mk.last)
            PUT('<Q', S, at['part'] + 0x30, struct.unpack('<Q', hashlib.blake2b(P + T + bytes([k]), digest_size=8).digest())[0] & ~0xFF)
        mark = b'R' + bytes([count])
        for k in range(count):
            kind, k0, k1, r1, r2 = self.parts[5 * k:5 * k + 5]
            mark += bytes([0x80 | kind << 4 | k0 << 2 | k1])       # behind the piece's name, for the editor: which rock this part is, and which two grounds it has beside it
            b = Q['settings'][k]
            S[b:b + SETTINGS] = struct.pack('<184f', *paint(U('<184f', S, b), self.counts, kind, {r1: 1, r2: 2}))
            for slot, (number, small) in pictures(kind, (r1, r2)).items():
                n = Q['names'][k][slot]
                PUT('<I', S, n + 8, small)
                PUT('<Q', S, n + 24, number)
        G += bytes(-len(G) % 16)
        for i in range(count + 2):
            PUT('<8f', S, Q['box'] + 32 * i, *low, low[0], *high, high[0])
        mid = [(a + b) / 2 for a, b in zip(low, high)]
        PUT('<4f', S, 0x20, *mid, sum((a - b) ** 2 for a, b in zip(mid, high)) ** .5)
        PUT('<3f', S, 0x30, *low)
        PUT('<3f', S, 0x40, *high)
        S[mk.at['pages'] + 8], S[mk.at['pages'] + 9] = 1, 1 if len(G) <= 65536 else 2
        return bytes(S), bytes(G), dict(own=Q['own'], big=Q['big'], mark=mark.ljust(6, b'\0')[:6])
