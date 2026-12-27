"""3D pieces of the game's big map: finds the models in an unpacked file, takes their contents out and puts a few flat triangles in.

Where things lie in such a file follows VISE's script stream-prop/zdr.py, MIT License, Copyright (c) 2026 letilav0. See LICENSES.txt."""
import hashlib
import math
import struct

from game import other_form

SYS, GFX = 0x50000000, 0x60000000
AXES = {0: (2, 1, 0), 1: (2, 0, 1), 2: (0, 1, 2)}      # which of x, y, z the three stored numbers of a point are
BITS = (24, 24, 16)                                    # and how exactly each is stored
POINT, FACING, TINT, PAINT = 0, 4, 24, 25              # what a piece of the map knows about each of its points
u = struct.unpack_from


class Part:
    """one part of a model: a list of points and a list of triangles"""

    def __init__(self, f, at):
        s = f.system
        self.at, self.points_at, self.desc = at, f.lead(at + 8), f.lead(at + 64)
        self.format, self.triangles_at = f.lead(self.points_at + 64), f.lead(self.desc)
        self.flags = u('<I', s, self.format + 0x138)[0]
        self.slots = {k: (u('<I', s, self.format + 4 * k)[0], s[self.format + 0x104 + k]) for k in range(52) if s[self.format + 0xD0 + k]}

    def data(self, f, where):
        """where the list lies in the second half of the file, and how long it is"""
        return u('<Q', f.system, where + 24)[0] - GFX, 4 * u('<I', f.system, where + 8)[0]


class Model:
    def __init__(self, f, at):
        s = f.system
        self.at = at
        n = f.lead(at + 168)
        self.name = s[n:s.index(0, n)].decode('latin1').split('.')[0]
        self.low, self.high = u('<3f', s, at + 48), u('<3f', s, at + 64)
        self.shapes = []
        for k in range(4):
            l = f.lead(at + 80 + 8 * k)
            if l is not None:
                self.shapes += [f.lead(f.lead(l) + 8 * i) for i in range(u('<H', s, l + 8)[0])]
        self.parts = [Part(f, f.lead(f.lead(m + 8) + 8 * i)) for m in self.shapes for i in range(u('<H', s, m + 16)[0])]


def is_list(path):
    """is this file a list of models? (one file among the pieces of the big map is something else)"""
    with open(path, 'rb') as h:
        head = h.read(0x40)
    return u('<Q', head, 0x18)[0] == 1 and u('<Q', head, 0x30)[0] >> 28 == 5


