"""moulds.py: makes the moulds of a ground piece out of four single files of the person's own game. Only the moulds stay, on this PC; the tools hold nothing of the game.

A piece of ours is the shell of a small ground piece with one new part in it. That part wears the game's paint that mixes four kinds of ground at every point; which pictures the four kinds show is ours."""
import json
import os
import struct

import sharp
from formats import GFX, PUT, SYS, Pieces, U

ARCHIVE, GROUND = 'levels.rpf', 'levels/americas/map/terrain/'
SHELL = 'n01_w13_n04_w16/n01_w13', 'n01_w13_035_hd'
PAINT = 'n05_w09_n08_w12/n07_w09', 'hash_00a49731d8eb4a9c', 11       # a piece with that paint, and which of its paints it is
LOOK = 'n05_w05_n08_w08/n05_w08', 'hash_d686bace25d5f16c', 39        # a part that uses all four kinds and has no colours of its own: its settings
SOLID = 'n01_w13_n04_w16/n01_w16', 'n01_w16_52'                      # a square of solid ground
FAMILY = 0x360E396B                                                  # the number of this family of paints
SETTINGS = 736                                                       # how many bytes of settings it has

# The pictures by number, and the short number that stands beside each: fresh grass, sand with moss, leaves on the jungle's floor, golden sand; black, flat, and the patches that break up the edges
GRASS = (0x5F4F90797712B5D3, 0x2E216FF3), (0x3E0C09BC3C53E997, 0x66044D9A), (0x8789371C91F6BDE8, 0x184FB0DE)
MOSS = (0x51F1FE31267621C0, 0xBE29A9F9), (0x63938B0F18F177EB, 0xF870FB3A), (0xDB09C836D1D00D9B, 0x0BA41BCC)
LEAVES = (0xB9672769AAE6AA3D, 0x503FF58A), (0x729A7B7FE99DDB1A, 0xE9EFB0CA), (0x99552B85441AE464, 0xD4BF375D)
SAND = (0x1DE9B2B6FDED084B, 0x9E4B4976), (0xDC0E77720AA10DE2, 0xA71A27AC), (0x859FD77D81EC1D56, 0x3450E71F)
BLACK, FLAT, PATCHES = (0x3FB347DACE547EF9, 0x91EA5F81), (0x984614F3CA6C6FD5, 0x46D71847), (0xCB8D9CF02261F7E2, 0xEF2F9EDC)
PLACES = {9: GRASS[0], 5: GRASS[1], 11: GRASS[2], 12: MOSS[0], 0: MOSS[1], 10: MOSS[2], 13: LEAVES[0], 1: LEAVES[1], 7: LEAVES[2], 14: SAND[0], 4: SAND[1], 15: SAND[2], 2: BLACK, 3: BLACK, 8: FLAT, 16: PATCHES}
PICTURES = sorted({p[0] for p in PLACES.values()})
ROAD_PICTURES = [0x18E903E65817E41B, 0x392832A8BB6AFC90, 0x3AC4F8C8E4088FAF, 0x44CC8FA18A6B1FB2, 0xC16AF270FA7D0171, 0xF8157AF6839AA902]      # what the editor's road pieces wear
POINT = {0: (8, 16), 4: (4, 41), 9: (4, 24), 24: (4, 28), 25: (4, 28), 26: (4, 28), 28: (8, 16), 29: (8, 16), 30: (8, 16)}      # what this paint knows of each point: bytes and form

# Soft light and dark on land (fast\shade.cpp): the light of a point times `often` multiplies the colour of the pictures there, 1 = as the picture is. What each number is: see there, in this order
SOFT = dict(
    often=2.0, level=(.90, .965, .87),
    slow=(.70, .60, .30), lush=(.87, .93, .90), fresh=(1.14, 1.085, 1.0),
    size=(90.0, 34.0, 11.0), weight=(1.0, .80, .50), dark=(.78, .76, .80), light=(1.22, 1.19, 1.08),
    sand_dark=(.86, .84, .81), sand_light=(1.07, 1.06, 1.05), sand=(.55, .75),
    bend=(12.0, 140.0), small=(1.8, 14.0), second=(5.6, 31.0), far=(.5, .25))
POINT = {0: (8, 16), 4: (4, 41), 9: (4, 24), 24: (4, 28), 25: (4, 28), 26: (4, 28), 28: (8, 16), 29: (8, 16), 30: (8, 16)}      # what this paint knows of each point: bytes and form


