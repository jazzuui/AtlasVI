"""plants.py: plants painted with the brush, as the game's own lists of plants, so that thousands of them may stand on a map.

The plan has "plants": {"file": "plants.bin", "kinds": [16 digits, ...]}; plants.bin holds 20 bytes a plant: x, y, z (metres), its kind (which of "kinds"), turn (0 to 255), size (100 = as the game made it), shade (0xFFBBGGRR; white = as the game usually has this kind).
Every square of 512 m gets two lists: the plants from near, and their simple twins from afar. Trees and other tall plants are also in lists of little pictures, which stand for them on the horizon. The game takes only lists whose numbers it knows. So a map that is ready for plants (ready) loads two packs of the old land's plants; all of these stay out, and each square has one pair of their numbers for good (plants\\boxes.bin).
plants\\kinds.bin says what is known of each kind. Both hold numbers only; the shell of a list (plants-near.bin, plants-far.bin, plants-picture.bin) comes out of the person's own game."""
import ctypes
import json
import math
import os
import shutil
import struct
from concurrent.futures import ThreadPoolExecutor

import place
from formats import PUT, SYS, U, resource
from pieces import fast

HERE = os.path.dirname(os.path.abspath(__file__))
SQUARE, MOST, SMALL, PLANT, EDGE = 512, 1500, 500, 20, 20.0       # metres; plants in a row, and small ones without a far twin; bytes of a plant in the plan; how much earlier than needed a list is fetched
ROOT, ROWS, PLACES, BITS, ORDER = 0xd3593fa6, 0xba049770, 0xea6b3a96, 0x15, 0x12
ROW = 368
ITEM, SPOTS, KINDS, WORDS = 0x7c475b5d, 0xed86f522, 0x4a, 0x4f     # the blocks of a list of pictures
TALL, FARTHEST, FULL = 2.4, 7500.0, 8000                           # metres: from what height a plant gets a picture, and from how far the game shows one at most; pictures in a list
SHELLS = 'plants-near.bin', 'plants-far.bin', 'plants-picture.bin'
PART = 256                                                         # metres: a kind of which a square has many gets rows of its own for each quarter, so that what is behind the viewer can be left out
PACKS = 's13_w05_s16_w08', 's13_w09_s16_w12'
AWAY = 'P %016x -14000 -14000 -3000 -13999 -13999 -2999 -14000 -14000 -3000 -13999 -13999 -2999'
DEEP = -400.0                                                      # an empty square keeps one plant so far under the sea


def kinds():
    """{number of a plant: what is known of it}"""
    with open(os.path.join(HERE, 'plants', 'kinds.bin'), 'rb') as h:
        b = h.read()
    out, form = {}, struct.Struct('<QIIQ2f12fHHf2f')
    for i in range(U('<I', b, 4)[0]):
        q = form.unpack_from(b, 8 + form.size * i)
        out[q[0]] = dict(name=q[0], model=q[1], twin=q[2], twin_name=q[3], near=q[4], far=q[5], hi=q[6:9], lo=q[9:12], twin_hi=q[12:15], twin_lo=q[15:18], picture=q[18], green=q[19], seen=q[20])
    return out


def boxes():
    """the pairs of lists for our squares, the lists for pictures, and the other lists of their packs"""
    with open(os.path.join(HERE, 'plants', 'boxes.bin'), 'rb') as h:
        b = h.read()
    n, f, m = U('<III', b, 4)
    return [U('<QQ', b, 16 + 16 * i) for i in range(n)], U('<%dQ' % f, b, 16 + 16 * n), U('<%dQ' % m, b, 16 + 16 * n + 8 * f)


def is_ready(world):
    return all(os.path.exists(os.path.join(world, 'ground', f)) for f in SHELLS)