class File:
    """an unpacked file with several models: its head (system) and its points and triangles (graphics)"""

    def __init__(self, path):
        with open(path, 'rb') as h:
            raw = h.read()
        self.system = raw                   # the whole file for now: where the second half begins is not written down anywhere
        P = [p for m in self.models() for p in m.parts]
        L = [p.data(self, w) for p in P for w in (p.points_at, p.triangles_at)]
        need = max(a + n for a, n in L)
        first = [p.data(self, p.points_at)[0] for p in P]
        start = len(raw) - ((need + 15) & ~15)
        while start > 0 and any(u('<I', raw, start + a)[0] >> 7 != 128 for a in first):      # every list of points says at its start that they begin at 128
            start -= 16
        if start <= 0:
            raise other_form('a piece of the big map')
        self.system, self.graphics = bytearray(raw[:start]), bytearray(raw[start:])

    def lead(self, at):
        p = u('<Q', self.system, at)[0]
        return p - SYS if SYS <= p < SYS + len(self.system) else None

    def models(self):
        first, n = self.lead(0x30), u('<H', self.system, 0x38)[0]
        return [Model(self, self.lead(first + 8 * i)) for i in range(n)]

    def seen_from(self, m, far):
        """how far away the model is still drawn, in metres (for each of its four forms)"""
        struct.pack_into('<4f', self.system, m.at + 112, far, far, far, far)

    def hide(self, m):
        """all points of the model fall into one, deep under the sea: nothing of it is drawn"""
        mid = (m.low[0] + m.high[0]) / 2, (m.low[1] + m.high[1]) / 2, -60.0
        for p in m.parts:
            at = p.data(self, p.points_at)[0]
            ax = AXES[u('<I', self.graphics, at + 108)[0]]
            struct.pack_into('<3f', self.graphics, at + 96, *[mid[a] for a in ax])
            struct.pack_into('<3f', self.graphics, at + 112, 1e-9, 1e-9, 1e-9)

    def replace(self, m, points, triangles, paint):
        """the model becomes these flat triangles in one paint; further parts of it become a tiny triangle at the same place"""
        x, y, z = points[0]
        boxes = [self._fill(m.parts[0], points, triangles, paint)]
        for p in m.parts[1:]:
            boxes.append(self._fill(p, [(x, y, z), (x + .01, y, z), (x, y + .01, z)], [(0, 1, 2)], paint))
        every = points + [(x + .01, y, z), (x, y + .01, z)] * (len(m.parts) > 1)
        low, high = [min(p[k] for p in every) for k in range(3)], [max(p[k] for p in every) for k in range(3)]
        mid = [(a + b) / 2 for a, b in zip(low, high)]
        s = self.system
        struct.pack_into('<4f', s, m.at + 32, *mid, math.dist(high, mid))
        struct.pack_into('<3f', s, m.at + 48, *low)
        struct.pack_into('<3f', s, m.at + 64, *high)
        ball = self.lead(m.shapes[0] + 24)
        if ball is not None:
            whole = [min(b[k] for b in boxes) for k in range(3)] + [max(b[k] for b in boxes) for k in range(3, 6)]
            for i, b in enumerate([whole] + (boxes if len(boxes) > 1 else [])):
                struct.pack_into('<8f', s, ball + 32 * i, b[0], b[1], b[2], b[0], b[3], b[4], b[5], b[3])

    def _fill(self, p, points, triangles, paint):
        G, S = self.graphics, self.system
        if set(p.slots) != {POINT, FACING, TINT, PAINT} or max(len(points), len(triangles)) > 128:
            raise other_form('a piece of the big map')
        old = p.data(self, p.points_at)[0]
        head = bytearray(G[old:old + 128])
        ax = AXES[u('<I', head, 108)[0]]
        for i, a in enumerate(ax):
            lo, hi = struct.unpack('<f', struct.pack('<f', min(q[a] for q in points)))[0], max(q[a] for q in points)
            struct.pack_into('<f', head, 96 + 4 * i, lo)
            struct.pack_into('<f', head, 112 + 4 * i, max((hi - lo) / ((1 << BITS[i]) - 1), 1e-9))
        lo, step = u('<3f', head, 96), u('<3f', head, 112)
        stored = [[max(0, min((1 << BITS[i]) - 1, round((q[a] - lo[i]) / step[i]))) for i, a in enumerate(ax)] for q in points]
        up = u('<I', G, old + p.slots[FACING][0])[0]                     # facing straight up, in one of the two ways the game writes it
        up = up & 0xC0000000 | 512 | 512 << 10 | 1023 << 20 if p.slots[FACING][1] == 24 else up & 0xFFF00000 | 512 | 512 << 10
        lists = {POINT: b''.join(struct.pack('<Q', c[0] << 8 | c[1] & 0xFF | c[1] >> 8 << 32 | c[2] << 48) for c in stored),
                 FACING: struct.pack('<I', up) * len(points), TINT: b'\xff' * 4 * len(points), PAINT: paint * len(points)}
        at, o = {}, 128
        for k in sorted(lists):
            at[k] = o
            o += len(lists[k])
        was = {o: k for k, (o, _) in p.slots.items()}
        for w in range(0, 92, 4):                                        # the head names the places of the four lists
            x = u('<I', head, w)[0]
            if x:
                struct.pack_into('<I', head, w, at[was[x >> 7]] << 7 | x & 127)
        refs = list(dict.fromkeys(i for t in triangles for i in t))
        local = {i: k for k, i in enumerate(refs)}
        real = []
        for c in stored:
            q = [0, 0, 0]
            for i, a in enumerate(ax):
                q[a] = lo[i] + c[i] * step[i]
            real.append(q)
        counts = len(refs) - 1 | len(triangles) - 1 << 7
        tri = struct.pack('<3I', 0x80000001, len(triangles), len(refs)) + self._ball(counts, [real[i] for i in refs])
        tri += b''.join(struct.pack('<I', local[a] | local[b] << 7 | local[c] << 14) for a, b, c in triangles) + struct.pack('<%dH' % len(refs), *refs)
        tri += bytes(-len(tri) % 4)
        both = b''
        for data, where in ((bytes(head) + b''.join(lists[k] for k in sorted(lists)), p.points_at), (tri, p.triangles_at)):
            G.extend(bytes(-len(G) % 256))
            struct.pack_into('<I', S, where + 8, len(data) // 4)
            struct.pack_into('<Q', S, where + 24, GFX + len(G))
            G.extend(data)
            both += data
        for k in at:
            struct.pack_into('<I', S, p.format + 4 * k, at[k])
        struct.pack_into('<I', S, p.format + 0x138, len(points) << 10 | p.flags & 0x3FF)
        struct.pack_into('<2I', S, p.desc + 8, 1 | len(triangles) << 16, len(refs) << 8 | S[p.desc + 12])
        G.extend(bytes(-len(G) % 16))
        struct.pack_into('<Q', S, p.at + 48, struct.unpack('<Q', hashlib.blake2b(both, digest_size=8).digest())[0] & ~0xFF)
        return [min(q[k] for q in real) for k in range(3)] + [max(q[k] for q in real) for k in range(3)]

    @staticmethod
    def _ball(counts, points):
        """the ball around the triangles: its middle on a grid of 1/16 m (or twice, four times that where the numbers get too big)"""
        low, high = [min(p[k] for p in points) for k in range(3)], [max(p[k] for p in points) for k in range(3)]
        for e in range(16):
            f = 16 / (1 << e)
            cell = [math.floor((a + b) / 2 * f) for a, b in zip(low, high)]
            if all(-2048 <= c <= 2047 for c in cell):
                break
        mid = [(c + .5) / f for c in cell]
        r = max(math.dist(p, mid) for p in points) + .002
        half = u('<H', struct.pack('<e', min(r, 65000.0)))[0]
        half += u('<e', struct.pack('<H', half))[0] < r
        a, b, c = [q + 2048 for q in cell]
        return struct.pack('<4I', counts | half << 16, 0, a | b << 12 | e << 28, c)

    def data(self):
        def pad(b):
            return bytes(b) + bytes(-len(b) % (0x10000 if len(b) > 0x10000 else 16))
        s, g = pad(self.system), pad(self.graphics)
        return struct.pack('<4I', 0x38435352, 0x1FB1, 0xB | len(s), 1 | len(g)) + s + g
