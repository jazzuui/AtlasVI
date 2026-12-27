"""Picture books of the game (texture dictionaries): reads where each picture lies, paints it anew, writes the file so that the game takes it.

The order in which the picture's squares are stored (PATTERNS) and the file's head (resource) follow VISE's scripts stream-texture/ttpf.py and
stream-prop/rsc8.py, MIT License, Copyright (c) 2026 letilav0. See LICENSES.txt."""
import collections
import functools
import struct

from game import other_form

PATTERNS = [
    [1, 2, 3, 4, -1, -2, -3, -4, -5, 5, -6, 6],
    [0, 1, 2, 3, -1, -2, -3, 4, -4, 5, -5, 6],
    [0, 0, 1, 2, -1, -2, -3, 3, -4, 4, -5, 5],
    [0, 0, 0, 1, -1, -2, 2, 3, -3, 4, -4, 5],
    [0, 0, 0, 0, -1, -2, 1, 2, -3, 3, -4, 4],
]
TILE = 4096
#         format: (bytes of one piece, dots along one side of a piece)
FORMATS = {54: (2, 1), 56: (2, 1), 28: (4, 1), 87: (4, 1), 61: (1, 1), 71: (8, 4), 80: (8, 4), 77: (16, 4), 83: (16, 4), 95: (16, 4), 98: (16, 4)}


def resource(system, graphics):
    def pad(b):
        return bytes(b) + bytes(-len(b) % (0x10000 if len(b) > 0x10000 else 16))
    system, graphics = pad(system), pad(graphics)
    return struct.pack('<4I', 0x38435352, 0x1F03, len(system), 3 | len(graphics)) + system + graphics


def _spread(pattern, v, along):
    r = 0
    for bit, s in enumerate(pattern):
        if (s > 0) if along else (s < 0):
            r |= (v >> (abs(s) - 1) & 1) << bit
    return r


@functools.lru_cache(16)
def _places(piece, across, down, ta, td, tiles):
    """where each piece of a picture lies, row after row (the same for every picture of one size)"""
    pat = PATTERNS[piece.bit_length() - 1]
    xs = [(x // ta) * TILE | _spread(pat, x, True) for x in range(across)]
    out = []
    for y in range(down):
        row = (y // td) * tiles * TILE + _spread(pat, y, False)
        out += [row + x for x in xs]
    return out


class Picture:
    def __init__(self, name, w, h, fmt, at):
        self.name, self.w, self.h, self.fmt, self.at = name, w, h, fmt, at
        if fmt not in FORMATS:
            raise other_form('the picture %s' % name)
        self.piece, side = FORMATS[fmt]
        self.across, self.down = (w + side - 1) // side, (h + side - 1) // side
        lg = self.piece.bit_length() - 1
        self.ta, self.td = 1 << (6 - lg // 2), 1 << (6 - (lg + 1) // 2)
        self.tiles = (self.across + self.ta - 1) // self.ta
        self.size = self.tiles * ((self.down + self.td - 1) // self.td) * TILE

    def _places(self):
        return _places(self.piece, self.across, self.down, self.ta, self.td, self.tiles)


class Book:
    """an unpacked picture book of the game: its head (system) and its pictures (graphics)"""

    def __init__(self, path, only=None):
        """only: the names of the pictures that matter, in a big book with others of kinds these tools do not know"""
        with open(path, 'rb') as f:
            b = f.read()
        u = struct.unpack_from
        n, first = u('<H', b, 0x28)[0], u('<Q', b, 0x30)[0] & 0xFFFFFFF
        self.pictures, start = [], []
        for i in range(n):
            o = u('<Q', b, first + 8 * i)[0] & 0xFFFFFFF
            nm = u('<Q', b, o + 0x30)[0] & 0xFFFFFFF
            nm = nm if b[nm:nm + 1].isalnum() else nm + 8
            w, h = u('<2H', b, o + 0x38)
            name = b[nm:b.index(b'\0', nm)].decode('latin1')
            start.append(max(o + 0x40, nm + len(name) + 1))
            if only is None or name in only:
                self.pictures.append(Picture(name, w, h, b[o + 0x3F], u('<Q', b, o + 0x18)[0] & 0xFFFFFFF))
        if only is None:
            end = max(p.at + p.size for p in self.pictures)
            cut = len(b) - end
            if cut > 0x1000:
                cut = len(b) - (end + 0xFFFF & ~0xFFFF)
        else:                        # the pictures begin at a full 4 KB behind the head, counted from the file's end
            cut = max(start) + (len(b) - max(start)) % 0x1000
        self.system, self.graphics = b[:cut], bytearray(b[cut:])

    def read(self, p):
        """the picture's pieces, row after row"""
        g, n = self.graphics, p.piece
        return b''.join(g[p.at + a:p.at + a + n] for a in p._places())

    def paint(self, p, pieces):
        g, n = self.graphics, p.piece
        g[p.at:p.at + p.size] = bytes(p.size)
        for i, a in enumerate(p._places()):
            g[p.at + a:p.at + a + n] = pieces[i * n:i * n + n]

    def fill(self, p, piece):
        """the whole picture in one colour"""
        if p.across % p.ta or p.down % p.td:
            return self.paint(p, piece * (p.across * p.down))
        self.graphics[p.at:p.at + p.size] = piece * (p.size // len(piece))

    def plain(self, p):
        """the one piece a picture in one colour is made of, or None"""
        g = self.graphics[p.at:p.at + p.size]
        piece = bytes(g[:p.piece])
        return piece if g == piece * (p.size // p.piece) else None

    def data(self):
        return resource(self.system, self.graphics)

    def usual(self, p):
        """the piece that comes most often in a picture (in the game's pictures of the whole map: the open sea)"""
        g = bytes(self.graphics[p.at:p.at + p.size])
        return collections.Counter(g[i:i + p.piece] for i in range(0, p.size, p.piece)).most_common(1)[0][0]