def ready(world, shells):
    """makes a map ready for plants, once: its game loads the two packs, and nothing of what is in them is to be seen. Counts from the next start of the map. shells: the folder with the three shells. False: this map can't have plants"""
    if is_ready(world):
        return True
    p, h = os.path.join(world, 'common', 'data', 'levels', 'americas', 'ip.meta'), os.path.join(world, 'heights.txt')
    if not all(os.path.exists(f) for f in (p, h, os.path.join(world, 'ground', 'ground.json'), *(os.path.join(shells, f) for f in SHELLS))):
        return False
    with open(p, encoding='utf-8-sig') as q:
        t = q.read()
    if PACKS[0] in t and not any(q == AWAY % boxes()[0][0][0] for q in place.lines(h)):
        return False                                               # the old land stands on this map: these lists are its own plants
    items = ''.join('    <Item>\n      <filename>platform:/levels/americas/map/terrain/%s/%s_instance_placement.rpf</filename>\n    </Item>\n  ' % (b, b) for b in PACKS)
    pairs, far, others = boxes()
    settings = place.lines(h)
    has = {place.key(q) for q in settings}
    settings += [q for q in [AWAY % n for b in (*pairs, far) for n in b] + ['m %016x' % n for n in others] if place.key(q) not in has]
    place.write(h, '\n'.join(settings) + '\n')
    if PACKS[0] not in t:
        i = t.index('</fileList>')
        place.write(p, t[:i] + items.lstrip(' ').replace('<Item>', '  <Item>', 1) + t[i:])
    for f in SHELLS:                                               # last: these files say that it is ready
        shutil.copyfile(os.path.join(shells, f), os.path.join(world, 'ground', f + '.new'))
        os.replace(os.path.join(world, 'ground', f + '.new'), os.path.join(world, 'ground', f))
    return True


def _mould(b):
    """the shell of a list: its bytes, its blocks [(kind, length, place)] and which of them is the root"""
    n, table = U('<H', b, 0x4C)[0], U('<Q', b, 0x38)[0] - SYS
    blocks = [(t, l, p - SYS) for t, l, p in (U('<IIQ', b, table + 16 * i) for i in range(n))]
    return b, blocks, blocks[(U('<Q', b, 0x20)[0] & 0xFFFFF) - 1][2]


def _settle(b, blocks, data, behind):
    """a new first part: all data in front, the descriptions of the fields behind it. behind: {kind of block: (its length, its place)} of the second part. The game keeps only so many pages of 4,096 bytes as the number at 0x4E says, and overwrites the rest"""
    def lead(o):
        return U('<Q', b, o)[0] - SYS
    table, pages, front = lead(0x38), lead(8), [q for q in blocks if q[2] < 0x10000000]
    many = 16 + 8 * (b[pages + 8] + b[pages + 9])                  # a head, and a number for each part of the file
    ends = max([a + n for _, n, a in front] + [table + 16 * len(blocks), pages + many])
    keys = [k for k in (0x28, 0x30, 0x40, 0x50) if U('<Q', b, k)[0]]
    if any(not ends <= lead(k) < len(b) for k in keys):
        raise ValueError('the plant lists of your game have another form than expected')
    words = min([ends + 15 & ~15] + [lead(k) for k in keys])       # where the descriptions begin
    n, at = bytearray(b[:0x60]), {}

    def add(q):
        n.extend(bytes(-len(n) % 16))
        n.extend(q)
        return len(n) - len(q)
    for first in (True, False):
        for t, l, a in sorted(front, key=lambda q: {ROOT: 0, ROWS: 1, ITEM: 1}.get(q[0], 9)):
            if (t in (ROOT, ROWS, ITEM)) == first:
                q = data.get(t, b[a:a + l])
                at[t] = add(q), len(q)
        if first:
            new_table, new_pages = add(bytes(16 * len(blocks))), add(b[pages:pages + many])
    n.extend(bytes((words - len(n)) % 16))
    move, tail = len(n) - words, bytearray(b[words:])
    PUT('<H', n, 0x4E, len(n) + 4095 >> 12)
    for o in range(0, len(tail) - 7, 8):
        v = U('<Q', tail, o)[0]
        if SYS + words <= v < SYS + len(b):
            PUT('<Q', tail, o, v + move)
    n += tail
    for k in keys:
        PUT('<Q', n, k, SYS + lead(k) + move)
    PUT('<QQ', n, 8, SYS + new_pages, U('<Q', b, 16)[0])
    PUT('<Q', n, 0x38, SYS + new_table)
    for i, (t, l, a) in enumerate(blocks):
        PUT('<IIQ', n, new_table + 16 * i, t, behind[t][0] if a >= 0x10000000 else at[t][1], SYS + (0x10000000 + behind[t][1] if a >= 0x10000000 else at[t][0]))
    n.extend(bytes(-len(n) % 16))
    kept = U('<H', n, 0x4E)[0]
    if len(n) + 4095 >> 12 == kept:                                # the descriptions must not lie on a page that stays
        n.extend(bytes((kept << 12) + 16 - len(n)))
    return n


