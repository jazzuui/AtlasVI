"""arches.py: the arches of rock of the Library as pieces of the game.

Their shapes are grown out of numbers by fast.dll (arches.hpp). Here they get the paint of the mountains' rock with the game's own pictures, a solid shape inside, and the names of old deep sea ground that no map of AtlasVI shows:
the game knows the numbers of those files, so they may ask for its pictures, and the road pieces keep all of theirs. The arches have a list of kinds of their own.

ready(to, pieces, ground, kit, kinds) makes what is missing in the folder <to>: all arches in each of these kinds of rock. It is done once for a kind of rock, in a few seconds. The finished pieces hold pictures' numbers and moulds of the
game, so they are made on each PC and never shared.

painted(folder, plan, out): the game draws every arch of one shape out of the same file, so an arch that somebody painted is a copy of its own, a skin. SKINS names are kept free for such copies. The game has to know their files from its start
on: so <to>\\blank holds one with nothing in it for each, and a map that has painted arches brings its own."""
import ctypes
import json
import math
import os
import struct
import sys
from concurrent.futures import ProcessPoolExecutor

import rock
from bridges import KEPT, LIST, SOLID, Other, _keep, as_picture
from formats import PUT, U, beside, contents, long, resource, short
from pieces import Maker, fast

VERSION = 3                                                           # another number: they are made anew
MARK, OWN = 'arches.txt', 'atlasvi_rocks.ztyp'
CELLS, ROOM = ('n16_w05', 'n15_w06', 'n16_w06'), 32                   # 64 pieces of sea ground each: the number of a name is shape + ROOM * kind of rock
SPARE, SKINS = 24, 48                                                 # so many shapes there may be one day; the names behind them, eight for each kind of rock, are for painted copies
WIDE, GRASS, FAR = 12.0, 5.0, 3500.0                                  # one picture of rock covers so many metres, one of grass; from so far away one sees an arch
STONE = 0x3053                                                        # what it is made of, for feet and tires: rock
TINT = {'brown': ((1.12, 1.03, .92), (1.42, 1.15, .93)), 'sandstone': ((1, .96, .9), (1, .96, .9))}      # as kind_of() in rock.hpp: cool and warm light on the rock
ROCK, FACE = (14, 4, 15, 12, 0, 10), (9, 5, 11, 13, 1, 7)             # where the paint names the pictures: rock in the first and in the second layout; grass, and what grows on it


