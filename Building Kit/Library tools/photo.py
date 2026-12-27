"""Reads models and the pictures they are painted with out of the game's files, and has small photos of them drawn (fast.dll does the drawing).

Where things lie in these files follows VISE's scripts stream-prop/zdr.py and stream-texture/ttpf.py, MIT License, Copyright (c) 2026 letilav0: see LICENSES.txt."""
import array
import bisect
import collections
import ctypes
import os
import re
import struct
import zlib

SYS, GFX = 0x50000000, 0x60000000
AXES = {0: (2, 1, 0), 1: (2, 0, 1), 2: (0, 1, 2)}      # which of x, y, z the three stored numbers of a point are
POINT, TINT, PLACE, LETTER = 0, 24, 28, 30             # what a part knows of its points: where they are, their colour, where on the picture they lie, and where on the picture with letters
COLOUR = {29, 72, 75, 78, 91, 99}                      # kinds of pictures that hold colours; the others are for shine and bumps
BYTES = {28: 4, 29: 4, 61: 1, 65: 1, 71: 8, 72: 8, 77: 16, 78: 16, 80: 8, 81: 8, 83: 16, 84: 16, 87: 4, 91: 4, 98: 16, 99: 16}
PLAIN, GLASS = (186, 190, 188), (96, 126, 142)
BLACK, WHITE, BLUE, YELLOW = (18, 18, 18), (238, 238, 234), (28, 62, 140), (246, 204, 60)      # of road signs. Their real colours are not written in their files
LETTERS = 0x0059D7CBCA9B8015                           # the picture with the letters and shields of the highway signs
PLATE = 0x08A36CF051E6FE47                             # the picture of their plates
LARGEST = 256                                          # dots: a photo of 400 x 300 does not need more
u = struct.unpack_from


class Part(ctypes.Structure):
    """one part of a model for photo_draw in fast.dll"""
    _fields_ = [('data', ctypes.c_void_p)] + [(n, ctypes.c_int64) for n in ('size', 'points', 'index', 'uv')] + [('count', ctypes.c_int32), ('plain', ctypes.c_int32), ('lo', ctypes.c_float * 3), ('step', ctypes.c_float * 3),
                ('axis', ctypes.c_int32 * 3), ('scale', ctypes.c_float), ('paint', ctypes.c_void_p), ('wide', ctypes.c_int32), ('high', ctypes.c_int32), ('colour', ctypes.c_float * 3), ('place', ctypes.c_float * 12), ('tint', ctypes.c_int64), ('table', ctypes.c_char_p)]


def fast(folder):
    d = ctypes.CDLL(os.path.join(folder, 'fast.dll'))
    V, I, L = ctypes.c_void_p, ctypes.c_int, ctypes.c_int64
    d.photo_paint.argtypes = [ctypes.c_char_p, L, L] + [I] * 9 + [V]
    d.photo_draw.argtypes = [V, I, I, V, I]
    return d


# ---- the packs with the game's pictures
def fields(record):
    """what the 16 bytes of a picture say: its size, its steps, its kind and where it begins"""
    a, b, c = u('<3I', record)
    return (a & 0x3FFF) + 1, (a >> 14 & 0x3FFF) + 1, (a >> 28) + (b & 7), b >> 3 & 0x7F, 65536 if not b >> 24 & 15 else 4096, (c & 0x1FFFFF) * 4096


