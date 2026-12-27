"""mapart.py: new land on the game's corner map and big map. The map is made of squares of 1,024 m that are painted by number: land in the colour of its paint (sand, grass, woods), paler water round the shore, the plan's roads."""
import collections
import ctypes
import hashlib
import math
import os
import struct

from formats import AXES, BITS, GFX, PUT, Pieces, U, long, resource
from pieces import fast

SIDE = 1024
WEST, EAST, SOUTH, NORTH = -14, 16, -11, 12                        # the squares of the map
WATER, LAND, ROADS = '3d01_water_std', '3d01_terrain_std', '3d01_routes_std'
PACK = 'levels/americas/map/minimap'
MODEL = {WATER: (-4, 7), LAND: (-5, 9), ROADS: (-5, 7)}            # squares of the game whose files serve as moulds
RISE = {'routes_cd': 2.0, 'routes_ab': 2.4, 'routes_aplus': 2.8}   # the layers of the roads: paths, roads, highways
SEEN = 90000.0                                                     # the big map's eye hangs higher than the 10 km the game's own pieces are drawn from
POINT, FACING, TINT, PAINT = 0, 4, 24, 25


def code(r, g):
    return bytes((r, g, 0, r))


GREEN, WOODS, SAND, HIGHWAY, ROAD, PATH = code(0, 5), code(20, 5), code(30, 5), code(0, 30), code(10, 35), code(20, 40)
SEA, SEA1, SEA2, SEA3 = code(40, 0), code(30, 0), code(20, 0), code(10, 0)


def name(x, y, which):
    return 'minimap_%s%s_%s' % ('n%02d' % (y + 1) if y >= 0 else 's%02d' % -y, 'e%02d' % (x + 1) if x >= 0 else 'w%02d' % -x, which)


def file(stream, x, y, which):
    """the loose file of a square in a world: its number where the game has that square itself, its name where it is ours"""
    n = name(x, y, which)
    numbered = 'hash_%016x.zdd' % long(n)
    return numbered if os.path.exists(os.path.join(stream, numbered)) else n + '.zdd'


# ---- one square's file
def _faced(old, form, x, y, z):
    """a direction as the game writes it"""
    def q(v):
        return max(0, min(1023, round((v + 1) * 511.5)))
    if form == 24:
        s = math.sqrt(x * x + y * y + z * z) or 1.0
        return old & 0xC0000000 | q(x / s) | q(y / s) << 10 | q(z / s) << 20
    s = abs(x) + abs(y) + abs(z) or 1.0
    x, y = x / s, y / s
    if z < 0:
        x, y = (1 - abs(y)) * (1 if x >= 0 else -1), (1 - abs(x)) * (1 if y >= 0 else -1)
    return old & 0xFFF00000 | q(x) | q(y) << 10


def _ball(points):
    """the ball round a group of triangles: its middle on a grid of 1/16 m, or twice, four times that where the numbers get too big"""
    low, high = [min(p[k] for p in points) for k in range(3)], [max(p[k] for p in points) for k in range(3)]
    for e in range(16):
        f = 16 / (1 << e)
        cell = [math.floor((a + b) / 2 * f) for a, b in zip(low, high)]
        if all(-2048 <= c <= 2047 for c in cell):
            break
    mid = [(c + .5) / f for c in cell]
    r = max(math.dist(p, mid) for p in points) + .002
    half = U('<H', struct.pack('<e', min(r, 65000.0)))[0]
    half += U('<e', struct.pack('<H', half))[0] < r
    a, b, c = (q + 2048 for q in cell)
    return half, a | b << 12 | e << 28, c