def name(shape, kind):
    i = shape + ROOM * kind
    return '%s_%03d_hd' % (CELLS[i // 64], i % 64 + 1)


def skin(n):
    """the name of a painted copy, 0 to SKINS - 1"""
    return name(SPARE + n % (ROOM - SPARE), n // (ROOM - SPARE))


def grown(shape):
    """one arch: its points and triangles, and its solid shape"""
    b = (ctypes.c_ubyte * (8 << 20))()
    d = fast()
    size = d.arch(shape, b, len(b))
    if size <= 0:
        raise Other('arch %d did not grow' % (shape + 1))
    b = ctypes.string_at(b, size)
    n, m = U('<2i', b, 0)
    at, o = 8, []
    for wide, kind in ((12, ctypes.c_float), (4, ctypes.c_uint32), (4, ctypes.c_uint32), (4, ctypes.c_uint32), (8, ctypes.c_float), (8, ctypes.c_float), (8, ctypes.c_float)):
        o.append((kind * (n * wide // 4)).from_buffer_copy(b, at))
        at += n * wide
    o.append((ctypes.c_uint16 * (3 * m)).from_buffer_copy(b, at))
    at += 6 * m
    many, tris = U('<2i', b, at)
    at += 8
    firm = [U('<3f', b, at + 12 * i) for i in range(many)], [U('<3i', b, at + 12 * many + 12 * i) for i in range(tris)]
    return n, m, o, firm


def paint(system, kind):
    """the paint of the mountains' rock: it takes both layouts of a point, so the pictures run up a wall and over the top without being drawn out"""
    s = bytearray(system)
    block, sides = rock.settings_at(s), {0: 1, 1: 2}
    here = U('<f', s, block + 4 * KEPT)[0]
    f = rock.paint(U('<184f', s, block), True, kind, sides)
    f[28] = f[29] = 512 / WIDE
    f[30] = f[31] = 512 / GRASS
    f[32] = f[33] = 1 / (.036 * WIDE)
    f[36:40] = 1.0, 2.0, 1.0, 1.0                                     # rock, rock from the other side, grass, what grows on it: the layout of each
    f[112:116], f[120:124] = [1.0] * 4, [1.0, 1.0, 0.0, 0.0]
    f[124], f[130] = 1.0, 0.0
    PUT('<184f', s, block, *f)
    PUT('<f', s, block + 4 * KEPT, here)
    lead = lambda at: U('<Q', s, at)[0] - 0x50000000
    ways, old = lead(lead(lead(lead(0x10) + 0x10)) + 0x10), {}
    for place, (number, small) in rock.pictures(kind, sides).items():
        if place == 16:
            continue
        at = lead(lead(ways + 8 * place) + 0x30)
        if old.setdefault(at, number) != number:
            raise Other('two places of the paint share a picture')
        PUT('<II', s, at - 8, small, 0)
        PUT('<Q', s, at + 8, number)
    used = [U('<Q', s, lead(lead(ways + 8 * place) + 0x30) + 8)[0] for place in ROCK + FACE]
    return bytes(s), list(dict.fromkeys(used))


def model(maker, called, kind, shape, solids, mould):
    """one arch in one kind of rock: a whole file, and the box it stands in"""
    n, m, (xyz, facing, way, mix, one, two, light, tri), (points, faces) = shape
    cool, warm = TINT.get(rock.KINDS[kind], ((1, 1, 1), (1, 1, 1)))
    known, col = {}, (ctypes.c_uint32 * n)()
    for i in range(n):
        s, w = round(light[2 * i], 3), round(light[2 * i + 1], 2)     # so few steps that most of them come again
        c = known.get((s, w))
        if c is None:
            r, g, b = (as_picture(s * (p + (q - p) * w) / 2) for p, q in zip(cool, warm))
            c = known[s, w] = r | g << 8 | b << 16 | 0xFF000000
        col[i] = c
    o, off, q = (ctypes.c_int * 6)(), (ctypes.c_int * 9)(), (ctypes.c_float * 6)()
    k = maker.d.loose_mesh(n, xyz, facing, col, mix, one, m, (ctypes.c_int * (3 * m))(*tri), maker.head, maker.ids, maker.points, len(maker.points), maker.index, len(maker.index), o, off, q)
    if k != n:
        raise Other('an arch could not be written (%d)' % k)
    ctypes.memmove(ctypes.addressof(maker.points) + off[2], way, 4 * n)
    ctypes.memmove(ctypes.addressof(maker.points) + off[7], (ctypes.c_float * (2 * n))(*[v * .036 for v in two]), 8 * n)
    system, graphics = maker.finish(o, off, q)
    s = bytearray(system)
    s[maker.at['name']:maker.at['name'] + 32] = (called + '.#dr').encode().ljust(32, b'\0')
    s += bytes(-len(s) % 16)
    if U('<Q', s, 0xC8)[0]:
        raise Other('a shell that is solid already')
    PUT('<Q', s, 0xC8, solids.BASE + len(s))
    firm = solids.Mesh(SOLID, solids.pick(mould, 0, []).head, points, [(bytearray(struct.pack('<4B6H', 0, 0, 0, 0, *t, 0, 0, 0)), STONE, 0) for t in faces])
    s += solids.solid(mould, [firm], len(s))
    return resource(s, graphics, 0xB, 1), list(q)


def shares(data):
    """where in the file of an arch the shares of its grounds stand (four bytes a point: rock, rock from the other side, grass, and what is left is what grows on it), and how many points it has"""
    lead = lambda at: 16 + (U('<Q', data, at)[0] & 0xFFFFFFF)
    model = lead(lead(lead(16 + 0x50)))
    points = lead(lead(lead(model + 8)) + 8)
    form = lead(points + 0x40)
    if U('<Q', data, points + 24)[0] >> 28 != 6 or data[form + 0xD0 + 25] != 4:
        raise Other('the points of an arch')
    return lead(points + 24) + (U('<I', data, 8)[0] & 0x7FFFFFF0) + U('<I', data, form + 4 * 25)[0], U('<I', data, form + 0x138)[0] >> 10


def copied(data, called, mix=None):
    """the file of an arch under another name. mix: the shares of its grounds, else they stay"""
    d = bytearray(data)
    system = U('<I', d, 8)[0] & 0x7FFFFFF0
    at = d.find(b'_hd.#dr\0', 16, 16 + system)
    if at < 23 or d.find(b'_hd.#dr\0', at + 1, 16 + system) >= 0 or len(called) != 14:
        raise Other('the name in the file of an arch')
    d[at - 11:at + 3] = called.encode()
    if mix:
        at, n = shares(d)
        if len(mix) != 4 * n:
            return None                                               # another number of points: it was painted on another shape
        d[at:at + 4 * n] = mix
    return bytes(d)


def new_list(mould, entries):
    """a list of kinds with exactly these lines, in the form of the road pieces' own list"""
    d = bytearray(mould)
    table, many, root = U('<Q', d, 0x38)[0] - 0x50000000, U('<4H', d, 0x48)[2], U('<I', d, 0x20)[0]
    block = [U('<IIQ', d, table + 16 * i) for i in range(many)]
    at = block[root - 1][2] - 0x50000000
    where = []                                                        # the word of the head that names the pointers to the lines, and how many: 88 lines of 184 bytes
    for q in range(at, at + block[root - 1][1] - 11, 4):
        names, one, two = U('<Q2H', d, q)
        if 0 < names <= many and names != root and one and one == two:
            lines = U('<Q', d, block[names - 1][2] - 0x50000000)[0] & 0xFFFFF
            if 0 < lines <= many and block[lines - 1][1] == one * 184:
                where.append((q, names, lines))
    if len(where) != 1:
        raise Other('the list of kinds')
    spot, names, lines = where[0]
    d += bytes(-len(d) % 16)
    first = len(d)
    d += b''.join(entries)
    d += bytes(-len(d) % 16)
    second = len(d)
    d += b''.join(struct.pack('<Q', lines | i * 184 << 20) for i in range(len(entries)))
    PUT('<IQ', d, table + 16 * (lines - 1) + 4, len(entries) * 184, 0x50000000 + first)
    PUT('<IQ', d, table + 16 * (names - 1) + 4, len(entries) * 8, 0x50000000 + second)
    PUT('<Q2H', d, spot, names, len(entries), len(entries))
    return d


def entry(like, called, box):
    """the line of one arch: a road piece's line with another name and size, and its solid shape is its own"""
    e, low, high = bytearray(like), box[:3], box[3:]
    mid = [(p + q) / 2 for p, q in zip(low, high)]
    for at in (8, 32):
        PUT('<Q', e, at, long(called))
    for at in (116, 120, 128, 136):
        PUT('<I', e, at, short(called))
    for at in (160, 168):
        PUT('<Q', e, at, long('line of ' + called))
    PUT('<Q', e, 48, 0x02020020)
    PUT('<f', e, 56, FAR)
    PUT('<10f', e, 64, *low, *high, *mid, math.dist(mid, high))
    PUT('<I', e, 104, 0x02020020)
    e[144:160], e[176] = bytes(16), 3
    return bytes(e)


def _tools(kit):
    tools = os.path.join(kit, 'Library tools')
    if tools not in sys.path:
        sys.path.append(tools)
    import solids
    return solids


def _blank(ground, solids, mould):
    """an arch with nothing to see: a grain of rock deep down, solid as the others"""
    p, t = [(1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)], [(0, 2, 4), (2, 1, 4), (1, 3, 4), (3, 0, 4), (2, 0, 5), (1, 2, 5), (3, 1, 5), (0, 3, 5)]
    p, n, m = [(.2 * x, .2 * y, .2 * z - 15) for x, y, z in p], len(p), len(t)
    f, w = lambda *v: (ctypes.c_float * len(v))(*v), lambda *v: (ctypes.c_uint32 * len(v))(*v)
    maker = Maker(ground, 0.0)
    maker.soft = None
    maker.system, _ = paint(maker.system, 1)
    shape = n, m, (f(*sum(p, ())), w(*[0x8007FDFF] * n), w(*[0xDFF7FDFF] * n), w(*[0xFF0000FF] * n), f(*[0.0] * 2 * n), f(*[0.0] * 2 * n), f(*[1.0] * 2 * n), (ctypes.c_uint16 * (3 * m))(*sum(t, ()))), (p, t)
    return model(maker, skin(0), 1, shape, solids, mould)[0]


def _one(a):
    """one shape in all the kinds of rock that are asked for (in a process of its own)"""
    shape, kinds, to, ground, kit = a
    solids = _tools(kit)
    with open(os.path.join(ground, 'solid.bin'), 'rb') as h:
        mould = h.read()
    mould, it, box, lines = mould[16:] if mould[:4] == b'RSC8' else mould, grown(shape), None, []
    for kind in kinds:
        maker, called = Maker(ground, 0.0), name(shape, kind)
        maker.soft = None
        maker.system, used = paint(maker.system, kind)
        data, box = model(maker, called, kind, it, solids, mould)
        _keep(os.path.join(to, called + '.zdr'), data)
        lines.append('V %016x %s' % (long(called), ' '.join('%016x' % p for p in used)))
    return shape, box, lines


def wanted(folder):
    """the kinds of rock a map asks for: the one it is built with, and those its arches already have"""
    try:
        with open(os.path.join(folder, 'plan.json'), encoding='utf-8') as h:
            plan = json.load(h)
    except (OSError, ValueError):
        return [1]                                                    # nothing saved yet: brown, as every new map begins
    q = plan.get('rock')
    of = {long(name(s, k)): k for k in range(len(rock.KINDS)) for s in range(SPARE)}
    o = {(rock.KINDS.index(q['kind']) if q.get('kind') in rock.KINDS else 0) if isinstance(q, dict) and ('steep' in q or q.get('kind')) else 1}
    for t in plan.get('things') or ():
        try:
            k = of.get(int(str(t['model']), 16))
        except (KeyError, TypeError, ValueError):
            continue
        if k is not None:
            o.add(k)
    return sorted(o)


def made(to):
    """the kinds of rock that are there already"""
    try:
        with open(os.path.join(to, MARK), encoding='ascii') as h:
            text = h.read().split('\n')
    except OSError:
        return []
    count = fast().arch_count()
    if len(text) < 2 or text[0] != 'rock arches %d' % VERSION or not all(os.path.exists(os.path.join(to, 'blank', skin(n) + '.zdr')) for n in range(SKINS)):
        return []
    kinds = [rock.KINDS.index(k) for k in text[1].split() if k in rock.KINDS]
    return [k for k in kinds if all(os.path.exists(os.path.join(to, name(s, k) + '.zdr')) for s in range(count))]


def ready(to, pieces, ground, kit, kinds):
    """to: the folder "Rock arches"; pieces: the folder "Road pieces" beside it; ground: the folder with the moulds of the ground; kit: Building Kit. True: they are there"""
    have = made(to)
    if set(kinds) <= set(have):
        return True
    if not all(os.path.exists(p) for p in (os.path.join(pieces, LIST + '.ztyp'), os.path.join(ground, 'piece.bin'), os.path.join(ground, 'solid.bin'))):
        return False
    with open(os.path.join(pieces, LIST + '.ztyp'), 'rb') as h:
        known = contents(h.read())
    a = short('n15_w05_001_hd')
    like = [i - 116 for i in range(116, len(known) - 7, 4) if U('<II', known, i) == (a, a)]
    if len(like) != 1:
        raise Other('the list of a piece of sea ground')
    like, count, new = known[like[0]:like[0] + 184], fast().arch_count(), sorted(set(kinds) - set(have))
    os.makedirs(to, exist_ok=True)
    if not have:                                                      # what an older AtlasVI grew here is no longer the same arch
        for p in [os.path.join(to, name(s, k) + '.zdr') for k in range(len(rock.KINDS)) for s in range(SPARE)]:
            if os.path.exists(p):
                os.remove(p)
    with ProcessPoolExecutor(max(1, min(8, (os.cpu_count() or 4) // 2)), initializer=beside) as ex:
        done = sorted(ex.map(_one, [(s, new, to, ground, kit) for s in range(count)]))
    every, boxes = sorted(set(have) | set(new)), {s: b for s, b, _ in done}
    if not have:                                                      # the painted copies: nothing yet, but the game shall know them. Any of them may be of any rock, so it may ask for the pictures of all
        with open(os.path.join(ground, 'solid.bin'), 'rb') as h:
            mould = contents(h.read())
        nothing, blank, maker = _blank(ground, _tools(kit), mould), os.path.join(to, 'blank'), Maker(ground, 0.0)
        os.makedirs(blank, exist_ok=True)
        for n in range(SKINS):
            _keep(os.path.join(blank, skin(n) + '.zdr'), copied(nothing, skin(n)))
        may = ' '.join('%016x' % p for p in dict.fromkeys([*_named(maker.system), *(p for k in range(len(rock.KINDS)) for p in paint(maker.system, k)[1])]))
        done.append((None, None, ['V %016x %s' % (long(skin(n)), may) for n in range(SKINS)]))
    keep = []
    if have:
        with open(os.path.join(to, 'lines.txt'), encoding='utf-8') as h:
            keep = [l for l in h.read().split('\n') if l]
    fresh = [l for _, _, q in done for l in q]
    mine = {l[:18] for l in fresh}
    biggest = [f(b[i] for b in boxes.values()) for i, f in enumerate((min, min, min, max, max, max))]
    _keep(os.path.join(to, OWN), resource(new_list(known, [entry(like, name(s, k), boxes[s]) for k in every for s in range(count)] + [entry(like, skin(n), biggest) for n in range(SKINS)]), b'', 0, 3))
    _keep(os.path.join(to, 'lines.txt'), ('\n'.join([l for l in keep if l[:18] not in mine] + fresh) + '\n').encode())
    _keep(os.path.join(to, MARK), ('rock arches %d\n%s\n' % (VERSION, ' '.join(rock.KINDS[k] for k in every))).encode())
    return True


def _named(system):
    """the pictures of the four grounds that a paint names"""
    lead = lambda at: U('<Q', system, at)[0] - 0x50000000
    ways = lead(lead(lead(lead(0x10) + 0x10)) + 0x10)
    return [U('<Q', system, lead(lead(ways + 8 * place) + 0x30) + 8)[0] for place in ROCK + FACE]


def home():
    """the folder "Rock arches" of this AtlasVI"""
    return os.environ.get('ATLASVI_ARCHES') or os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Building Kit', 'Ground', 'Rock arches'))


def skins(folder, plan):
    """what is painted in a plan: {number of the copy: (number of the arch it is a copy of, the shares of its grounds or None)}"""
    out, q = {}, plan.get('skins')
    if not q:
        return out
    with open(os.path.join(folder, 'skins.bin'), 'rb') as h:
        b = h.read()
    if b[:4] != b'SKN1':
        raise ValueError('the painted arches cannot be read')
    at = 8
    for _ in range(U('<I', b, 4)[0]):
        n, points, of = U('<IIQ', b, at)
        at += 16
        out[n] = of, bytes(b[at:at + 4 * points]) or None
        at += 4 * points
    if at != len(b):
        raise ValueError('the painted arches cannot be read')
    return out


def painted(folder, plan, out, ground):
    """the files of the arches that somebody painted, into the folder <out>. Gives back how many"""
    want = {t.get('skin') for t in plan.get('things') or () if isinstance(t, dict)} - {None, 0}
    if not want:
        return 0
    of, to, done, kinds = {long(name(s, k)): (s, k) for k in range(len(rock.KINDS)) for s in range(SPARE)}, home(), 0, {}
    for n, (arch, mix) in sorted(skins(folder, plan).items()):
        if n not in want or arch not in of or not 0 < n <= SKINS:
            continue
        shape, kind = of[arch]
        p = os.path.join(to, name(shape, kind) + '.zdr')
        if not os.path.exists(p):                                     # a kind of rock that this AtlasVI has not grown yet
            ready(to, os.path.join(os.path.dirname(to), 'Road pieces'), ground, os.path.abspath(os.path.join(to, '..', '..')), sorted({*made(to), kind}))
        with open(p, 'rb') as h:
            data = h.read()
        got = copied(data, skin(n - 1), mix)
        if got is None:
            print('CAREFUL, the paint of an arch does not fit its shape any more, it is there without it', flush=True)
            got = copied(data, skin(n - 1))
        with open(os.path.join(out, skin(n - 1) + '.zdr'), 'wb') as h:
            h.write(got)
        done += 1
    return done


def library(assets, boxes):
    """for the makers of AtlasVI: the list the Library reads, with each arch in the first kind of rock"""
    group, kind = 'Roads', 'Rock arches'
    row = b''.join(struct.pack('<Q6f', long(name(s, 0)), *b) for s, b in enumerate(boxes))
    _keep(os.path.join(assets, group, kind + '.bin'), b'THG1' + struct.pack('<3I', 1, 1, len(boxes)) + group.encode().ljust(24, b'\0') + kind.encode().ljust(28, b'\0') + struct.pack('<3I', 0, 0, len(boxes)) + row)
    _keep(os.path.join(assets, group, kind + '.txt'), ''.join('0x%016X  rock arch %d\n' % (long(name(s, 0)), s + 1) for s in range(len(boxes))).encode())
