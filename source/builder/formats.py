"""formats.py: the game's file forms the builder reads and writes: names as numbers, resource files, 3D pieces, and the lists that say what stands where.

How 3D pieces and lists are laid out follows VISE's scripts stream-prop (zdr.py, map_types.py, rsc8.py), MIT License, Copyright (c) 2026 letilav0. See LICENSES.txt."""
import multiprocessing
import os
import struct
import threading

SYS, GFX = 0x50000000, 0x60000000                      # what a pointer into the first and the second part of a file starts with
U, PUT = struct.unpack_from, struct.pack_into
AXES = {0: (2, 1, 0), 1: (2, 0, 1), 2: (0, 1, 2)}      # which of x, y, z the three stored numbers of a point are
BITS = (24, 24, 16)                                    # and how exactly each is stored
M64 = (1 << 64) - 1


def beside():
    """what each helper of a pool does first: it ends by itself as soon as the program that started it is gone. A builder that somebody stops at the very moment it starts its helpers would leave them waiting for ever"""
    parent = multiprocessing.parent_process()
    if parent:
        threading.Thread(target=lambda: (parent.join(), os._exit(1)), daemon=True).start()


class Trouble(Exception):
    """something is not as it should be; the words are for the person"""


def short(name):
    """a name as the game's 32-bit number (Jenkins, one at a time), in small letters"""
    return _short(name.lower())


def _short(name):
    h = 0
    for c in name.encode():
        h = (h + c) & 0xFFFFFFFF
        h = (h + (h << 10)) & 0xFFFFFFFF
        h ^= h >> 6
    h = (h + (h << 3)) & 0xFFFFFFFF
    h ^= h >> 11
    return (h + (h << 15)) & 0xFFFFFFFF


def long(name):
    """a name as the game's 64-bit number: MurmurHash3 (x64, 128 bit, seed 0), the first half, in small letters"""
    b = name.lower().encode()

    def turn(x, r):
        return (x << r | x >> 64 - r) & M64

    def mix(k):
        k = (k ^ k >> 33) * 0xFF51AFD7ED558CCD & M64
        k = (k ^ k >> 33) * 0xC4CEB9FE1A85EC53 & M64
        return k ^ k >> 33

    def one(k):
        return turn(k * 0x87C37B91114253D5 & M64, 31) * 0x4CF5AD432745937F & M64

    def two(k):
        return turn(k * 0x4CF5AD432745937F & M64, 33) * 0x87C37B91114253D5 & M64
    h = g = 0
    end = len(b) // 16 * 16
    for i in range(0, end, 16):
        h = ((turn(h ^ one(int.from_bytes(b[i:i + 8], 'little')), 27) + g) * 5 + 0x52DCE729) & M64
        g = ((turn(g ^ two(int.from_bytes(b[i + 8:i + 16], 'little')), 31) + h) * 5 + 0x38495AB5) & M64
    h ^= one(int.from_bytes(b[end:end + 8], 'little')) ^ len(b)
    g ^= two(int.from_bytes(b[end + 8:], 'little')) ^ len(b)
    h = (h + g) & M64
    g = (g + h) & M64
    return (mix(h) + mix(g)) & M64


def number(file):
    """the number of a loose file, which is its name's, or stands in it: hash_<16 digits>"""
    n = file.split('.')[0]
    return int(n[5:21], 16) if n.startswith('hash_') and len(n) in (21, 30) else long(n)


# ---- resource files
def resource(system, graphics, a, b):
    """a loose file out of its two parts; a, b: the four bits that say which kind of file it is"""
    def pad(s):
        return bytes(s) + bytes(-len(s) % (0x10000 if len(s) > 0x10000 else 16))
    system, graphics = pad(system), pad(graphics)
    return struct.pack('<4I', 0x38435352, 0x1F00 | (a & 15) << 4 | b & 15, a & 0x8000000F | len(system), b & 15 | len(graphics)) + system + graphics


def contents(raw):
    """a file without the 16 bytes in front"""
    return raw[16:] if raw[:4] in (b'RSC8', b'8CSR') else raw


def split(raw):
    """the two parts of a loose file that has its 16 bytes in front"""
    n = U('<I', raw, 8)[0] & 0x7FFFFFF0
    return bytearray(raw[16:16 + n]), bytearray(raw[16 + n:])


# ---- 3D pieces
class Part:
    """one part of a model: a list of points and a list of triangles"""

    def __init__(self, f, at):
        s = f.system
        self.at, self.points_at, self.desc = at, f.lead(at + 8), f.lead(at + 64)
        self.format, self.index_at = f.lead(self.points_at + 64), f.lead(self.desc)
        self.flags = U('<I', s, self.format + 0x138)[0]
        self.count = self.flags >> 10
        self.lists = {k: (U('<I', s, self.format + 4 * k)[0], s[self.format + 0xD0 + k], s[self.format + 0x104 + k]) for k in range(52) if s[self.format + 0xD0 + k]}      # what is known of each point: (place, bytes, form)

    def data(self, f, where):
        """where a list lies in the second part of the file, and how long it is"""
        return U('<Q', f.system, where + 24)[0] - GFX, 4 * U('<I', f.system, where + 8)[0]