def _part(f, p, points, groups, facings, paints, mark):
    """the two lists of a part, new: [(x, y, z)], groups of at most 128 triangles, one facing and one paint for each point. Gives back the lists and the box of the stored points"""
    S, G, old = f.system, f.graphics, p.data(f, p.points_at)[0]
    head, n = bytearray(G[old:old + 128]), len(points)
    ax = AXES[U('<I', head, 108)[0]]
    for i, a in enumerate(ax):
        lo, hi = U('<f', struct.pack('<f', min(q[a] for q in points)))[0], max(q[a] for q in points)
        PUT('<f', head, 96 + 4 * i, lo)
        PUT('<f', head, 112 + 4 * i, max((hi - lo) / ((1 << BITS[i]) - 1), 1e-9))
    lo, step = U('<3f', head, 96), U('<3f', head, 112)
    stored = [[max(0, min((1 << BITS[i]) - 1, round((q[a] - lo[i]) / step[i]))) for i, a in enumerate(ax)] for q in points]
    real = []
    for c in stored:
        q = [0.0, 0.0, 0.0]
        for i, a in enumerate(ax):
            q[a] = lo[i] + c[i] * step[i]
        real.append(q)
    up = U('<I', G, old + p.lists[FACING][0])[0]
    if mark is not None:
        up = up & 0xFFFFF | mark << 20
    lists = {POINT: b''.join(struct.pack('<Q', c[0] << 8 | c[1] & 0xFF | c[1] >> 8 << 32 | c[2] << 48) for c in stored),
             FACING: b''.join(struct.pack('<I', _faced(up, p.lists[FACING][2], *q)) for q in facings), TINT: b'\xff' * 4 * n, PAINT: b''.join(paints)}
    at, o = {}, 128
    for k in sorted(lists):
        at[k] = o
        o += len(lists[k])
    was = {v[0]: k for k, v in p.lists.items()}
    for w in range(0, 92, 4):                                      # the head names the places of the four lists
        x = U('<I', head, w)[0]
        if x:
            PUT('<I', head, w, at[was[x >> 7]] << 7 | x & 127)
    table, words, refs, tris = b'', [], [], 0
    for g in groups:
        local = {}
        for t in g:
            a, b, c = (local.setdefault(i, len(local)) for i in t)
            words.append(a | b << 7 | c << 14 | (len(table) // 16) << 21)
        half, x, y = _ball([real[i] for i in local])
        table += struct.pack('<4I', len(local) - 1 | len(g) - 1 << 7 | half << 16, len(refs) | tris << 16, x, y)
        refs += local
        tris += len(g)
    if len(groups) >= 2048 or len(refs) > 65535 or n > 65535:
        raise ValueError('there is too much land on one square of the in-game map')
    index = struct.pack('<3I', 0x80000000 | len(groups), tris, len(refs)) + table + struct.pack('<%dI' % tris, *words) + struct.pack('<%dH' % len(refs), *refs)
    index += bytes(-len(index) % 4)
    for k in at:
        PUT('<I', S, p.format + 4 * k, at[k])
    PUT('<I', S, p.format + 0x138, n << 10 | p.flags & 0x3FF)
    PUT('<2I', S, p.desc + 8, len(groups) | tris << 16, len(refs) << 8 | S[p.desc + 12])
    return bytes(head) + b''.join(lists[k] for k in sorted(lists)), index, [min(q[k] for q in real) for k in range(3)] + [max(q[k] for q in real) for k in range(3)]


def make(mould, x, y, layers):
    """the bytes of one file: {layer: Mesh}; a layer without anything becomes one tiny triangle below the sea"""
    f = Pieces(mould)
    S, new = f.system, bytearray()
    for m in f.models():
        layer = m.name.replace('maptile_3d01_', '').replace('_std', '')
        q = layers.get(layer)
        if q and q.triangles:
            points, groups, facings, paints = q.points, q.groups(), q.facings, q.paints
        else:
            a, b = x * SIDE + 512.0, y * SIDE + 512.0
            points, groups, facings, paints = [(a, b, -60.0), (a + .5, b, -60.0), (a, b + .5, -60.0)], [[(0, 1, 2)]], [(0.0, 0.0, 1.0)] * 3, [SEA] * 3
        mark = 0xBB4 if layer == 'terrain' else None               # behind the facing; with another mark the big map draws scratchy lines over the land
        a, b, c = points[0]
        tiny = [(a, b, c), (a + .01, b, c), (a, b + .01, c)]
        boxes = []
        for i, p in enumerate(m.parts):
            one, two, box = _part(f, p, points, groups, facings, paints, mark) if i == 0 else _part(f, p, tiny, [[(0, 1, 2)]], [(0.0, 0.0, 1.0)] * 3, [paints[0]] * 3, mark)
            for data, where in ((one, p.points_at), (two, p.index_at)):
                new += bytes(-len(new) % 256)
                PUT('<I', S, where + 8, len(data) // 4)
                PUT('<Q', S, where + 24, GFX + len(new))
                new += data
            PUT('<Q', S, p.at + 48, U('<Q', hashlib.blake2b(one + two, digest_size=8).digest())[0] & ~0xFF)
            boxes.append(box)
        every = points + tiny * (len(m.parts) > 1)
        low, high = [min(p[k] for p in every) for k in range(3)], [max(p[k] for p in every) for k in range(3)]
        mid = [(a + b) / 2 for a, b in zip(low, high)]
        PUT('<4f', S, m.at + 32, *mid, math.dist(high, mid))
        PUT('<3f', S, m.at + 48, *low)
        PUT('<3f', S, m.at + 64, *high)
        PUT('<4f', S, m.at + 112, SEEN, SEEN, SEEN, SEEN)
        ball = f.lead(m.shapes[0] + 24)
        if ball is not None:
            whole = [min(b[k] for b in boxes) for k in range(3)] + [max(b[k] for b in boxes) for k in range(3, 6)]
            for i, b in enumerate([whole] + (boxes if len(boxes) > 1 else [])):
                PUT('<8f', S, ball + 32 * i, b[0], b[1], b[2], b[0], b[3], b[4], b[5], b[3])
    return resource(S, new, 0xB, 1)


# ---- what is drawn
class Mesh:
    """points and triangles of one layer"""

    def __init__(self):
        self.points, self.facings, self.paints, self.at, self.triangles = [], [], [], {}, []

    def _point(self, p, paint, up):
        k = round(p[0] * 8), round(p[1] * 8), round((p[2] + up) * 8), paint
        i = self.at.get(k)
        if i is None:
            i = self.at[k] = len(self.points)
            self.points.append((p[0], p[1], p[2] + up))
            self.facings.append(p[3:6])
            self.paints.append(paint)
        return i

    def add(self, corners, paint, up=0.0):
        """a flat piece with any number of corners"""
        q = [self._point(p, paint, up) for p in corners]
        for a in range(1, len(q) - 1):
            t = q[0], q[a], q[a + 1]
            if len(set(t)) == 3:
                self.triangles.append(t)

    def groups(self):
        """the triangles in groups of at most 128 points and 128 triangles"""
        out, g, use = [], [], set()
        for t in self.triangles:
            n = use | set(t)
            if len(n) > 128 or len(g) == 128:
                out.append(g)
                g, n = [], set(t)
            g.append(t)
            use = n
        return out + [g] if g else out


def _split(corners, k):
    """a flat piece cut along the edge of mask k: the part inside, the part outside"""
    ins, rest, n = [], [], len(corners)
    for q in range(n):
        a, b = corners[q], corners[(q + 1) % n]
        u, v = a[k] - 127.5, b[k] - 127.5
        (ins if u >= 0 else rest).append(a)
        if (u >= 0) != (v >= 0):
            t = u / (u - v)
            p = tuple([s + (e - s) * t for s, e in zip(a, b)])
            ins.append(p)
            rest.append(p)
    return ins, rest


def _layered(T, S, layers, mesh):
    """cuts a triangle along one mask after the other and paints what lies inside; gives back what is left"""
    for k, paint in layers:
        if len(T) < 3:
            break
        ins, T = (T, []) if S[k] == 1 else ([], T) if S[k] == 0 else _split(T, 6 + k)
        if len(ins) > 2:
            mesh.add(ins, paint)
    return T


def _land(x, y, masks, heights):
    """the land and the shallows of one square: six masks (land, three rings of shallows, sand, woods) of 145 x 145 points every 8 m, 37 x 37 heights every 32 m, both with 64 m more all round"""
    out, N, H = collections.defaultdict(Mesh), 145, 37
    X0, Y0 = x * SIDE - 64, y * SIDE - 64
    B = [masks[N * N * k:N * N * (k + 1)] for k in range(6)]

    def slope(i, j):
        return (heights[j * H + min(i + 1, 36)] - heights[j * H + max(i - 1, 0)]) / 64, (heights[min(j + 1, 36) * H + i] - heights[max(j - 1, 0) * H + i]) / 64
    for bj in range(32):
        for bi in range(32):
            i0, j0, S = 8 + 4 * bi, 8 + 4 * bj, []                 # a field of 32 m; S: 0 nothing of a mask in it, 1 all of it, 2 a part
            for m in B:
                lo, hi = 255, 0
                for j in range(j0, j0 + 5):
                    row = m[j * N + i0:j * N + i0 + 5]
                    lo, hi = min(lo, min(row)), max(hi, max(row))
                S.append(0 if hi < 128 else 1 if lo > 127 else 2)
            if not any(S[:4]):
                continue
            a, b = i0 // 4, j0 // 4
            h = [heights[(b + v) * H + a + u] for v in (0, 1) for u in (0, 1)]
            g = [slope(a + u, b + v) for v in (0, 1) for u in (0, 1)]
            n = 4 if 2 in (S if S[0] else S[:4]) else 1
            P = {}
            for v in range(n + 1):
                for u in range(n + 1):
                    p, q = u / n, v / n
                    w = (1 - p) * (1 - q), p * (1 - q), (1 - p) * q, p * q
                    i, j = i0 + u * (4 // n), j0 + v * (4 // n)
                    gx, gy = sum(c * e[0] for c, e in zip(w, g)), sum(c * e[1] for c, e in zip(w, g))
                    r = math.sqrt(gx * gx + gy * gy + 1)
                    P[u, v] = (X0 + 8.0 * i, Y0 + 8.0 * j, sum(c * e for c, e in zip(w, h)), -gx / r, -gy / r, 1 / r, *[float(m[j * N + i]) for m in B])
            for v in range(n):
                for u in range(n):
                    a, b, c, e = P[u, v], P[u + 1, v], P[u + 1, v + 1], P[u, v + 1]
                    for T in ([a, b, c], [a, c, e]):
                        if S[0] != 1:                              # the sea, paler and paler towards the shore; a little way under the land's edge too
                            _layered([(*p[:2], .2, 0.0, 0.0, 1.0, *p[6:]) for p in T], S, ((1, SEA3), (2, SEA2), (3, SEA1)), out['water_shallows'])
                        rest = _layered(T if S[0] == 1 else [] if S[0] == 0 else _split(T, 6)[0], S, ((4, SAND), (5, WOODS)), out['terrain'])
                        if len(rest) > 2:
                            out['terrain'].add(rest, GREEN)
    return out


def ways(plan):
    """the plan's roads as bands: [(layer, paint, half its width, [(x, y, z)] every 16 m)]"""
    R, out = plan.get('roads') or {}, []
    for w in R.get('ways', []):
        P, q = w.get('points', []), []
        for a, b in zip(P, P[1:]):
            A, D = a['at'], b['at']
            B, C = [u + v for u, v in zip(A, a.get('out') or (0, 0, 0))], [u + v for u, v in zip(D, b.get('in') or (0, 0, 0))]
            n = max(1, min(400, round((math.dist(A, B) + math.dist(B, C) + math.dist(C, D)) / 16)))
            for k in range(n):
                t, s = k / n, 1 - k / n
                q.append(tuple(s * s * s * e + 3 * s * s * t * f + 3 * s * t * t * g + t * t * t * h for e, f, g, h in zip(A, B, C, D)))
        if P:
            q.append(tuple(P[-1]['at']))
        parts = w.get('parts') or [{}]
        lanes = max((sum(p.get('lanes') or [1, 1]) for p in parts), default=2)
        soft = all(p.get('surface') in ('gravel', 'dirt') for p in parts)
        if len(q) > 1:
            out.append(('routes_aplus', HIGHWAY, 14.0, q) if lanes >= 4 else ('routes_cd', PATH, 5.0, q) if soft or lanes < 2 else ('routes_ab', ROAD, 7.5, q))
    for n in R.get('nodes', []):
        if n.get('kind') == 'roundabout' and n.get('radius'):
            (x, y, z), r = n['at'], n['radius']
            k = max(12, min(64, round(r / 2)))
            out.append(('routes_ab', ROAD, 6.0, [(x + r * math.cos(2 * math.pi * i / k), y + r * math.sin(2 * math.pi * i / k), z) for i in range(k + 1)]))
    return out


def _reached(R):
    """which squares the roads reach"""
    return {(math.floor((p[0] + a) / SIDE), math.floor((p[1] + b) / SIDE)) for _, _, _, q in R for p in q for a in (-16, 16) for b in (-16, 16)}


def _bands(x, y, R, out):
    """every piece of a road lies in the square where it begins"""
    for layer, paint, half, Q in R:
        E = []
        for i, p in enumerate(Q):
            a, b = Q[max(0, i - 1)], Q[min(len(Q) - 1, i + 1)]
            r = math.hypot(b[0] - a[0], b[1] - a[1]) or 1
            nx, ny = -(b[1] - a[1]) / r, (b[0] - a[0]) / r
            E.append([(p[0] + nx * e * half, p[1] + ny * e * half, max(0.0, p[2]) + RISE[layer], 0.0, 0.0, 1.0) for e in (1, 0, -1)])
        for i in range(len(Q) - 1):
            if math.floor(Q[i][0] / SIDE) == x and math.floor(Q[i][1] / SIDE) == y:
                for e in (0, 1):
                    out[layer].add([E[i][e], E[i][e + 1], E[i + 1][e + 1], E[i + 1][e]], paint)


def _sea(x, y):
    m = Mesh()
    for j in range(4):
        for i in range(4):
            m.add([(x * SIDE + 256 * (i + u), y * SIDE + 256 * (j + v), -40.3, 0.0, 0.0, 1.0) for u, v in ((0, 0), (1, 0), (1, 1), (0, 1))], SEA)
    return m


def mould(moulds, which):
    with open(os.path.join(moulds, 'map-%s.bin' % which), 'rb') as h:
        return h.read()


def whole(v):
    return (ctypes.c_int32 * max(1, len(v)))(*v)


def square(a):
    """makes the files of one square and gives back their names"""
    (x, y), add, paint, R, out, flat, moulds, stream = a
    S, d = 2304, fast()
    H, W = (ctypes.c_float * (S * S))(), (ctypes.c_uint8 * (4 * S * S))()
    d.part_land(H, W, S, S, x * SIDE - 640, y * SIDE - 640, flat, len(add), whole([v for f in add for v in f]), b''.join(add.values()), len(paint), whole([v for f in paint for v in f]), b''.join(paint.values()))
    K, Z = (ctypes.c_uint8 * (145 * 145 * 6))(), (ctypes.c_float * (37 * 37))()
    L = _land(x, y, bytes(K), list(Z)) if d.map_square(H, W, K, Z) else collections.defaultdict(Mesh)
    _bands(x, y, R, L)
    L['water'], made = _sea(x, y), []
    for which, layers in ((WATER, ('water', 'water_shallows')), (LAND, ('terrain',)), (ROADS, tuple(RISE))):
        if any(L[n].triangles for n in layers if n != 'water'):
            f = file(stream, x, y, which)
            with open(os.path.join(out, f), 'wb') as h:
                h.write(make(mould(moulds, which), x, y, {n: L[n] for n in layers}))
            made.append(f)
    return made


def jobs(add, paint, plan, out, flat, moulds, stream):
    """what square() needs for every square the plan touches: the strokes near it and the roads through it"""
    R = ways(plan)
    roads = _reached(R)
    Q = set(roads)
    for i, j in add:
        Q |= {(a, b) for a in range((64 * i - 560) // SIDE, (64 * i + 623) // SIDE + 1) for b in range((64 * j - 560) // SIDE, (64 * j + 623) // SIDE + 1)}

    def near(D, q):
        return {f: v for f, v in D.items() if q[0] * SIDE - 704 < 64 * f[0] < q[0] * SIDE + 1664 and q[1] * SIDE - 704 < 64 * f[1] < q[1] * SIDE + 1664}
    return [(q, near(add, q), near(paint, q), R if q in roads else [], out, flat, moulds, stream) for q in sorted(Q) if WEST <= q[0] <= EAST and SOUTH <= q[1] <= NORTH]


# ---- once, for a new world
def moulds(read, folder):
    for which, q in MODEL.items():
        with open(os.path.join(folder, 'map-%s.bin' % which), 'wb') as h:
            h.write(read('levels.rpf', PACK, name(*q, which)))
    return len(MODEL)


def blank(stream, folder):
    """empty squares for land and roads wherever the world has none, so that every square can be exchanged later. Real files, not many names for one: every new map is made of second names of them all, and a file may have 1,023"""
    made = 0
    for which in (LAND, ROADS):
        data = make(mould(folder, which), 0, 0, {})
        for x in range(WEST, EAST + 1):
            for y in range(SOUTH, NORTH + 1):
                f = os.path.join(stream, file(stream, x, y, which))
                if not os.path.exists(f):
                    with open(f, 'wb') as h:
                        h.write(data)
                    made += 1
    return made
