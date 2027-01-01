"""bridges.py: the three old stone bridges of the Library as pieces of the game.

Their stones are laid by stonework.py, one by one: numbers only. Here they get the paint of our ground with the game's own pictures of granite, moss and cobblestone, a solid shape inside, and three of the 88 names that the road pieces have (roads.py): names the game knows already, so nothing else has to be told about them. The other 85 stay for roads.

ready(pieces, ground, kit) does it once for a folder "Road pieces", in half a minute; roads and bridges made by an older AtlasVI are brought up to date by it, too."""
import ctypes
import math
import os
import struct
import sys

import stonework
from formats import PUT, U, contents, long, resource, short
from pieces import Maker

VERSION = 5                                                           # another number: they are made anew
NAMES = {'A': 'n15_w05_062_hd', 'B': 'n15_w05_063_hd', 'C': 'n15_w05_064_hd'}      # which of the road pieces' names each one wears
LIST, MARK = 'n15_w05_long_0', 'bridges.txt'
FAR = {'A': 900.0, 'B': 700.0, 'C': 1300.0}                           # from so far away one sees it, in metres
CUT = {'A': dict(step=.30), 'B': dict(step=.27), 'C': dict(step=.90, inner=(.42,))}      # how finely the edges of its stones are broken: a piece holds 65,535 triangles
# the pictures by number, and the short number that stands beside each: colour, height, facing
GRANITE = (0xC7A6D293E703DE59, 0xCDD99E0B), (0x2CDE45E1D75A198F, 0xDB4BCF87), (0x6AEF2A5E43526B79, 0x4F70367E)      # rough broken stone
GREY = (0x982D5FE33989174F, 0x4AEE3D2A), (0xF09F223E6FB07F77, 0x32884569), (0x5C587C75779CBDC3, 0x77E6514C)
STAINED = (0x9CCC98AA26481B4A, 0x23EE1E11), (0x680F7AD28F8C2A75, 0xBE16510C), (0x5B795FC6D2F63678, 0xA432B302)      # the same with dirt that water has run over
MOSS = (0x82A45A379EBB61A8, 0x038FA6A1), (0x1FD38DAAB26487AC, 0xFC9C26B6), (0xF0B52A3571129739, 0x18485182)
COBBLE = (0x811A5345704D2AAE, 0), (0xD8C19812B9A1359C, 0), (0xB5068E5EECCB6296, 0)      # the way over it: the picture of the editor's cobblestone roads
WIDE = {'A': (1.4, 2.0), 'B': (1.1, 1.5), 'C': (1.6, 2.0)}            # one picture of its stone covers so many metres, one of stains and moss so many
PLACES = (14, 4, 15), (12, 0, 10), (9, 5, 11), (13, 1, 7)             # where the paint names the four grounds: what red counts, green, blue, and what is left
OFTEN = 2.0                                                           # the light of a point times this multiplies the picture
# the settings of a street of the game (all others are 0): from there on they are changed
STREET = {28: 4.33, 29: 48, 32: 1.2, 33: 1.2, 58: 1, 60: 1, 61: 1, 64: 1, 126: -2.07, 127: -.17, 129: 1, 144: 1, 146: 2, 156: 19, 157: 19, 158: 19, 159: 19, 162: 24, 163: 24, 166: 24, 167: 24, 170: 24, 171: 24, 174: 24, 175: 24, 183: -1}
KEPT = 145                                                            # a whole number between the others: it stays as the ground has it
SOLID = bytes.fromhex('3e00000000000000403ef30720000000')            # the purpose of a solid mesh: for everything that walks, drives or falls
STUFF = {'road': 0x6AC5, 'stone': 0x3053}                             # what it is made of, for feet and tires: cobblestone, rock


class Other(Exception):
    """the pieces are not as expected"""


def numbers(wide):
    """the 184 settings of its paint"""
    o = [float(STREET.get(k, 0)) for k in range(184)]
    for k in range(4):
        o[52 + k], o[68 + k], o[76 + k], o[80 + k], o[84 + k], o[88 + k], o[92 + k], o[96 + k] = 1.2, .15, 1.0, .5, .5, 1.0, 0.0, .60
        o[112 + k], o[116 + k], o[120 + k] = 1.0, OFTEN, 1.0
        o[28 + k] = 512 / wide[0]                                     # the stone lies in the first layout, stains, moss and cobblestone in the second
        o[36 + k] = 1.0 if k == 0 else 2.0
    o[32] = o[33] = 1 / (.036 * wide[1])
    o[124], o[56], o[130] = 1.0, 1.0, 0.0
    return o