class Model:
    def __init__(self, f, at):
        s = f.system
        self.at = at
        n = f.lead(at + 168)
        self.name = bytes(s[n:s.index(0, n)]).decode('latin1').split('.')[0]
        self.low, self.high = U('<3f', s, at + 48), U('<3f', s, at + 64)
        self.shapes = []
        for k in range(4):
            q = f.lead(at + 80 + 8 * k)
            if q is not None:
                self.shapes += [f.lead(f.lead(q) + 8 * i) for i in range(U('<H', s, q + 8)[0])]
        self.parts = [Part(f, f.lead(f.lead(m + 8) + 8 * i)) for m in self.shapes for i in range(U('<H', s, m + 16)[0])]


class Pieces:
    """a file with one model, or with several (a dictionary)"""

    def __init__(self, raw):
        if raw[:4] in (b'RSC8', b'8CSR'):
            self.system, self.graphics = split(raw)
            return
        self.system = raw                              # unpacked files do not say where the second part begins: there every list of points says that it starts at 128
        parts = [p for m in self.models() for p in m.parts]
        need = max(a + n for p in parts for a, n in (p.data(self, p.points_at), p.data(self, p.index_at)))
        first = [p.data(self, p.points_at)[0] for p in parts]
        start = len(raw) - (need + 15 & ~15)
        while start > 0 and any(U('<I', raw, start + a)[0] >> 7 != 128 for a in first):
            start -= 16
        if start <= 0:
            raise Trouble('A 3D piece of your game has another form than expected.')
        self.system, self.graphics = bytearray(raw[:start]), bytearray(raw[start:])

    def lead(self, at):
        p = U('<Q', self.system, at)[0]
        return p - SYS if SYS <= p < SYS + len(self.system) else None

    def models(self):
        if U('<Q', self.system, 0x18)[0] == 1 and (first := self.lead(0x30)) is not None and 0 < (n := U('<H', self.system, 0x38)[0]) < 200:
            return [Model(self, self.lead(first + 8 * i)) for i in range(n)]
        return [Model(self, 0)]

    def points(self, p):
        """where the points of a part are"""
        G = self.graphics
        v = p.data(self, p.points_at)[0]
        ax, lo, step, out = AXES[U('<I', G, v + 108)[0]], U('<3f', G, v + 96), U('<3f', G, v + 112), []
        for q in U('<%dQ' % p.count, G, v + p.lists[0][0]):
            a = (q >> 8 & 0xFFFFFF, q & 0xFF | (q >> 32 & 0xFFFF) << 8, q >> 48)
            r = [0.0, 0.0, 0.0]
            for i, k in enumerate(ax):
                r[k] = lo[i] + a[i] * step[i]
            out.append(tuple(r))
        return out

    def triangles(self, p):
        G = self.graphics
        b = p.data(self, p.index_at)[0]
        n, tris, refs = U('<3I', G, b)
        n &= 0x7FFFFFFF
        at = b + 12 + 16 * n
        W, R = U('<%dI' % tris, G, at), U('<%dH' % refs, G, at + 4 * tris)
        first = [U('<I', G, b + 16 + 16 * c)[0] & 0xFFFF for c in range(n)]
        return [tuple(R[first[w >> 21] + (w >> k & 127)] for k in (0, 7, 14)) for w in W]


# ---- lists of what stands where, and of which models there are
F = {n: _short(n) for n in ('entities', 'archetypes', 'name', 'lodDist', 'bbMin', 'bbMax', 'bsCentre', 'bsRadius')}      # written as they are, not in small letters
BLOCK = (1 << 20) - 1


class Lists:
    """a list file (first part only): .s = its bytes, .root = where its own numbers begin, .rows('entities' or 'archetypes') = [(where, fields)]"""

    def __init__(self, raw):
        b = contents(raw)
        if b[0x10:0x18] != b'0DRP\x7a\0\0\0':
            raise ValueError('not a list')
        s = self.s = bytearray(b)
        structs, blocks = U('<H', s, 0x48)[0], U('<H', s, 0x4C)[0]
        self.fields, self.blocks = {}, []
        a = U('<Q', s, 0x28)[0] - SYS
        for i in range(structs):
            q, n = U('<Q', s, a + 32 * i + 16)[0] - SYS, U('<H', s, a + 32 * i + 30)[0]
            self.fields[U('<I', s, a + 32 * i)[0]] = {U('<I', s, q + 16 * k)[0]: U('<i', s, q + 16 * k + 4)[0] for k in range(n) if U('<I', s, q + 16 * k)[0] != 0x100}
        a = U('<Q', s, 0x38)[0] - SYS
        for i in range(blocks):
            t, n, p = U('<IIQ', s, a + 16 * i)
            self.blocks.append((t, n, p - SYS))
        self.kind, _, self.root = self.blocks[(U('<Q', s, 0x20)[0] & BLOCK) - 1]

    def where(self, p):
        return self.blocks[(p & BLOCK) - 1][2] + (p >> 20 & (1 << 36) - 1)

    def rows(self, field):
        f = self.fields.get(self.kind, {}).get(F[field])
        if f is None:
            return []
        n = U('<H', self.s, self.root + f + 8)[0]
        if not n:
            return []
        P = U('<%dQ' % n, self.s, self.where(U('<Q', self.s, self.root + f)[0]))
        return [(self.where(p), self.fields[self.blocks[(p & BLOCK) - 1][0]]) for p in P]

    def file(self):
        return resource(self.s, b'', 0, 3)
