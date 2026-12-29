"""Solid shapes: what people stand on and bump into. Takes single shapes out of the game's solid files, turns and moves them, and puts them together to one solid that lies inside a model's own file.

A solid file is a list of meshes, each for one purpose (its "kind", 16 bytes). A mesh has points and shapes of 16 bytes; byte 3 of a shape says what it is:
0 a triangle (points at +4, +6, +8, its neighbours at +10, +12, +14), 1 a ball, 2 a rod, 3 a box (four corners), 4 a cylinder. The rounded ones have their radius at +4."""
import collections
import math
import struct

GET, PUT = struct.unpack_from, struct.pack_into
BASE = 0x50000000                                  # where the first part of a file lies for the game
CORNERS = {0: (4, 6, 8), 1: (0,), 2: (0, 8), 3: (4, 6, 8, 10), 4: (0, 8)}
LEAF = 4                                           # so many shapes at most in one leaf of the search tree
ONE = struct.pack('<4f', 1, 1, 1, 1)
HEAD, MESH = 0xB0, 0x150


def at(d, o):
    return GET('<Q', d, o)[0] & 0xFFFFFFF


def box_of(points, shape):
    """low and high corner of one shape"""
    k = shape[3]
    p = [points[GET('<H', shape, o)[0]] for o in CORNERS[k]]
    if k == 3:                                     # the other four corners lie opposite
        m = [sum(q[a] for q in p) / 4 for a in range(3)]
        p = p + [tuple(2 * m[a] - q[a] for a in range(3)) for q in p]
    r = GET('<f', shape, 4)[0] if k in (1, 2, 4) else 0.0
    return [min(q[a] for q in p) - r for a in range(3)], [max(q[a] for q in p) + r for a in range(3)]


class Mesh:
    def __init__(self, kind, head, points, shapes):
        self.kind, self.head, self.points, self.shapes = kind, head, points, shapes

    def move(self, centre, turn, to):
        """turned round `centre` by `turn` (x, y, z, w), which then lies at `to`"""
        x, y, z, w = turn
        r = ((1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)),
             (2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)),
             (2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)))
        a, b, c = centre
        self.points = [tuple(to[i] + r[i][0] * (p[0] - a) + r[i][1] * (p[1] - b) + r[i][2] * (p[2] - c) for i in range(3)) for p in self.points]
        return self