class Other(Exception):
    """the game has something in another form than expected"""


def _need(yes, what):
    if not yes:
        raise Other(what)


def _paints(f, m):
    """where the paints of a model are listed: f.lead of the result + 8 * number"""
    return f.lead(f.lead(m.at + 0x10) + 0x10)


def _used(f, m):
    """which paint each part of a model wears"""
    return U('<%dH' % len(m.parts), f.system, f.lead(m.shapes[0] + 0x20))


def paint(raw, which, raw_look, look):
    """everything one part with this paint needs, taken from a part of the game that wears it"""
    f, q = Pieces(raw), Pieces(raw_look)
    m, n = f.models()[0], q.models()[0]
    s, t = bytes(f.system), bytes(q.system)
    h = f.lead(_paints(f, m) + 8 * which)
    k = q.lead(_paints(q, n) + 8 * _used(q, n)[look])
    _need(U('<I', s, h)[0] == FAMILY == U('<I', t, k)[0], 'the paint of its ground')
    p = m.parts[_used(f, m).index(which)]
    _need({a: v[1:] for a, v in p.lists.items()} == POINT, 'the points of its ground')
    table = f.lead(h + 0x20)
    a = q.lead(q.lead(k + 8))
    G, v = f.graphics, p.data(f, p.points_at)[0]
    head, order, at = bytes(G[v:v + 128]), sorted(p.lists, key=lambda e: p.lists[e][0]), {o: e for e, (o, _, _) in p.lists.items()}
    small = [f.lead(p.points_at + 0x28), f.lead(p.index_at + 0x28)]
    return dict(record=s[h:h + 0x40], settings=t[a:a + SETTINGS], table=s[table:table + 8 + 8 * s[table + 4]], part=s[p.at:p.at + 0x50], points=s[p.points_at:p.points_at + 0x50], index=s[p.index_at:p.index_at + 0x50], small=[s[o:o + 0x20] for o in small],
                format=s[p.format:p.format + 0x140], desc=s[p.desc:p.desc + 0x20], head=head, order=order, ids=[order.index(at[x >> 7]) if x else -1 for x in U('<23I', head)])


def piece(raw, p, places=PLACES, second=771.6):
    """the shell with one part in paint p that shows these pictures. Returns its first part, and where the numbers stand that differ from piece to piece"""
    f = Pieces(raw)
    m, = f.models()
    _need(len(m.shapes) == 1 and len(m.parts) == 1, 'a small ground piece')
    S, d, sh, at = f.system, m.at, m.shapes[0], {}
    for o in (m.parts[0].points_at, m.parts[0].index_at):          # the shell's own points and triangles stay behind
        PUT('<Q', S, o + 24, GFX)

    def add(b, align=16):
        S.extend(bytes(-len(S) % align))
        S.extend(b)
        return len(S) - len(b)

    def pointer(o, to):
        PUT('<Q', S, o, SYS + to)

    def link(picture):
        """the way to one picture; its short number stands in front of its (empty) name"""
        a = add(struct.pack('<QIIQQ', 6, picture[1], 0, 0, picture[0]))
        pointer(a + 16, a + 5)
        return add(bytes.fromhex('000000000000000000000000000000008009000000000000') + bytes(24) + struct.pack('<Q', SYS + a + 16) + bytes.fromhex('0000000001000100ff000100000001000000000000000000'))

    # the paint
    ways = [link(places[i]) if i in places else None for i in range(23)]
    block = add(bytes(16) + p['settings'] + b''.join(struct.pack('<Q', SYS + w if w is not None else 0) for w in ways))
    pointer(block, block + 16)
    pointer(block + 8, block + 16 + 0x70)
    table = add(p['table'])
    record = add(p['record'])
    PUT('<QQQQQ', S, record + 8, SYS + block, SYS + block + 16 + SETTINGS, 0, SYS + table, 0)
    book = f.lead(d + 0x10)
    pointer(book + 0x10, add(struct.pack('<Q', SYS + record)))
    PUT('<HH', S, book + 0x18, 1, 1)
    # the part: its points, its triangles, its own small records (the game writes into them while it loads)
    one, two = add(p['small'][0]), add(p['small'][1])
    form = at['format'] = add(p['format'])
    a = at['points'] = add(p['points'])
    pointer(a + 0x28, one)
    pointer(a + 0x40, form)
    b = at['index'] = add(p['index'])
    pointer(b + 0x28, two)
    e = at['desc'] = add(p['desc'])
    pointer(e, b)
    g = at['part'] = add(p['part'])
    pointer(g + 8, a)
    pointer(g + 0x40, e)
    # the model
    pointer(sh + 8, add(struct.pack('<Q', SYS + g)))
    for o in (0x10, 0x12, 0x16, 0x36):
        PUT('<H', S, sh + o, 1)
    S[sh + 0x35], S[sh + 0x30] = 2, 0
    at['box'] = add(bytes(32))
    pointer(sh + 0x18, at['box'])
    pointer(sh + 0x20, add(struct.pack('<H', 0)))
    # how big the pictures lie on the part, and which inner boxes it has
    x = f.lead(d + 0xB0)
    _need(U('<HH', S, x + 8) == (4, 4) and U('<HH', S, x + 0x38) == (1, 1) and U('<HH', S, f.lead(x + 0x20)) == (0, 1), 'a small ground piece')
    last = U('<H', S, f.lead(x + 0x30) + 2)[0]
    pointer(x, add(struct.pack('<4f', 16.0, second, 1.0, 0.0)))
    pointer(x + 0x30, add(struct.pack('<HH', 0, last)))        # without a box the game never asks for the sharp pictures (sharp.py)
    # the whole
    S[d + 0x80] |= 1
    S.extend(bytes(-len(S) % 16))
    at['name'], at['pages'] = f.lead(d + 0xA8), f.lead(d + 8)
    big = sorted((a + 24, b + 24))
    for o in big:
        PUT('<Q', S, o, 0)
    own = [o for o in range(0, len(S) - 7, 8) if o not in big and U('<Q', S, o)[0] >> 28 == 5 and (U('<Q', S, o)[0] & 0xFFFFFFF) < len(S)]
    return bytes(S), at, own, big