class Paints:
    """every picture of the game, by its number. One picture is read out of its pack at a time"""

    def __init__(self, folder):
        self.files = sorted(os.path.join(a, f) for a, _, F in os.walk(folder) for f in F if f.endswith('.ttpf'))
        found = []
        self.heads = []
        for n, path in enumerate(self.files):
            with open(path, 'rb') as h:
                head = h.read(16)
                chunks = u('<I', head, 4)[0]
                table = (24 + (chunks - 1) * 8 + 255) // 256 * 256
                h.seek(table)
                second = h.read(16)
                if head[:4] != b'RDS5' or second[:4] != b'ETPF':
                    self.heads.append(None)
                    continue
                count = u('<I', second, 8)[0]
                h.seek(table + 16 + 16 * count)
                found += [(k, n << 32 | i) for i, k in enumerate(u('<%dQ' % count, h.read(8 * count)))]
                self.heads.append((chunks, table + 16))
        found.sort()
        self.keys, self.where = array.array('Q', (k for k, _ in found)), array.array('Q', (w for _, w in found))

    def __contains__(self, key):
        i = bisect.bisect_left(self.keys, key)
        return i < len(self.keys) and self.keys[i] == key

    def __getstate__(self):
        return self.files, self.heads, self.keys.tobytes(), self.where.tobytes()

    def __setstate__(self, s):
        self.files, self.heads = s[:2]
        self.keys, self.where = array.array('Q'), array.array('Q')
        self.keys.frombytes(s[2])
        self.where.frombytes(s[3])

    def open(self, dll, most=300):
        """gets ready to read pictures; so many of them are kept at hand"""
        self.dll, self.most, self.packs, self.known, self.clear, self.kept = dll, most, {}, {}, {}, collections.OrderedDict()
        return self

    def _pack(self, n):
        if n not in self.packs:
            h = open(self.files[n], 'rb')
            h.seek(16)
            rows = array.array('Q')
            rows.frombytes(h.read(8 * self.heads[n][0]))
            self.packs[n] = h, rows, array.array('I', ((r >> 30) & 0x3FFFFF for r in rows))
        return self.packs[n]

    def look(self, key):
        """size, steps, kind, square and beginning of a picture"""
        if key not in self.known:
            i = self.where[bisect.bisect_left(self.keys, key)]
            n, i = i >> 32, i & 0xFFFFFFFF
            h = self._pack(n)[0]
            h.seek(self.heads[n][1] + 16 * i)
            self.known[key] = (n, *fields(h.read(16)))
        return self.known[key]

    def get(self, key):
        """(dots, how wide, how high) or None"""
        if key in self.kept:
            self.kept.move_to_end(key)
            return self.kept[key]
        try:
            q = self._read(key)
        except (OSError, zlib.error, struct.error, IndexError):
            q = None
        self.kept[key] = q
        if len(self.kept) > self.most:
            self.kept.popitem(False)
        return q

    def _read(self, key):
        n, wide, high, steps, kind, tile, base = self.look(key)
        size = BYTES.get(kind)
        if not size or base in (0, 0x1FFFFF * 4096):
            return None
        h, rows, at = self._pack(n)
        for w, t, across, down, stored, begin, length, tx, ty in layout(wide, high, steps, size, tile):
            if max(w, t) > LARGEST and steps > 1:
                continue
            a = base + begin
            i = bisect.bisect_right(at, a // 4096) - 1
            out, first = b'', at[i] * 4096
            while i + 1 < len(at) and at[i] * 4096 < a + length:
                r = rows[i]
                if r >> 26 & 15 not in (0, 8):         # packed in a way of the game's own: a smaller step is not
                    break
                h.seek((r & 0x3FFFFFF) * 256)
                d = h.read(((rows[i + 1] & 0x3FFFFFF) - (r & 0x3FFFFFF)) * 256)
                full = (at[i + 1] - at[i]) * 4096
                d = zlib.decompressobj().decompress(d) if r >> 26 & 15 == 8 else d
                out += d[:full].ljust(full, b'\0')
                i += 1
            else:
                dots = ctypes.create_string_buffer(4 * w * t)
                got = self.dll.photo_paint(out, len(out), a - first, kind, tile, across, down, stored, tx, ty, w, t, dots)
                if got > 0:
                    self.clear[key] = got == 2         # one can see through all of it
                    return dots, w, t
        return None


def layout(wide, high, steps, size, tile):
    """the steps of a picture, the largest first: dots across and down, blocks across and down, blocks from row to row, where it begins and how long it is, where it lies in its square"""
    log = size.bit_length() - 1
    block = 4 if size > 4 else 1
    across, down = -(-wide // block), -(-high // block)
    half, most = (6, 8) if tile == 4096 else (8, 12)
    sw, sh = 1 << half - log // 2, 1 << half - (log + 1) // 2

    def blocks(i):
        return max(1, (across + (1 << i) - 1) >> i), max(1, (down + (1 << i) - 1) >> i)
    small = next((i for i in range(steps) if steps > 1 and blocks(i)[0] <= sw // 2 and blocks(i)[1] <= sh and steps - i <= most), steps)      # from here on they share one square
    begin, out = tile if small < steps else 0, []
    for i in reversed(range(small)):
        w, h = blocks(i)
        stored = -(-w // sw) * sw
        length = stored * (-(-h // sh) * sh) * size
        out.append((max(1, wide >> i), max(1, high >> i), w, h, stored, begin, length, 0, 0))
        begin += length
    out.reverse()
    gx, gy = ((16, 16), (16, 8), (8, 8), (8, 4), (4, 4))[log]
    for i in range(small, steps):
        e = most - 1 - (i - small)
        p = 16 << e if e > 6 else e << 8
        x = sum((p >> 9 + 2 * b & 1) << b for b in range(6))
        y = sum((p >> 8 + 2 * b & 1) << b for b in range(6))
        out.append((max(1, wide >> i), max(1, high >> i), *blocks(i), sw, 0, tile, x * gx, y * gy))
    return out


# ---- the models
class Model:
    """a model file: its name and what can be drawn of it. Where the second half of an unpacked file begins is not written down anywhere, so it is found by trying"""

    def __init__(self, raw):
        self.raw, self.front, self.name, self.parts, self.lists = raw, None, '', [], []      # lists: every list of points and of triangles there is, also those of the coarser looks
        if raw[:4] == b'RSC8':
            self.front = u('<I', raw, 8)[0] & 0x7FFFFFF0
            self.raw = raw = raw[16:]
        shapes, many = [], u('<Q', raw, 0x18)[0] == 1
        for at in self._roots():
            try:
                shapes += self._shapes(at)
            except (struct.error, IndexError, ValueError, TypeError):
                continue
            if shapes and not many:
                break
        if not shapes:
            return
        if self.front is None:
            self.front = self._border()
        if self.front is None:
            return
        self.parts = [p for p in (self._part(*q) for q in shapes) if p]

    def lead(self, at):
        p = u('<Q', self.raw, at)[0]
        return p & 0xFFFFFFF if p >> 28 == 5 and p & 0xFFFFFFF < len(self.raw) else None

    def _roots(self):
        r = self.raw
        if u('<Q', r, 0x18)[0] == 1 and self.lead(0x30) is not None and 0 < u('<H', r, 0x38)[0] < 200:
            return [q for q in (self.lead(self.lead(0x30) + 8 * i) for i in range(u('<H', r, 0x38)[0])) if q is not None]
        return [q for q in (0, self.lead(0x18)) if q is not None]      # a thing that can break has its model further in

    def _shapes(self, at):
        """[(points, triangles, how the points are written, paint)] of the finest look of a model"""
        r = self.raw
        n = self.lead(at + 168)
        if n is not None and not self.name:
            t = r[n:r.index(0, n)].split(b'.')[0].decode('latin-1').lower()
            self.name = t if t.isascii() and re.fullmatch('[a-z0-9_+-]+', t) else ''
        paints, finest, lists = self._paints(at), [], []
        for k in range(4):
            l = self.lead(at + 80 + 8 * k)
            if l is None:
                continue
            out = []
            for i in range(u('<H', r, l + 8)[0]):
                m = self.lead(self.lead(l) + 8 * i)
                use = self.lead(m + 32)
                for j in range(u('<H', r, m + 16)[0]):
                    g = self.lead(self.lead(m + 8) + 8 * j)
                    points, triangles = self.lead(g + 8), self.lead(self.lead(g + 64))
                    paint = u('<H', r, use + 2 * j)[0] if use is not None else 0
                    out.append((points, triangles, self.lead(points + 64), paints[paint] if paint < len(paints) else ()))
                    lists.append((points, triangles))
            finest = finest or out
        self.lists += lists
        return finest

    def _paints(self, at):
        """for each paint of the model what its places hold: [everything there that could be the number of a picture]"""
        r, out = self.raw, []
        group = self.lead(at + 16)
        if group is None or self.lead(group + 16) is None:
            return out
        for i in range(u('<H', r, group + 24)[0]):
            h = self.lead(self.lead(group + 16) + 8 * i)
            a, places = self.lead(h + 16), []
            for k in range(64 if a is not None else 0):
                if a + 8 * k + 8 > len(r):
                    break
                v = u('<Q', r, a + 8 * k)[0]
                if v and v >> 28 != 5 or v and (v & 0xFFFFFFF) + 0x50 > len(r):
                    break
                if v:
                    places.append([u('<Q', r, (w & 0xFFFFFFF) + 8)[0] for w in u('<10Q', r, v & 0xFFFFFFF) if w >> 28 == 5 and (w & 0xFFFFFFF) + 32 <= len(r)])
            out.append(places)
        return out

    def _border(self):
        """where the second half begins: there every list of triangles starts with a head that fits, and every list of points says in which order x, y and z are"""
        r, n, need, heads, first = self.raw, len(self.raw), 0, set(), set()
        for points, triangles in self.lists:
            for b, to in ((points, first), (triangles, heads)):
                p, count = u('<Q', r, b + 24)[0], u('<I', r, b + 8)[0]
                if p >> 28 != 6 or (p & 0xFFFFFFF) + 4 * count > n:
                    return None
                need = max(need, (p & 0xFFFFFFF) + 4 * count)
                to.add((p & 0xFFFFFFF, 4 * count))
        for front in range(n - (need + 15 & ~15), max(-1, n - need - 0x400000), -16):
            for at, length in heads:
                a, t, refs = u('<3I', r, front + at)
                more = a & 0x40000000                  # large lists have two more bytes for each of their groups
                groups = a & (0xFFFF if more else 0x7FFFFFFF)
                if not a >> 31 or not 0 < groups <= 65535 or not t or not refs or not length - 256 - (2 * groups if more else 0) <= 12 + 16 * groups + 4 * t + 2 * refs <= length:
                    break
            else:
                return front
        return None

    def _part(self, points, index, form, paint):
        r = self.raw
        first, count = self.front + (u('<Q', r, points + 24)[0] & 0xFFFFFFF), u('<I', r, form + 0x138)[0] >> 10
        slot = {s: (u('<I', r, form + 4 * s)[0], r[form + 0xD0 + s], r[form + 0x104 + s]) for s in (POINT, TINT, PLACE, LETTER) if r[form + 0xD0 + s]}      # where it begins, how many bytes, how it is written
        if POINT not in slot or not count:
            return None
        p = Part()
        p.size, p.count, p.plain, p.uv, p.scale, p.tint = len(r), count, slot[POINT][2] == 6, -1, 1, first + slot[TINT][0] if slot.get(TINT, (0, 0))[1] == 4 else -1
        p.points, p.index = first + slot[POINT][0], self.front + (u('<Q', r, index + 24)[0] & 0xFFFFFFF)
        axes = AXES.get(u('<I', r, first + 108)[0])
        if not p.plain:
            if axes is None:
                return None
            p.lo[:], p.step[:], p.axis[:] = u('<3f', r, first + 96), u('<3f', r, first + 112), axes
        if PLACE in slot and slot[PLACE][1] in (4, 8):  # two short numbers, or two long ones as they are
            p.uv, p.scale = first + slot[PLACE][0], u('<f', r, first + 124)[0] or 4.0
            p.plain |= 2 * (slot[PLACE][1] == 8)
        p.place[:] = 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0
        letter = (first + slot[LETTER][0], slot[LETTER][1] == 8) if slot.get(LETTER, (0, 0))[1] in (4, 8) else None
        return p, paint, letter


def sign(raw, p, alone):
    """the eight colours of a highway sign. Its points only say which number of colour they have; what that is depends on what stands there: letters, or a shield"""
    use = {}
    n = 2 * p.count
    at = u('<%d%s' % (n, 'f' if p.plain & 2 else 'h'), raw, p.uv)
    size = 1 if p.plain & 2 else p.scale / 32767
    for x, y, c in zip(at[::2], at[1::2], raw[p.tint + 2:p.tint + 4 * p.count:4] if p.tint >= 0 else bytes(p.count)):
        x, y = x * size % 1, y * size % 1
        use.setdefault(c & 7, set()).add('letters' if y < .735 or x > .545 else 'plate' if x < .19 else 'us' if x < .37 else 'interstate')
    plates = {k for k, v in use.items() if 'letters' not in v}
    us = any('us' in v for v in use.values())
    second = any(k and v == {'letters'} for k, v in use.items())      # letters in a colour of their own
    dark = not use.get(0, set()).isdisjoint(('us', 'interstate'))     # a black shield
    out = []
    for i in range(8):
        v = use.get(i, set())
        if i in plates:
            c = BLUE if 'interstate' in v or 'us' not in v and second and (us or 'letters' not in use.get(0, ())) else WHITE
        elif i == 0:
            c = BLACK
        elif plates and v == {'letters'}:
            c = YELLOW if any(use[k] == {'plate'} for k in plates) else WHITE if any('interstate' in use[k] for k in plates) else BLACK
        else:
            c = WHITE if alone or dark else BLACK
        out += c
    return bytes(out)


def colour(paints, places):
    """what a paint looks like: the number of its picture, or one plain colour. It is the first picture of a kind for colours. A strip of colours without smaller steps is a chart to choose from (car paint, drinks) and no picture; a tiny one is one colour, and glass when one can see through it"""
    for q in places:
        k = next((k for k in reversed(q) if k in paints), None)
        if k is None:
            continue
        _, wide, high, steps, kind, _, _ = paints.look(k)
        if kind not in COLOUR:
            continue
        if steps == 1 and BYTES[kind] == 4:
            return GLASS if max(wide, high) <= 16 else PLAIN
        if wide >= 16 or high >= 16:
            return k
        d = paints.get(k)
        if d:
            dots = d[0].raw[:4 * d[1] * d[2]]
            if paints.clear.get(k):
                return GLASS
            return tuple(sum(dots[i::4]) / (d[1] * d[2]) for i in range(3))
    return PLAIN


class Camera:
    """draws the photos; every worker has its own"""

    def __init__(self, folder, paints):
        self.dll = fast(folder)
        self.paints = paints.open(self.dll)
        self.out = ctypes.create_string_buffer(1 << 20)

    def parts(self, model, place=None):
        """the parts of a model, painted, and all that must stay in memory while they are drawn"""
        data = ctypes.c_char_p(model.raw)
        out, keep = [], [data, model]
        shapes = [self.shape(places) for _, places, _ in model.parts]
        alone = all(shapes)                            # letters and shields only, without a plate behind them
        for (p, places, letter), shape in zip(model.parts, shapes):
            k = shape or colour(self.paints, places)
            q = self.paints.get(k) if isinstance(k, int) else None
            p.data = ctypes.cast(data, ctypes.c_void_p).value
            p.colour[:] = PLAIN if isinstance(k, int) else k
            if q:
                p.paint, p.wide, p.high = ctypes.addressof(q[0]), q[1], q[2]
                keep.append(q)
            else:
                p.paint, p.wide, p.high = None, 0, 0
            if shape:
                if letter:
                    p.uv, p.plain = letter[0], p.plain & 1 | 2 * letter[1]
                p.plain |= 4 | 8
                p.table = sign(model.raw, p, alone) if shape == LETTERS else bytes((WHITE if alone else BLACK) * 8)
            elif any(PLATE in q for q in places):
                p.plain |= 8
            if place:
                p.place[:] = place
            out.append(p)
        if any(p.wide for p in out):                   # flat cards that only stand for something far away have no picture here: not drawn
            out = [p for p in out if p.wide or p.count > 48]
        return out, keep

    def shape(self, places):
        """the picture that only holds the shape of letters, if a paint has one"""
        for q in places:
            for k in q:
                if k in self.paints:
                    _, wide, _, steps, kind, _, _ = self.paints.look(k)
                    if kind == 28 and steps == 1 and wide >= 64:
                        return k
        return None

    def photo(self, parts, house=False):
        """the JPEG, or None when there is nothing to see"""
        if not parts:
            return None
        n = self.dll.photo_draw((Part * len(parts))(*parts), len(parts), house, self.out, len(self.out))
        return self.out.raw[:n] if n > 0 else None
