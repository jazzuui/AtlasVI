"""roads.py: 88 blank pieces for roads. Each is a model of 448 loose squares; the editor bends them into roads while the game runs.

They wear the names of a piece of deep sea ground that no map of ours shows, so the game knows them already. Their paint is that of our ground with the pictures of a street, and the settings a street of the game has."""
import ctypes
import os
import struct

import moulds as M
from formats import U, PUT, Pieces, contents, long, resource, short
from pieces import Maker

BLOCK, LIST = 'n13_w05_n16_w08', 'n15_w05_long_0'                     # the ground that gives its names: where its list lies
STREET = 'n09_w05_n12_w08/n11_w06', 'n11_w06_005_hd'                 # a piece of the game with a street in it
SQUARES, REACH = 448, 96.0                                            # loose squares in a piece, and how far a bent one may reach from its middle, in metres
FAR = 3000.0                                                          # from so far away a road is seen
HOLDER = 0x58A3CD03F1355001                                           # the game's list that brings the names along: it is wanted from everywhere now
WANTED = '-20000.00 -20000.00 -20000.00 20000.00 20000.00 20000.00', '-2560.00 7168.00 -28.96 -2048.00 7680.00 -5.15'      # from where, and what stands in it (unchanged)
# dark asphalt with wear, and light asphalt: colour, height, facing of each
DARK = (0xF8157AF6839AA902, 0x924717A8), (0x44CC8FA18A6B1FB2, 0x80C1E1D8), (0x392832A8BB6AFC90, 0x0587F25B)
LIGHT = (0x3AC4F8C8E4088FAF, 0xCF63DB23), (0x18E903E65817E41B, 0xC5751F96), (0xC16AF270FA7D0171, 0x86FB239F)
PLACES = {9: DARK[0], 5: DARK[1], 11: DARK[2], 12: LIGHT[0], 0: LIGHT[1], 10: LIGHT[2], 13: LIGHT[0], 1: LIGHT[1], 7: LIGHT[2], 14: LIGHT[0], 4: LIGHT[1], 15: LIGHT[2], 2: M.BLACK, 3: M.BLACK, 8: M.FLAT, 16: M.PATCHES}
OURS = {132: 0.0, 133: 0.0, 134: 0.0, 135: 0.0, 116: .8, 118: 3.6, 121: 1.0, 122: 1.0}      # settings of ours: how bright the pictures are (116 to 119), and which of them take the points' own colour (120 to 123)
UP = 0x80080200                                                       # a square that looks straight up


def _street(read):
    """the settings of the paint of a street: the one that shows our dark asphalt"""
    f = Pieces(read(M.ARCHIVE, M.GROUND + STREET[0], STREET[1]))
    s, m = f.system, f.models()[0]
    first = f.lead(m.at + 0x10)
    for k in range(U('<H', s, first + 0x18)[0]):
        h = f.lead(f.lead(first + 0x10) + 8 * k)
        if U('<I', s, h)[0] != M.FAMILY or U('<H', s, h + 0x3A)[0] != M.SETTINGS + 184:
            continue
        way = f.lead(f.lead(h + 0x10) + 8 * 9)                        # its colour picture
        name = way is not None and f.lead(way + 0x30)
        if name and U('<Q', s, name + 8)[0] == DARK[0][0]:
            at = f.lead(f.lead(h + 8))
            return bytes(s[at:at + M.SETTINGS])
    raise M.Other('the paint of a street')


def _squares(maker):
    """the 448 squares of 1 m, in rows of 16, each with four points of its own"""
    n, xyz, uv, T = 4 * SQUARES, [], [], []
    for k in range(SQUARES):
        x, y, z = (k % 16) * 2.0 - 16, (k // 16) * 2.0 - 28, .01 * (k % 7)
        for a, b in ((x, y), (x + 1, y), (x + 1, y + 1), (x, y + 1)):
            xyz += [a, b, z]
            uv += [a, 512 - b]
        T += [4 * k + e for e in (0, 1, 2, 0, 2, 3)]

    def same(v):
        return (ctypes.c_uint32 * n)(*[v] * n)
    o, off, q = (ctypes.c_int * 6)(), (ctypes.c_int * 9)(), (ctypes.c_float * 6)()
    k = maker.d.loose_mesh(n, (ctypes.c_float * len(xyz))(*xyz), same(UP), same(0xFFFFFF), same(0xFF0000FF), (ctypes.c_float * len(uv))(*uv), 2 * SQUARES, (ctypes.c_int * len(T))(*T), maker.head, maker.ids,
                           maker.points, len(maker.points), maker.index, len(maker.index), o, off, q)
    if k != n:
        raise ValueError('the squares of the roads could not be made (%d)' % k)
    return maker.finish(o, off, q, ([-REACH] * 3, [REACH] * 3))


def _entries(system):
    """the pieces the list knows: [(name, where its entry begins)]. An entry starts with the distance from which the piece is seen; its box, middle and size follow, and its short number twice"""
    known = {short(n): n for n in ('%s_%03d%s_hd' % (LIST[:7], i, q) for i in range(1, 1000) for q in ('', *'abcd'))}
    out = []
    for at in range(60, len(system) - 7, 4):
        a, b = U('<II', system, at)
        if a == b and a in known:
            out.append((known.pop(a), at - 60))
    if len(out) < 40:
        raise M.Other('the list of a piece of sea ground')
    return out


def make(read, types, moulds, out):
    """read: as for moulds.make; types: the game's list LIST. Writes the pieces, their list, and two notes for the editor and the map loader; gives back how many files"""
    p = M.ground_paint(read)
    c = list(struct.unpack('<184f', _street(read)))
    for k, v in OURS.items():
        c[k] = v
    p['settings'] = struct.pack('<184f', *c)
    folder = os.path.join(moulds, 'road')
    M.keep(folder, *M.piece(read(M.ARCHIVE, M.GROUND + M.SHELL[0], M.SHELL[1]), p, PLACES, second=11.2225), p)      # one picture of asphalt covers 3.35 x 3.35 m, as on the game's own streets
    maker = Maker(folder, 0.0)
    system, graphics = _squares(maker)
    os.makedirs(out)
    known = bytearray(contents(types))
    names = _entries(known)
    for name, at in names:
        S = bytearray(system)
        S[maker.at['name']:maker.at['name'] + 32] = (name + '.#dr').encode().ljust(32, b'\0')
        with open(os.path.join(out, name + '.zdr'), 'wb') as h:
            h.write(resource(S, graphics, 0xB, 1))
        PUT('<f', known, at, FAR)
        PUT('<10f', known, at + 8, *[-REACH] * 3, *[REACH] * 3, 0.0, 0.0, 0.0, REACH * 1.7321)
    with open(os.path.join(out, LIST + '.ztyp'), 'wb') as h:
        h.write(resource(known, b'', 0, 3))
    pictures = sorted({v[0] for v in PLACES.values()})
    lines = ['P %016x %s %s' % (HOLDER, *WANTED)] + ['V %016x' % long(n) for n, _ in names] + ['U %016x' % v for v in pictures]
    for name, text in (('lines.txt', lines), ('strips.txt', ['%016X %08X %s' % (long(n), short(n), n) for n, _ in names])):
        with open(os.path.join(out, name), 'w', encoding='utf-8', newline='\n') as h:
            h.write('\n'.join(text) + '\n')
    return len(names) + 3