def faced(x, y, z):
    """the way a point looks, folded into two numbers of 10 bits"""
    s = abs(x) + abs(y) + abs(z) or 1.0
    x, y, z = x / s, y / s, z / s
    if z < 0:
        x, y = (1 - abs(y)) * (1 if x >= 0 else -1), (1 - abs(x)) * (1 if y >= 0 else -1)
    return 0x80000000 | min(1023, max(0, round((x + 1) * 511.5))) | min(1023, max(0, round((y + 1) * 511.5))) << 10


def runs(x, y, z):
    """the way the pictures run at a point"""
    n = math.sqrt(x * x + y * y + z * z) or 1.0
    a, b, c = (min(1023, max(0, round((v / n + 1) * 511.5))) for v in (x, y, z))
    return 0xC0000000 | a | b << 10 | c << 20


def as_picture(v):
    """a light as the game reads it out of a colour"""
    v = min(1.0, max(0.0, v))
    return round(255 * (12.92 * v if v <= .0031308 else 1.055 * v ** (1 / 2.4) - .055))


def paint(system, pictures):
    """the shell's paint: where its settings begin, and for each of its pictures which one shall stand there"""
    s = bytearray(system)
    lead = lambda at: U('<Q', s, at)[0] - 0x50000000
    head = lead(lead(lead(0x10) + 0x10))
    ways, block = lead(head + 0x10), lead(lead(head + 8))
    here = U('<f', s, block + 4 * KEPT)[0]
    if block + 4 * 184 > ways or abs(U('<f', s, block + 4 * 183)[0] + 1) > 1e-6:       # its last setting is -1; behind it stands the list of its pictures
        raise Other('the settings of the paint')
    old = {}
    for ground, three in zip(PLACES, pictures):
        for place, (number, small) in zip(ground, three):
            at = lead(ways + 8 * place)
            name = lead(at + 0x30)
            old.setdefault(name, (number, small))
            if old[name] != (number, small):
                raise Other('two places of the paint share a picture')
            if U('<Q', s, name - 16)[0] != 6:
                raise Other('a picture of the paint')
    return s, block, here, old


def model(maker, name, pictures, wide, mesh, solids, mould):
    """one bridge: a whole file"""
    P, T = mesh.p, mesh.t
    n, many = len(P), len(T)
    if n > 65535 or many > 65535:
        raise Other('a bridge of %d points and %d triangles' % (n, many))
    way = [[0.0, 0.0, 0.0] for _ in P]
    for a, b, c in T:                                                 # which way the pictures run on it: from its triangles
        A, B, C = P[a], P[b], P[c]
        u1, v1, u2, v2 = B[6] - A[6], B[7] - A[7], C[6] - A[6], C[7] - A[7]
        d = u1 * v2 - u2 * v1
        if abs(d) < 1e-9:
            continue
        g = 1 if d > 0 else -1
        for k in range(3):
            w = ((B[k] - A[k]) * v2 - (C[k] - A[k]) * v1) * g
            for i in (a, b, c):
                way[i][k] += w
    F, W = ctypes.c_float, ctypes.c_uint32
    share = lambda v: min(255, max(0, round(255 * v)))
    nr = (W * n)(*[faced(*p[3:6]) for p in P])
    col = (W * n)(*[as_picture(p[8] / OFTEN) | as_picture(p[9] / OFTEN) << 8 | as_picture(p[10] / OFTEN) << 16 | 0xFF000000 for p in P])
    mix = (W * n)(*[share(p[11]) | share(p[12]) << 8 | share(p[13]) << 16 | 0xFF000000 for p in P])
    uv = (F * (2 * n))(*[v * (2 / 3 * wide[1] / 2 if p[14] > .5 else 1) for p in P for v in p[6:8]])      # the picture of cobblestone covers three metres
    o, off, q = (ctypes.c_int * 6)(), (ctypes.c_int * 9)(), (F * 6)()
    k = maker.d.loose_mesh(n, (F * (3 * n))(*[c for p in P for c in p[:3]]), nr, col, mix, uv, many, (ctypes.c_int * (3 * many))(*[i for t in T for i in t]), maker.head, maker.ids,
                           maker.points, len(maker.points), maker.index, len(maker.index), o, off, q)
    if k != n:
        raise Other('the stones of a bridge could not be written (%d)' % k)
    for i, (p, w) in enumerate(zip(P, way)):
        d = sum(a * b for a, b in zip(w, p[3:6]))                     # along the stone, not into it
        w = [a - d * b for a, b in zip(w, p[3:6])]
        if math.hypot(*w) < 1e-9:
            w = [p[4], -p[3], 0.0] if abs(p[5]) < .9 else [1.0, 0.0, 0.0]
        PUT('<I', maker.points, off[2] + 4 * i, runs(*w))
    system, graphics = maker.finish(o, off, q)
    s = bytearray(system)
    s[maker.at['name']:maker.at['name'] + 32] = (name + '.#dr').encode().ljust(32, b'\0')
    s += bytes(-len(s) % 16)
    if U('<Q', s, 0xC8)[0]:
        raise Other('a shell that is solid already')
    PUT('<Q', s, 0xC8, solids.BASE + len(s))
    s += solids.solid(mould, [mesh.firm], len(s))
    return resource(s, graphics, 0xB, 1), list(q)