def pick(d, number, wanted):
    """one mesh of a solid file with only the shapes [(first, behind the last)] of `wanted`"""
    c = GET('<Q', d, at(d, 0x70) + 8 * number)[0] & 0xFFFFFFF
    k = at(d, 0x88) + 16 * number
    many, n = GET('<2I', d, c + 0xD0)
    size, mid = GET('<3f', d, c + 0x90), GET('<3f', d, c + 0xA0)
    raw = GET('<%dh' % (3 * many), d, at(d, c + 0xB0))
    points = [tuple(raw[i + j] * size[j] + mid[j] for j in range(3)) for i in range(0, 3 * many, 3)]
    stuff = GET('<%dQ' % GET('<I', d, c + 0x120)[0], d, at(d, c + 0xF0))
    which = d[at(d, c + 0x118):at(d, c + 0x118) + n] if at(d, c + 0x118) else bytes(n)
    names, runs = GET('<2I', d, c + 0x140)
    marks = GET('<%dQ' % names, d, at(d, c + 0x138)) if at(d, c + 0x138) else (0,)
    mark = []
    if at(d, c + 0x148):
        for i in range(runs // 2):
            m, times = GET('<2H', d, at(d, c + 0x148) + 4 * i)
            mark += [m] * times
    mark = (mark + [0] * n)[:n]
    first, shapes = at(d, c + 0x88), []
    for a, b in wanted:
        for i in range(a, b):
            shapes.append((bytearray(d[first + 16 * i:first + 16 * i + 16]), stuff[which[i]] if which[i] < len(stuff) else stuff[0], marks[mark[i]] if mark[i] < len(marks) else marks[0]))
    used = sorted({GET('<H', s, o)[0] for s, _, _ in shapes for o in CORNERS[s[3]]})
    new = {v: i for i, v in enumerate(used)}
    for s, _, _ in shapes:
        for o in CORNERS[s[3]]:
            PUT('<H', s, o, new[GET('<H', s, o)[0]])
    return Mesh(bytes(d[k:k + 16]), bytes(d[c:c + MESH]), [points[v] for v in used], shapes)


def join(meshes):
    """meshes of one kind become one"""
    out = Mesh(meshes[0].kind, meshes[0].head, [], [])
    for m in meshes:
        n = len(out.points)
        out.points += m.points
        for s, a, b in m.shapes:
            for o in CORNERS[s[3]]:
                PUT('<H', s, o, GET('<H', s, o)[0] + n)
            out.shapes.append((s, a, b))
    return out


def tree(box, leaf):
    """the search tree over boxes [(low, high)]: (their order, the nodes, its head without the pointer, how many nodes)"""
    order, nodes = [], []

    def build(ids):
        lo = [min(box[i][0][k] for i in ids) for k in range(3)]
        hi = [max(box[i][1][k] for i in ids) for k in range(3)]
        me = len(nodes)
        nodes.append(None)
        if len(ids) <= leaf:
            nodes[me] = (lo, hi, len(order), len(ids))
            order.extend(ids)
            return
        ax = max(range(3), key=lambda k: hi[k] - lo[k])
        ids = sorted(ids, key=lambda i: (box[i][0][ax] + box[i][1][ax], i))
        h = len(ids) // 2
        build(ids[:h])
        build(ids[h:])
        nodes[me] = (lo, hi, len(nodes) - me, 0)

    build(list(range(len(box))))
    lo, hi = nodes[0][0], nodes[0][1]
    mid = [(a + b) / 2 for a, b in zip(lo, hi)]
    q = [max((b - a) / 2, .01) / 32760 for a, b in zip(lo, hi)]
    head = struct.pack('<3fI3ff3ff3fI3fI', *lo, 1, *hi, .005, *mid, .0025, *(1 / v for v in q), 0x4B47FE70, *q, 0x33A3D852)
    mid, q = GET('<3f', head, 32), GET('<3f', head, 64)
    rows = b''.join(struct.pack('<6h2H', *(max(-32768, math.floor((a[k] - mid[k]) / q[k]) - 1) for k in range(3)), *(min(32767, math.ceil((b[k] - mid[k]) / q[k]) + 1) for k in range(3)), first, count) for a, b, first, count in nodes)
    return order, rows, head, len(nodes)


def _box(b, o, lo, hi):
    mid = [(a + c) / 2 for a, c in zip(lo, hi)]
    PUT('<f', b, o + 0x14, math.dist(hi, mid) * 1.0001 + .001)
    PUT('<3f', b, o + 0x20, *hi)
    PUT('<3f', b, o + 0x30, *lo)
    PUT('<3f', b, o + 0x40, *mid)
    PUT('<3f', b, o + 0x50, *mid)


def solid(mould, meshes, start, whole=None):
    """these meshes as one solid that begins at byte `start` of a model's file; `mould`: a solid file of the game, for what all of them have in common.
    whole: (low, high) = every box in it is this one, those of its search tree too. Then the points may be moved about in it while the game runs"""
    base = BASE + start
    n = bytearray(mould[:HEAD])
    still = mould[at(mould, 0x78):at(mould, 0x78) + 64]

    def put(b):
        n.extend(bytes(-len(n) % 16))
        o = len(n)
        n.extend(b)
        return base + o

    children, boxes = [], []
    for m in meshes:
        points, shapes = m.points, m.shapes
        if not 0 < len(points) < 65535 or not 0 < len(shapes) < 65535:
            raise ValueError('a solid with %d points and %d shapes' % (len(points), len(shapes)))
        order, rows, head, many = tree([whole or box_of(points, s) for s, _, _ in shapes], LEAF)
        shapes = [shapes[i] for i in order]
        stuff = list(dict.fromkeys(a for _, a, _ in shapes))
        marks = list(dict.fromkeys(b for _, _, b in shapes))
        sides = collections.defaultdict(list)
        flat = [(i, [GET('<H', s, o)[0] for o in (4, 6, 8)]) for i, (s, _, _) in enumerate(shapes) if s[3] == 0]
        for i, t in flat:
            for k in range(3):
                sides[frozenset((t[k], t[(k + 1) % 3]))].append(i)
        for i, t in flat:
            for k in range(3):
                o = [x for x in sides[frozenset((t[k], t[(k + 1) % 3]))] if x != i]
                PUT('<H', shapes[i][0], 10 + 2 * k, o[0] if len(o) == 1 else 0xFFFF)
        lo, hi = [min(v[a] for v in points) for a in range(3)], [max(v[a] for v in points) for a in range(3)]
        mid = GET('<3f', struct.pack('<3f', *[(a + b) / 2 for a, b in zip(lo, hi)]))
        q = GET('<3f', struct.pack('<3f', *[max((b - a) / 2, .01) / 32766 for a, b in zip(lo, hi)]))
        all_ = [box_of(points, s) for s, _, _ in shapes]
        low, high = whole or ([min(b[0][a] for b in all_) for a in range(3)], [max(b[1][a] for b in all_) for a in range(3)])
        c = bytearray(m.head)
        _box(c, 0, low, high)
        c[0x60:0x70] = ONE
        PUT('<I', c, 0x84, len(points))
        PUT('<3f', c, 0x90, *q)
        PUT('<3f', c, 0xA0, *mid)
        PUT('<2I', c, 0xD0, len(points), len(shapes))
        for o in range(0x70, MESH, 8):
            if BASE <= GET('<Q', c, o)[0] < BASE + 0x10000000:
                PUT('<Q', c, o, 0)                 # no pointer of the old file stays
        PUT('<Q', c, 0xB0, put(b''.join(struct.pack('<3h', *(max(-32767, min(32767, round((v[a] - mid[a]) / q[a]))) for a in range(3))) for v in points)))
        PUT('<Q', c, 0x88, put(b''.join(bytes(s) for s, _, _ in shapes)))
        PUT('<Q', c, 0xF0, put(struct.pack('<%dQ' % len(stuff), *stuff)))
        PUT('<I', c, 0x120, len(stuff))
        PUT('<Q', c, 0x118, put(bytes(stuff.index(a) for _, a, _ in shapes)))
        nodes = put(rows)
        PUT('<Q', c, 0x130, put(head + struct.pack('<QII', nodes, many, many) + bytes(16)))
        runs = []
        for _, _, b in shapes:
            if runs and runs[-1][0] == marks.index(b) and runs[-1][1] < 65535:
                runs[-1][1] += 1
            else:
                runs.append([marks.index(b), 1])
        PUT('<Q', c, 0x138, put(struct.pack('<%dQ' % len(marks), *marks)))
        PUT('<2I', c, 0x140, len(marks), 2 * len(runs))
        PUT('<Q', c, 0x148, put(b''.join(struct.pack('<2H', *r) for r in runs)))
        children.append(put(bytes(c)))
        boxes.append((low, high))
    k = len(children)
    lo, hi = [min(b[0][a] for b in boxes) for a in range(3)], [max(b[1][a] for b in boxes) for a in range(3)]
    turns = put(still * k)
    PUT('<Q', n, 0x70, put(struct.pack('<%dQ' % k, *children)))
    PUT('<Q', n, 0x78, turns)
    PUT('<Q', n, 0x80, turns)
    PUT('<Q', n, 0x88, put(b''.join(m.kind for m in meshes)))
    PUT('<2H', n, 0x98, k, k)
    PUT('<Q', n, 0xA0, 0)
    n[0x60:0x70] = ONE
    if k > 5:                                      # more than five meshes have a tree of their own; a leaf holds one mesh, by its number
        order, rows, head, many = tree(boxes, 1)
        rows = bytearray(rows)
        for i in range(many):
            first, count = GET('<2H', rows, 16 * i + 12)
            if count:
                PUT('<H', rows, 16 * i + 12, order[first])
        nodes = put(bytes(rows) + bytes(32))
        PUT('<Q', n, 0xA0, put(head + struct.pack('<QII', nodes, many, many + 2) + bytes(16)))
    _box(n, 0, lo, hi)
    n[:16] = bytes(16)                             # a solid inside a model has no head of its own
    PUT('<I', n, 0x3C, 1)
    return bytes(n) + bytes(-len(n) % 16 + 16)