def ground_paint(read):
    return paint(read(ARCHIVE, GROUND + PAINT[0], PAINT[1]), PAINT[2], read(ARCHIVE, GROUND + LOOK[0], LOOK[1]), LOOK[2])


def soft(p):
    """the paint with the light of the points switched on. Four numbers belong together, one for each ground: golden sand, sand with moss, grass, leaves.
    112: the light multiplies the picture (and does not take the place of its colour); 116: how often it is taken; 120: how much it counts; 124: the switch for all; 130: 0 = everywhere, not only where the picture's mask says so. And sharp.py's"""
    c = list(struct.unpack('<184f', p['settings']))
    c[112:125] = [1.0] * 4 + [SOFT['often']] * 4 + [1.0] * 5
    c[130] = 0.0
    for k, v in sharp.SOFTER.items():
        c[k] = v
    return dict(p, settings=struct.pack('<184f', *c))


def make(read, folder):
    """read(archive, pack, name) -> the bytes of one file of the game"""
    os.makedirs(folder)
    p = soft(ground_paint(read))
    S, at, own, big = piece(read(ARCHIVE, GROUND + SHELL[0], SHELL[1]), p, second=SOFT['second'][0] ** 2)
    solid = read(ARCHIVE, GROUND + SOLID[0], SOLID[1])
    _need(solid[0x10:0x12] == b'\x06\x01', 'its solid ground')
    with open(os.path.join(folder, 'solid.bin'), 'wb') as h:
        h.write(solid)
    return keep(folder, S, at, own, big, p, SOFT) + 1


def keep(folder, S, at, own, big, p, greens=None):
    """a mould as three files, for pieces.Maker"""
    os.makedirs(folder, exist_ok=True)
    for name, data in (('piece.bin', S), ('head.bin', p['head'])):
        with open(os.path.join(folder, name), 'wb') as h:
            h.write(data)
    with open(os.path.join(folder, 'piece.json'), 'w') as h:
        q = dict(at=at, own=own, big=big, order=p['order'], ids=p['ids'], flags=U('<I', p['format'], 0x138)[0] & 0x3FF, last=p['desc'][12])
        if greens:
            q['soft'] = [n for v in greens.values() for n in (v if isinstance(v, tuple) else (v,))]
        json.dump(q, h)
    return 3