def firm(bridge, solids, mould):
    """its solid shape: the way over it, walls, parapets, the undersides of its arches"""
    points, known, shapes = [], {}, []
    for corners, kind in bridge.solid():
        t = []
        for p in corners:
            k = tuple(round(c, 4) for c in p)
            if k not in known:
                known[k] = len(points)
                points.append(k)
            t.append(known[k])
        if len(set(t)) == 3:
            shapes.append((bytearray(struct.pack('<4B6H', 0, 0, 0, 0, *t, 0, 0, 0)), STUFF[kind], 0))
    return solids.Mesh(SOLID, solids.pick(mould, 0, []).head, points, shapes)


def _keep(path, data):
    with open(path + '.new', 'wb') as h:
        h.write(data)
    os.replace(path + '.new', path)


def ready(pieces, ground, kit):
    """pieces: the folder "Road pieces"; ground: the folder with the moulds of the ground; kit: Building Kit. True: they are there"""
    mark = 'stone bridges %d\n' % VERSION + ''.join('%s %s\n' % q for q in NAMES.items())
    at = lambda n: os.path.join(pieces, n)
    try:
        with open(at(MARK), encoding='ascii') as h:
            if h.read() == mark and all(os.path.exists(at(n + '.zdr')) for n in NAMES.values()):
                return True
    except OSError:
        pass
    if not all(os.path.exists(p) for p in (at('strips.txt'), at('lines.txt'), at(LIST + '.ztyp'), os.path.join(ground, 'piece.bin'), os.path.join(ground, 'solid.bin'))):
        return False
    tools = os.path.join(kit, 'Library tools')
    if tools not in sys.path:
        sys.path.append(tools)
    import solids
    with open(os.path.join(ground, 'solid.bin'), 'rb') as h:
        mould = h.read()
    mould = mould[16:] if mould[:4] == b'RSC8' else mould
    with open(at(LIST + '.ztyp'), 'rb') as h:
        known = bytearray(contents(h.read()))
    files, lines = {}, {}
    for letter, name in NAMES.items():
        maker = Maker(ground, 0.0)
        maker.soft = None
        stone = GREY if letter == 'C' else GRANITE
        pictures = stone, STAINED, MOSS, COBBLE
        s, block, here, old = paint(maker.system, pictures)
        for name_at, (number, small) in old.items():
            PUT('<II', s, name_at - 8, small, 0)
            PUT('<Q', s, name_at + 8, number)
        settings = numbers(WIDE[letter])
        PUT('<184f', s, block, *settings)
        PUT('<f', s, block + 4 * KEPT, here)
        maker.system = bytes(s)
        bridge = stonework.Bridge(stonework.FINE, **dict(stonework.DESIGNS[letter], **CUT[letter]))
        mesh = bridge.make()
        mesh.firm = firm(bridge, solids, mould)
        files[name], box = model(maker, name, pictures, WIDE[letter], mesh, solids, mould)
        a = short(name)
        where = [i - 60 for i in range(60, len(known) - 7, 4) if U('<II', known, i) == (a, a)]
        if len(where) != 1:
            raise Other('the list of a piece of sea ground')
        low, high = box[:3], box[3:]
        mid = [(p + q) / 2 for p, q in zip(low, high)]
        PUT('<f', known, where[0], FAR[letter])
        PUT('<10f', known, where[0] + 8, *low, *high, *mid, math.dist(mid, high))
        PUT('<Q', known, where[0] - 8, 0x02020020)                    # its solid shape counts, and it stands still
        PUT('<I', known, where[0] + 48, 0x02020020)
        known[where[0] + 120] = 3
        known[where[0] + 88:where[0] + 104] = bytes(16)               # what the old land knew about that piece of its ground
        lines['V %016x' % long(name)] = 'V %016x %s' % (long(name), ' '.join('%016x' % p[0] for g in pictures for p in g))
    taken = {'%016X' % long(n) for n in NAMES.values()}
    with open(at('strips.txt'), encoding='utf-8') as h:
        strips = [l for l in h.read().split('\n') if l and l.split()[0] not in taken]
    with open(at('lines.txt'), encoding='utf-8') as h:
        text = [lines.get(l[:18], l) for l in h.read().split('\n') if l]
    for name, data in files.items():
        _keep(at(name + '.zdr'), data)
    _keep(at(LIST + '.ztyp'), resource(known, b'', 0, 3))
    _keep(at('lines.txt'), ('\n'.join(text) + '\n').encode())
    _keep(at('strips.txt'), ('\n'.join(strips) + '\n').encode())
    _keep(at(MARK), mark.encode())
    return True