def _list(mould, number, partner, rows, near, reach):
    """one list. rows: [(record, places, lowest corner, highest corner)]. Gives back the file and its line for heights.txt"""
    b, blocks, root = mould
    no, b = {t: i + 1 for i, (t, _, _) in enumerate(blocks)}, bytearray(b)
    records, places, bits, order = bytearray(), bytearray(), bytearray(), bytearray()
    for r, q, _, _ in rows:
        r, n = bytearray(r), len(q) // 64
        PUT('<Q', r, 0x90, no[PLACES] | len(places) << 20)
        PUT('<Q', r, 0x148, no[BITS] | len(bits) << 20)
        if near and U('<H', r, 0x88)[0]:
            PUT('<Q', r, 0x80, no[ORDER] | len(order) << 20)
            order += struct.pack('<%dH' % n, *range(n))
        records += r
        places += q
        bits += bytes(4 * ((n + 31) // 32))
    lo, hi = [min(q[2][k] for q in rows) for k in range(3)], [max(q[3][k] for q in rows) for k in range(3)]
    middle, half = [(p + q) / 2 for p, q in zip(lo, hi)], math.dist(lo, hi) / 2 + reach + EDGE      # the place from where it is wanted has to be a cube
    a, z = [v - half for v in middle], [v + half for v in middle]
    PUT('<Q', b, root + 0x10, number)
    if near:
        PUT('<Q', b, root + 0x28, partner)
    PUT('<16f', b, root + 0x90, *a, a[0], *z, z[0], *lo, lo[0], *hi, hi[0])
    PUT('<Q', b, root + 0x148, no[ROWS])
    PUT('<HH', b, root + 0x150, len(rows), len(rows))
    data = {ROOT: bytes(b[root:root + next(l for t, l, _ in blocks if t == ROOT)]), ROWS: records, BITS: bits}
    if near:
        data[ORDER] = order or bytes(16)
    s = _settle(b, blocks, data, {PLACES: (len(places), 0)})
    return resource(bytes(s), bytes(places), 0, 3), 'P %016x ' % number + ' '.join('%.2f' % v for v in (*a, *z, *lo, *hi))


def quarters(q, x, y):
    """one kind in the square whose south-west corner is x, y, cut into its four quarters"""
    n = len(q) // 24
    out, c = ctypes.create_string_buffer(len(q)), (ctypes.c_int * 4)()
    fast().plants_quarters(q, n, x + PART, y + PART, out, c)
    b, at, o = out.raw, 0, []
    for k in c:
        if k:
            o.append(b[at:at + 24 * k])
        at += 24 * k
    return o


def _square(moulds, K, x, y, plants, pair):
    """the two lists of the square whose south-west corner is x, y. plants: {number of a kind: its plants, 24 bytes each}"""
    d, N, F, reach_near, reach_far = fast(), [], [], 0, 0

    def row(k, q, near, partner):
        n, hi, lo = len(q) // 24, K[k]['hi' if near else 'twin_hi'], K[k]['lo' if near else 'twin_lo']
        record, places, box = ctypes.create_string_buffer(bytes(moulds[not near][0][pattern[not near]:pattern[not near] + ROW]), ROW), ctypes.create_string_buffer(64 * n), (ctypes.c_float * 6)()
        d.plant_row(q, n, (ctypes.c_float * 3)(*hi), (ctypes.c_float * 3)(*lo), K[k]['near' if near else 'far'], near, partner, K[k]['name' if near else 'twin_name'], K[k]['model' if near else 'twin'], record, places, box)
        r = bytearray(record.raw)
        PUT('<Q', r, 8, ((pair[0] & 0xFFFFFFFF) << 32 | len(N if near else F) << 1 | near) * 0x9E3779B97F4A7C15 & (1 << 64) - 1)      # a number of its own
        return r, places.raw, box[:3], box[3:]
    pattern = [next(a for t, _, a in m[1] if t == ROWS) for m in moulds]
    todo = []
    for k in sorted(plants):
        for q in quarters(plants[k], x, y) if len(plants) <= 40 and len(plants[k]) > 24 * 60 else [plants[k]]:
            n = len(q) // 24
            parts = -(-n // (MOST if K[k]['twin'] else SMALL))
            todo += [(k, q[24 * (n * t // parts):24 * (n * (t + 1) // parts)]) for t in range(parts)]
    for k, q in todo:
        N.append(row(k, q, 1, len(F) if K[k]['twin'] else -1))
        reach_near = max(reach_near, U('<f', N[-1][0], 0x168)[0])
        if K[k]['twin']:
            F.append(row(k, q, 0, 0))
            reach_far = max(reach_far, K[k]['far'])
    if not F:                                                      # something must be in it: one plant deep down
        k = next(k for k in sorted(K) if K[k]['twin'])
        F.append(row(k, struct.pack('<5fI', x + SQUARE / 2, y + SQUARE / 2, DEEP, 0, 1, 0xFFFFFFFF), 0, -1))
        reach_far = 50
    if not N:
        k = min(K, key=lambda k: (K[k]['twin'] != 0, k))             # best one without a twin, but any will do
        N.append(row(k, struct.pack('<5fI', x + SQUARE / 2, y + SQUARE / 2, DEEP, 0, 1, 0xFFFFFFFF), 1, -1))
        reach_near = 50
    if len(N) > 178:
        raise ValueError('too many different plants stand close together (at %d, %d): please take some kinds away there' % (x, y))
    return _list(moulds[0], pair[0], pair[1], N, True, reach_near), _list(moulds[1], pair[1], pair[0], F, False, reach_far)


def pictures(mould, number, plants, kinds, K):
    """one list of little pictures. plants: 24 bytes each; kinds: the number of each one's kind"""
    (b, blocks, root), n = mould, len(kinds)
    b, no, item = bytearray(b), {t: i + 1 for i, (t, _, _) in enumerate(blocks)}, next(a for t, _, a in blocks if t == ITEM)
    used = sorted(set(kinds))
    spots, h, which = ctypes.create_string_buffer(16 * n), (ctypes.c_float * 12)(), {k: K[k]['picture'] for k in used}
    fast().plant_pictures(plants, n, (ctypes.c_uint16 * n)(*[which[k] for k in kinds]), spots, h)
    seen, lo, hi = min(FARTHEST, max(K[k]['seen'] for k in used)), h[:3], h[3:6]
    ball = seen + h[11]
    PUT('<Q', b, item + 8, number * 0x9E3779B97F4A7C15 & (1 << 64) - 1)
    PUT('<3f', b, item + 0x38, *h[8:11])
    PUT('<f', b, item + 0x60, ball)
    PUT('<12f', b, item + 0x80, *lo, lo[0], *hi, hi[0], h[6], h[7], 0, h[6])
    PUT('<2f', b, item + 0xB8, seen - 1, seen)
    for o, t, c in ((0x158, KINDS, len(used)), (0x168, WORDS, len(used)), (0x178, SPOTS, n)):
        PUT('<Q', b, item + o, no[t])
        PUT('<HH', b, item + o + 8, c, c)
    middle, reach = [(p + q) / 2 for p, q in zip(lo, hi)], ball + math.dist(lo, hi) / 2
    a, z = [v - reach for v in middle], [v + reach for v in middle]
    PUT('<Q', b, root + 0x10, number)
    PUT('<16f', b, root + 0x90, *a, a[0], *z, z[0], *lo, lo[0], *hi, hi[0])
    PUT('<HH', b, root + 0x160, 1, 1)
    models = struct.pack('<%dI' % len(used), *sorted(K[k]['model'] for k in used))
    models += bytes(-len(models) % 16)
    s = _settle(b, blocks, {ITEM: bytes(b[item:item + 416]), WORDS: struct.pack('<%dQ' % len(used), *used)}, {SPOTS: (16 * n, 0), KINDS: (4 * len(used), 16 * n)})
    return resource(bytes(s), spots.raw + models, 0, 3), 'P %016x ' % number + ' '.join('%.2f' % v for v in (*a, *z, *lo, *hi))


def _far(plants, runs, names, K, w, h, x0, y0, free):
    """which picture goes into which list: {number of a list: (its plants, the kind of each)}. Every big square has a list of its own, and as many more as its trees need"""
    many = {v: -(-w // v) * -(-h // v) for v in (1024, 2048, 4096, 8192)}      # squares of this width on the map
    side = 1024 if many[1024] <= len(free) // 2 else next(v for v in many if v > 1024 and (many[v] <= len(free) or v == 8192))
    wide, n, r = -(-w // side), len(plants) // 24, len(runs) // 4
    high = [K[names[k]]['hi'][2] - K[names[k]]['lo'][2] if K[names[k]]['picture'] != 0xFFFF else 0 for k in runs[2::4]]
    out, kind, lists = ctypes.create_string_buffer(24 * n + 1), (ctypes.c_uint16 * (n + 1))(), (ctypes.c_int * (2 * len(free)))()
    c = fast().plants_far(plants, (ctypes.c_int * len(runs))(*runs), r, (ctypes.c_float * (r + 1))(*[v if v >= TALL else 0 for v in high]), x0, y0, side, wide, wide * -(-h // side), len(free), FULL, out, kind, lists)
    o, at, b = {}, 0, memoryview(out)
    for i in range(c):
        s, k = lists[2 * i:2 * i + 2]
        o[free[s]] = bytes(b[24 * at:24 * (at + k)]), [names[v] for v in kind[at:at + k]]
        at += k
    return o


def name(number):
    return 'hash_%016x.zmap' % number


def _where(squares, pairs, note):
    """a big map has more squares than there are lists. There only a square with plants gets one, and keeps it as long as it has plants. note: the file that remembers which. Gives back {square: number of its pair}"""
    try:
        with open(note, encoding='utf-8') as h:
            was = {tuple(q): k for q, k in ((v[:2], v[2]) for v in json.load(h))}
    except (FileNotFoundError, ValueError, TypeError, IndexError):
        was = {}
    if len(squares) > pairs:
        raise ValueError('plants stand on %d squares of this map (512 m each), and the game takes them on %d at most. Please take some away' % (len(squares), pairs))
    now = {}
    for q in sorted(squares):
        k = was.get(q, -1)
        if 0 <= k < pairs and k not in now.values():
            now[q] = k
    taken = set(now.values())
    free = iter([k for k in range(pairs) if k not in taken])
    for q in sorted(squares):
        if q not in now:
            now[q] = next(free)
    place.write(note, json.dumps(sorted([*q, k] for q, k in now.items())))
    return now


def build(plan, folder, area, moulds, had, out):
    """writes the lists of all squares with plants into <out>\\stream. had: the numbers of plant lists this world has already (a square without plants gets an empty one). Gives back the lines for heights.txt and how many plants"""
    P, x0, y0, w, h = plan.get('plants') or {}, *area
    B, far, _ = boxes()
    wide, squares = -(-w // SQUARE), -(-w // SQUARE) * -(-h // SQUARE)
    b = b''
    if P.get('kinds'):
        with open(os.path.join(folder, P.get('file', 'plants.bin')), 'rb') as q:
            b = q.read()
    K, names, D, first = kinds(), [int(k, 16) for k in P.get('kinds', [])], {}, {}
    if len(b) % PLANT:
        raise ValueError('plants.bin does not fit to its plan')
    n = len(b) // PLANT
    for i, k in enumerate(names):
        first.setdefault(k, i)
    plants, runs = ctypes.create_string_buffer(24 * n + 1), (ctypes.c_int * (4 * n + 1))()
    own = (ctypes.c_int * (len(names) + 1))(*[first[k] if k in K else -1 for k in names])      # a plant that nobody knows is left out
    r = fast().plants_sort(b, n, own, bytes(K[k]['green'] if k in K else 0 for k in names), len(names), x0, y0, w, h, SQUARE, plants, runs)
    if r < 0:
        raise ValueError('a plant stands outside of the map')
    runs, at = runs[:4 * r], 0
    for i in range(r):
        x, y, k, c = runs[4 * i:4 * i + 4]
        D.setdefault((x, y), {})[names[k]] = at, at + c
        at += c
    plants = plants.raw[:24 * at]
    had = {n for q in (*B, far) for n in q} & set(had)
    if squares <= len(B):                                          # every square has a pair of lists of its own
        squares = {(i % wide, i // wide): q for i, q in enumerate(B[:squares])}
    else:
        bare = (q for q in ((i % wide, i // wide) for i in range(squares)) if q not in D)
        squares = {q: B[k] for q, k in _where(D, len(B), os.path.join(moulds, 'plants-where.json')).items()}
        used = {q[0] for q in squares.values()}
        squares.update({next(bare): q for q in B if q[0] in had and q[0] not in used})      # a pair that nobody needs any more gets a square without plants
    todo = [s for s in sorted(squares) if s in D or squares[s][0] in had]
    P = _far(plants, runs, names, K, w, h, x0, y0, far)
    for n in far:                                                  # a list that was in use and is not any more: one tree deep down
        if n in had and n not in P:
            k = next(k for k in sorted(K) if K[k]['picture'] != 0xFFFF)
            P[n] = struct.pack('<5fI', x0 + SQUARE / 2, y0 + SQUARE / 2, DEEP, 0, 1, 0xFFFFFFFF), [k]
    if not todo and not P:
        return [], 0
    shells = []
    for f in SHELLS:
        with open(os.path.join(moulds, f), 'rb') as q:
            shells.append(_mould(q.read()))

    def one(s):
        lines = []
        if s in P:
            both = [(pictures(shells[2], s, *P[s], K), s)]
        else:
            both = zip(_square(shells[:2], K, x0 + SQUARE * s[0], y0 + SQUARE * s[1], {k: plants[24 * a:24 * e] for k, (a, e) in D.get(s, {}).items()}, squares[s]), squares[s])
        for (data, line), n in both:
            with open(os.path.join(out, 'stream', name(n)), 'wb') as q:
                q.write(data)
            lines.append(line)
        return lines
    with ThreadPoolExecutor(6) as ex:
        return [q for r in ex.map(one, [*todo, *P]) for q in r], len(b) // PLANT
