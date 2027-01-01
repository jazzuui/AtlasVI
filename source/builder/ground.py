"""ground.py: a flat sea bed the size of 4 x 3 blocks of 4 km that the editor can raise, made of the game's own lists of its ground.

Twelve blocks of the game's ground (2,048 m each) are laid out at twice their size. Everything inside a block keeps its number and its family (which piece stands for which four finer ones); only place, size and content are ours.
Pieces of one block: 1,024 of 128 m (a point every 2 m), 256 of 256 m, 16 of 1,024 m, 4 of 2,048 m and one of 4,096 m. All hang at sea level and have roomy boxes, so land may rise 505 m without a list being changed.
A bigger ground takes more of the game's blocks (20.5 km), and beyond that there are not enough whole ones: there every block is used four times side by side (twins). Its lists hold four times the pieces, and the pieces it does not have itself
bear the names of blocks that such a map does not load. So every file still stands for one of the game's own: only then it has a place in the game's books and gets its pictures.
The game's finest pieces keep their places in the lists, as the game wants it, but wear the 128 m piece they lie on."""
import collections
import json
import math
import os
import struct
from concurrent.futures import ProcessPoolExecutor

from formats import F, PUT, Lists, Trouble, U, beside, contents, long, number, resource, short

TERRAIN = 'levels/americas/map/terrain/'
BLOCKS = ('n05_e01_n08_e04', 'n05_w17_n08_w20', 'n13_w09_n16_w12', 's01_w09_s04_w12',           # south row, from the west; all complete, and nothing but ground in their lists
          's01_w13_s04_w16', 's05_w09_s08_w12', 's09_w01_s12_w04', 's09_w05_s12_w08',
          's09_w09_s12_w12', 's13_w05_s16_w08', 's13_w09_s16_w12', 's05_w01_s08_w04')
ROADS = 'n13_w05_n16_w08'                                          # the editor's road pieces belong to this block: it is loaded too, but nothing of it is placed
EAST, NORTH, BLOCK = 4, 3, 4096
X0, Y0 = -6144, -5120                                              # the south-west corner of the ground, in the world's metres
AREA = X0, Y0, EAST * BLOCK, NORTH * BLOCK
# all whole blocks but the one for roads. The first ones have the most files of solid ground, the last ones have more than ground in their lists
MORE = ('s01_w09_s04_w12', 'n13_w09_n16_w12', 's05_w09_s08_w12', 's09_w05_s12_w08', 's01_w13_s04_w16', 'n05_e01_n08_e04', 's05_w01_s08_w04', 's13_w09_s16_w12', 'n05_w17_n08_w20', 's09_w09_s12_w12', 's09_w01_s12_w04', 's13_w05_s16_w08',
        's05_w05_s08_w08', 'n09_w01_n12_w04', 'n09_w09_n12_w12', 'n01_w09_n04_w12', 'n05_w01_n08_w04', 'n09_w05_n12_w08', 'n01_w05_n04_w08', 'n13_w01_n16_w04', 'n09_w13_n12_w16', 'n05_w13_n08_w16', 'n01_w13_n04_w16', 'n17_w05_n20_w08', 'n05_w09_n08_w12')
# the sizes of ground: its corner, how many blocks from west to east and from south to north, how often each is used along each side, and which ones. All have their middle at the same place
SIZES = {'16': (X0, Y0, EAST, NORTH, 1, BLOCKS), '20': (-8192, -9216, 5, 5, 1, MORE), '24': (-10240, -11264, 3, 3, 2, MORE[:9])}
# the blocks that lend their names to twins: the ones not used themselves, the fullest first
LEND = {'24': MORE[9:] + ('s01_w01_s04_w04', 's05_w13_s08_w16', 'n01_e01_n04_e04', 's01_e01_s04_e04', 'n05_w05_n08_w08', 's01_w05_s04_w08', 'n01_w01_n04_w04', 'n01_w17_n04_w20', 'n09_e01_n12_e04', 'n17_w01_n20_w04', 'n17_w09_n20_w12', 's05_e01_s08_e04')}
FLAT, TALL = -60.0, 512.0                                          # how deep the sea bed lies; how far every piece's box reaches up and down
LEVELS = 'lod', 'slod', 'slod2', 'slod3', 'slod4'                  # the game's words for its five sizes of far pieces
WIDE = dict(lod=128, slod=256, slod2=1024, slod3=2048, slod4=4096)
SEEN = dict(hd=171.0, lod=600.0, slod=1200.0, slod2=2400.0, slod3=4800.0, slod4=40000.0)         # a piece is drawn from this far away
FINER = dict(hd=0.0, lod=171.0, slod=600.0, slod2=1200.0, slod3=2400.0, slod4=4800.0)            # and gives way to finer ones from here on
FETCH = dict(hd=450.0, lod=800.0, slod=1450.0, slod2=2700.0, slod3=5200.0, slod4=41000.0)        # a list is fetched this much further out
SOLID = 256                                                        # a square of solid ground


def corner(k):
    """where block number k of BLOCKS lies in the world"""
    return X0 + BLOCK * (k % EAST), Y0 + BLOCK * (k // EAST)


def cells(block):
    """the 16 squares of 512 m of a block, by name"""
    a, b, c, d = block.split('_')
    return ['%s%02d_%s%02d' % (a[0], n, b[0], e) for n in range(int(a[1:]), int(c[1:]) + 1) for e in range(int(b[1:]), int(d[1:]) + 1)]


def origin(block):
    """the south-west corner of a block where the game has it"""
    a, b, c, d = block.split('_')
    return tuple(512 * min(int(q[1:]) - 1 if q[0] in 'ne' else -int(q[1:]) for q in p) for p in ((b, d), (a, c)))


def pieces(block):
    """{short number: (name, size)} of every piece of ground a block may have"""
    C, out = cells(block), {}
    names = [(block + '_slod4', 'slod4')]
    for c in C:
        names += [('%s_%03d%s_hd' % (c, i, s), 'hd') for i in range(1, 65) for s in ('', 'a', 'b', 'c', 'd')]
        names += [('%s_%03d_lod' % (c, i), 'lod') for i in range(1, 65)] + [('%s_%03d_slod' % (c, i), 'slod') for i in range(1, 17)]
        names += [(c + '_slod2', 'slod2')] + [('%s_%s_slod3' % (c, d), 'slod3') for d in C if d != c]
    for n, level in names:
        out[short(n)] = n, level
    return out


def area(size):
    """west, south, width and height of a size of ground"""
    x, y, e, n, t, _ = SIZES[size]
    return x, y, e * t * BLOCK, n * t * BLOCK


def _lists(folder):
    for f in sorted(os.listdir(folder)):
        with open(os.path.join(folder, f), 'rb') as h:
            raw = h.read()
        try:
            yield number(f), Lists(raw)
        except (ValueError, struct.error, KeyError):               # something else than a list lies there too
            continue


def block(a):
    """all lists of one block, new. Gives back the settings lines, the pieces {short number: (name, size, name of its file, stands alone, x, y)} and which pieces each list holds"""
    name, folder, x0, y0, out = a
    ox, oy = origin(name)
    kinds, all_ = pieces(name), list(_lists(folder))
    # where every piece stands
    at, field = {}, {}
    for _, m in all_:
        for o, _ in m.rows('entities'):
            j = U('<I', m.s, o + 0x44)[0]
            if j not in kinds or kinds[j][1] == 'hd':
                continue
            w = WIDE[kinds[j][1]]
            x, y = (int((v - q) * 2 // w) * w for v, q in zip(U('<2f', m.s, o + 0x38), (ox, oy)))
            if j in at or not (0 <= x < BLOCK and 0 <= y < BLOCK):
                raise Trouble('The ground of your game is another one than expected (%s).' % kinds[j][0])
            at[j] = x, y
            if w == 128:
                field[x // 128, y // 128] = j
    have = collections.Counter(kinds[j][1] for j in at)
    if have != dict(lod=1024, slod=256, slod2=16, slod3=4, slod4=1) or len(field) != 1024:
        raise Trouble('The ground of your game is another one than expected (%s: %s).' % (name, dict(have)))
    lines, found, holds, taken = [], {}, {}, set()
    # the real names of the files: the game asks for pieces and lists of models by the short number of their name too, which cannot be worked out from the long one
    true = {long(n): n for q in kinds.values() for n in (q[0], q[0] + '_children')}
    true.update((long(n), n) for n in cells(name) + [name + '_metadata'])

    def put(file, m):
        with open(os.path.join(out, file), 'wb') as h:
            h.write(m.file())

    def named(num):
        if num not in true:
            raise Trouble('The ground of your game is another one than expected (%s: a file without a name).' % name)
        return true[num]
    for num, m in all_:
        s = m.s
        if types := m.rows('archetypes'):
            k = 0
            for o, f in types:
                j = U('<I', s, o + f[F['name']])[0]
                if j not in at:
                    continue
                n, level = kinds[j]
                w = WIDE[level] / 2
                book = U('<Q', s, o + 0x18)[0]                      # the file the piece lies in; none: the piece is a file of its own
                found[j] = n, level, named(book or long(n)), not book, x0 + at[j][0], y0 + at[j][1]
                PUT('<3f', s, o + f[F['bbMin']], -w, -w, -TALL)
                PUT('<3f', s, o + f[F['bbMax']], w, w, TALL)
                PUT('<3f', s, o + f[F['bsCentre']], 0.0, 0.0, 0.0)
                PUT('<f', s, o + f[F['bsRadius']], math.hypot(w, w, TALL) + .01)
                PUT('<f', s, o + f[F['lodDist']], SEEN[level])
                k += 1
            if k:
                put(named(num) + '.ztyp', m)
            continue
        if m.fields.get(m.kind, {}).get(F['entities']) is None:
            continue
        use, rest = [], []
        for o, _ in m.rows('entities'):
            j = U('<I', s, o + 0x44)[0]
            level = kinds[j][1] if j in kinds else None
            if level == 'hd':
                j = field.get(tuple(int((v - q) // 64) for v, q in zip(U('<2f', s, o + 0x38), (ox, oy))))
                if j is None or j in taken:                        # a second one on the same field is not needed
                    level = None
                else:
                    taken.add(j)
            (use if level else rest).append((o, level, j))
        if not use:
            lines.append('m %016x' % num)                          # this list stays out
            continue
        low, high, first = [9e9] * 3, [-9e9] * 3, {}
        for o, level, j in use:
            w = WIDE[kinds[j][1]] / 2
            first.setdefault(s[o + 0x7E], j)
            p = x0 + at[j][0] + w, y0 + at[j][1] + w, 0.0
            PUT('<3f', s, o + 0x38, *p)
            PUT('<2f', s, o + 0x60, SEEN[level], FINER[level])
            if level == 'hd':
                PUT('<Q', s, o + 0x20, long(kinds[j][0]))
                PUT('<I', s, o + 0x44, j)
            low = [min(a, b - c) for a, b, c in zip(low, p, (w, w, TALL))]
            high = [max(a, b + c) for a, b, c in zip(high, p, (w, w, TALL))]
        mid = [(a + b) / 2 for a, b in zip(low, high)]
        for o, _, _ in rest:                                       # what nobody needs lies 3 km under the sea
            j = first.get(s[o + 0x7E], use[0][2])
            PUT('<Q', s, o + 0x20, long(kinds[j][0]))
            PUT('<I', s, o + 0x44, j)
            PUT('<f', s, o + 0x60, 1.0)
            PUT('<3f', s, o + 0x38, mid[0], mid[1], -3000.0)
        half = max((b - a) / 2 for a, b in zip(low, high)) + max(FETCH[level] for _, level, _ in use)
        boxes = [v - half for v in mid], [v + half for v in mid], low, high
        for o, v in zip((0x90, 0xA0, 0xB0, 0xC0), boxes):
            PUT('<3f', s, m.root + o, *v)
        put('hash_%016x.zmap' % num, m)
        holds[num] = {j for _, _, j in use}
        lines.append('P %016x ' % num + ' '.join('%.2f' % v for q in boxes for v in q))
    if len(found) != 1301 or len(taken) != 1024:
        raise Trouble('The ground of your game is another one than expected (%s: %d of 1301 pieces, %d of 1024 fields).' % (name, len(found), len(taken)))
    return lines, found, holds


ROWS, WAYS = {'entities': 0xCE501483, 'archetypes': 0x82D6FC83}, 7        # which part of a list holds its rows, and which one says where each row is


def names(block, numbers):
    """the 3D files a block of the game has, out of the numbers of everything in its packs"""
    return {q + e for q, level in pieces(block).values() if level not in ('hd', 'lod') for e in ('', '_children') if long(q + e) in numbers}


def lent(has, n):
    """names for n twins of a block: [(16 squares of 1 km, 4 pieces of 2 km, one of 4 km)]. has: {block that lends: names()}"""
    C, three, four = [], [], []
    for b, q in has.items():
        C += [c for c in cells(b) if c + '_slod2_children' in q and all('%s_%03d_slod_children' % (c, i) in q for i in range(1, 17))]
        three += sorted(v for v, level in pieces(b).values() if level == 'slod3' and v + '_children' in q)
        four += [b + '_slod4'] * (b + '_slod4' in q and b + '_slod4_children' in q)
    if min(len(C) // 16, len(three) // 4, len(four)) < n:
        raise Trouble('The ground of your game is another one than expected (too few pieces for a ground of this size).')
    return [(C[16 * k:16 * k + 16], three[4 * k:4 * k + 4], four[k]) for k in range(n)]


def _filled(m, field, rows):
    """a list with other rows, whole and new"""
    import plants
    kinds_ = [t for t, _, _ in m.blocks]
    if len(set(kinds_)) != len(kinds_) or ROWS[field] not in kinds_ or WAYS not in kinds_:
        raise Trouble('The ground of your game is another one than expected (a list with another form).')
    k, n = kinds_.index(ROWS[field]) + 1, len(rows[0])
    root = bytearray(m.s[m.root:m.root + next(l for _, l, a in m.blocks if a == m.root)])
    PUT('<2H', root, m.fields[m.kind][F[field]] + 8, len(rows), len(rows))
    s = plants._settle(bytes(m.s), m.blocks, {ROWS[field]: b''.join(rows), WAYS: struct.pack('<%dQ' % len(rows), *(k | n * i << 20 for i in range(len(rows)))), m.kind: bytes(root)}, {})
    return Lists(resource(bytes(s), b'', 0, 3))


def twins(a):
    """as block(), for a block that is used n times along each side: 4,096 * n metres wide. What stands for what is laid out anew, so that every list keeps to one place:
    each of the block's 16 squares becomes one of 1,024 * n metres, made of n x n twins of it side by side. borrowed: the names of all twins but the first, see lent()"""
    name, folder, x0, y0, out, n, borrowed = a
    ox, oy = origin(name)
    kinds, all_, wrong = pieces(name), list(_lists(folder)), Trouble('The ground of your game is another one than expected (%s).' % name)
    by, of, types, shape, lines = {}, {}, {}, {}, []               # the list of each size of piece for each square (or for the whole block), a row of the game's own for each size, the rows of the kinds
    for num, m in all_:
        if rows := m.rows('archetypes'):
            for o, f in rows:
                j = U('<I', m.s, o + f[F['name']])[0]
                if j in kinds and kinds[j][1] != 'hd':
                    size = min((abs(q - o) for q, _ in rows if q != o), default=0)
                    if not size:
                        raise wrong
                    types[kinds[j][0]] = num, bytes(m.s[o:o + size]), f
            continue
        if m.fields.get(m.kind, {}).get(F['entities']) is None:
            continue
        count = collections.Counter()
        for o, _ in m.rows('entities'):
            j = U('<I', m.s, o + 0x44)[0]
            if j in kinds:
                level = kinds[j][1]
                x, y = U('<2f', m.s, o + 0x38)
                at = (int((x - ox) // 512), int((y - oy) // 512)) if level in ('hd', 'lod', 'slod') else None
                count[level, at] += 1
                shape.setdefault((num, level, at), bytes(m.s[o:o + 144]))
                if level != 'hd':
                    w = WIDE[level] // 2
                    of[level, int((x - ox) // w), int((y - oy) // w)] = kinds[j][0]
        for (level, at), c in count.items():
            if c > by.get((level, at), (0, 0))[0]:
                by[level, at] = c, num
    have = collections.Counter(q[0] for q in of)
    if have != dict(lod=1024, slod=256, slod2=16, slod3=4, slod4=1) or any(q not in by for q in [(l, (i, j)) for l in ('hd', 'lod', 'slod') for i in range(4) for j in range(4)] + [(l, None) for l in ('slod2', 'slod3', 'slod4')]):
        raise Trouble('The ground of your game is another one than expected (%s: %s).' % (name, dict(have)))
    M = dict(all_)
    true = {long(q): q for v in kinds.values() for q in (v[0], v[0] + '_children')}
    true.update((long(q), q) for q in cells(name) + [name + '_metadata'])
    found, holds, wide = {}, {}, 4 * n                             # wide: so many squares of 1,024 m along a side
    squares, threes = cells(name), sorted(v for (level, _, _), v in of.items() if level == 'slod3')

    def child(level, i, j):
        """the piece of this size at place i, j (counted in its own width from the corner): its name, and which piece of the block it stands for"""
        if level == 'slod4':
            old, k = of['slod4', 0, 0], j * n + i
        elif level == 'slod3':
            old, k = of['slod3', i // n, j // n], j % n * n + i % n
        else:
            per = dict(slod2=1, slod=4, lod=8)[level]              # pieces along a side of 1,024 m
            a, b = i // per, j // per
            old, k = of[level, a // n * per + i % per, b // n * per + j % per], b % n * n + a % n
        if k == 0:
            return old, old
        C, three, four = borrowed[k - 1]
        return four if level == 'slod4' else three[threes.index(old)] if level == 'slod3' else C[squares.index(old[:7])] + old[7:], old

    def put(num, field, rows):
        m = _filled(M[num], field, rows)
        if field == 'archetypes':
            with open(os.path.join(out, true[num] + '.ztyp'), 'wb') as h:
                h.write(m.file())
        return m

    def stand(level, at, todo, up):
        """a list of places. todo: [(place i, j of the piece)] in the order of its rows; up: which row of the coarser list a piece belongs to"""
        num = by[level, at][1]
        old, piece, rows, js = shape[num, level, at], 'lod' if level == 'hd' else level, [], set()
        w = WIDE[piece]
        for i, j in todo:
            r, q = bytearray(old), child(piece, i, j)[0]
            PUT('<Q', r, 8, long('%s %d %d %s' % (level, i, j, name)))      # a number of its own
            PUT('<Q', r, 0x20, long(q))
            PUT('<3f', r, 0x38, x0 + w * i + w / 2, y0 + w * j + w / 2, 0.0)
            PUT('<I', r, 0x44, short(q))
            PUT('<h', r, 0x5C, up(i, j))
            PUT('<2f', r, 0x60, SEEN[level], FINER[level])
            PUT('<I', r, 0x68, dict(hd=0, lod=1, slod=4, slod2=16, slod3=4, slod4=4)[level])
            rows.append(bytes(r))
            js.add(short(q))
        m = put(num, 'entities', rows)
        low, high = [min(q[k] for q in todo) * w + (x0, y0)[k] for k in (0, 1)] + [-TALL], [(max(q[k] for q in todo) + 1) * w + (x0, y0)[k] for k in (0, 1)] + [TALL]
        mid = [(p + q) / 2 for p, q in zip(low, high)]
        half = max((q - p) / 2 for p, q in zip(low, high)) + FETCH[level]
        boxes = [v - half for v in mid], [v + half for v in mid], low, high
        for o, v in zip((0x90, 0xA0, 0xB0, 0xC0), boxes):
            PUT('<3f', m.s, m.root + o, *v)
        with open(os.path.join(out, 'hash_%016x.zmap' % num), 'wb') as h:
            h.write(m.file())
        holds[num] = js
        lines.append('P %016x ' % num + ' '.join('%.2f' % v for q in boxes for v in q))
    square = [(i, j) for j in range(wide) for i in range(wide)]
    stand('slod4', None, [(i, j) for j in range(n) for i in range(n)], lambda i, j: -1)
    stand('slod3', None, [(i, j) for j in range(2 * n) for i in range(2 * n)], lambda i, j: j // 2 * n + i // 2)
    stand('slod2', None, square, lambda i, j: j // 2 * 2 * n + i // 2)
    for A in range(4):
        for B in range(4):                                         # one of the game's squares: n x n twins of it
            T = [(n * A + p, n * B + q) for q in range(n) for p in range(n)]
            small, big = [(8 * i + p, 8 * j + q) for i, j in T for q in range(8) for p in range(8)], [(4 * i + p, 4 * j + q) for i, j in T for q in range(4) for p in range(4)]
            row = {q: k for k, q in enumerate(big)}
            line = {q: k for k, q in enumerate(small)}
            stand('slod', (A, B), big, lambda i, j: j // 4 * wide + i // 4)
            stand('lod', (A, B), small, lambda i, j: row[i // 2, j // 2])
            stand('hd', (A, B), small, lambda i, j: line[i, j])
    lines += ['m %016x' % num for num, m in all_ if num not in holds and m.fields.get(m.kind, {}).get(F['entities']) is not None]      # these lists stay out
    # which pieces there are: the lists of kinds with the twins' rows, and in which file each lies: together with the others of the coarser piece they belong to
    fresh, up = collections.defaultdict(list), dict(lod='slod', slod='slod2', slod2='slod3', slod3='slod4')
    for level, w in WIDE.items():
        per = BLOCK * n // w
        for j in range(per):
            for i in range(per):
                q, old = child(level, i, j)
                num, r, f = types[old]
                r = bytearray(r)
                file = child(up[level], i * w // WIDE[up[level]], j * w // WIDE[up[level]])[0] + '_children' if level != 'slod4' else q
                was, book = U('<Q', r, 0x18)[0], long(file) if level != 'slod4' else 0
                if (was == 0) != (level == 'slod4') or U('<Q', r, 8)[0] != long(old) or U('<I', r, f[F['name']])[0] != short(old):
                    raise wrong
                PUT('<Q', r, 8, long(q))
                if book:
                    if U('<Q', r, 0x10)[0] == was:
                        PUT('<Q', r, 0x10, book)
                    PUT('<Q', r, 0x18, book)
                else:
                    PUT('<Q', r, 0x20, long(q))
                for o in range(0x70, len(r) - 3, 4):               # its short number stands there several times
                    if U('<I', r, o)[0] == short(old):
                        PUT('<I', r, o, short(q))
                half = w / 2
                PUT('<3f', r, f[F['bbMin']], -half, -half, -TALL)
                PUT('<3f', r, f[F['bbMax']], half, half, TALL)
                PUT('<3f', r, f[F['bsCentre']], 0.0, 0.0, 0.0)
                PUT('<f', r, f[F['bsRadius']], math.hypot(half, half, TALL) + .01)
                PUT('<f', r, f[F['lodDist']], SEEN[level])
                fresh[num].append(bytes(r))
                found[short(q)] = q, level, file, not book, x0 + w * i, y0 + w * j
    for num, rows in fresh.items():
        put(num, 'archetypes', rows)
    if len(found) != 1301 * n * n:
        raise wrong
    return lines, found, holds


def _files(a):
    """makes flat pieces: every file once"""
    import pieces as P
    import small
    moulds, out, files, little = a
    m = P.Maker(moulds, FLAT)
    for name, lone, inside in files:
        with open(os.path.join(out, name), 'wb') as h:
            h.write(m.file([(n, m.body(n, LEVELS[level], x, y, WIDE[LEVELS[level]], WIDE[LEVELS[level]])) for n, level, x, y in inside], lone))
        if little:                                                 # at once, so that the large files never lie on the disk together
            small.shrink(os.path.join(out, name))
    return len(files)


def workers():
    return max(1, min(10, os.cpu_count() or 4))


def make(meta, solids, moulds, out, size='16', has=None, little=False):
    """size: which of SIZES. has: for a size with twins {block that lends: names()}. little: the files take less room (small.py). meta: {block: the folder with its unpacked lists}; solids: {block: (numbers of its solid ground by cell, numbers of other solids)}; out: the folder for the files.
    Gives back the settings lines and the plan of the ground for the builder"""
    os.makedirs(out, exist_ok=True)
    if size != '16':
        return _bigger(meta, solids, moulds, out, size, has, little)
    with ProcessPoolExecutor(workers(), initializer=beside) as ex:
        made = list(ex.map(block, [(b, meta[b], *corner(k), out) for k, b in enumerate(BLOCKS)]))
    lines, files, stands, squares, away = [], {}, collections.defaultdict(set), [], []
    for k, (l, found, holds) in enumerate(made):
        lines += l
        mine = collections.defaultdict(list)
        for n, level, file, lone, x, y in found.values():
            mine[file, lone].append((n, LEVELS.index(level), x, y))
        for (file, lone), inside in mine.items():
            if file in files:
                raise Trouble('Two blocks of your game share a file of ground.')
            files[file] = '%s.%s' % (file, 'zdr' if lone else 'zdd'), lone, k, sorted(inside, key=lambda p: p[0])
        for num, js in holds.items():
            for j in js:
                stands[found[j][2]].add(num)
        free, more = solids[BLOCKS[k]]
        free = sorted(free)
        x0, y0 = corner(k)
        need = [(x0 + SOLID * i, y0 + SOLID * j) for j in range(BLOCK // SOLID) for i in range(BLOCK // SOLID)]
        if len(free) < len(need):
            raise Trouble('The solid ground of your game is another one than expected (%s).' % BLOCKS[k])
        squares += [(n, x, y, k) for n, (x, y) in zip(free, need)]
        away += free[len(need):] + sorted(more)
    return _rest(lines, files, stands, squares, away, meta, solids, moulds, out, AREA, [(*corner(k), BLOCK, BLOCK) for k in range(len(BLOCKS))], little)


def _bigger(meta, solids, moulds, out, size, has, little):
    """as make(), for more ground than the usual one"""
    x0, y0, east, north, n, B = SIZES[size]
    t = n * n - 1                                                  # twins of each block
    borrowed = lent(has, t * len(B)) if t else []
    with ProcessPoolExecutor(workers(), initializer=beside) as ex:
        made = list(ex.map(twins, [(b, meta[b], x0 + BLOCK * n * (k % east), y0 + BLOCK * n * (k // east), out, n, borrowed[t * k:t * k + t]) for k, b in enumerate(B)]))
    lines, files, stands, across = [], {}, collections.defaultdict(set), east * n
    for l, found, holds in made:
        lines += l
        mine = collections.defaultdict(list)
        for q, level, file, lone, x, y in found.values():
            mine[file, lone].append((q, LEVELS.index(level), x, y))
        for (file, lone), inside in mine.items():
            unit = {(y - y0) // BLOCK * across + (x - x0) // BLOCK for _, _, x, y in inside}      # the builder works on squares of 4 km
            if file in files or len(unit) != 1:
                raise Trouble('Two blocks of your game share a file of ground.')
            files[file] = '%s.%s' % (file, 'zdr' if lone else 'zdd'), lone, unit.pop(), sorted(inside, key=lambda p: p[0])
        for num, js in holds.items():
            for j in js:
                stands[found[j][2]].add(num)
    free, away = sorted(q for b in B for q in solids[b][0]), sorted(q for b in B for q in solids[b][1])
    need = [(x0 + SOLID * i, y0 + SOLID * j) for j in range(north * n * BLOCK // SOLID) for i in range(across * BLOCK // SOLID)]
    if len(free) < len(need):
        raise Trouble('The solid ground of your game is another one than expected.')
    squares = [(q, x, y, (y - y0) // BLOCK * across + (x - x0) // BLOCK) for q, (x, y) in zip(free, need)]
    return _rest(lines, files, stands, squares, free[len(need):] + away, meta, solids, moulds, out, area(size), [(x0 + BLOCK * i, y0 + BLOCK * j, BLOCK, BLOCK) for j in range(north * n) for i in range(across)], little)


def _rest(lines, files, stands, squares, away, meta, solids, moulds, out, where, blocks, little):
    """what is the same for every ground: the other lines, and all the files"""
    lines += ['m %016x' % n for n, m in _lists(meta[ROADS]) if m.fields.get(m.kind, {}).get(F['entities']) is not None]
    away += sorted(solids[ROADS][0]) + sorted(solids[ROADS][1])
    lines += ['V %016x' % n for n in sorted(map(long, files))]
    lines += ['Q %016x 31000.00 31000.00 -1500.00 31256.00 31256.00 -1400.00' % q[0] for q in squares]      # no solid ground yet: the game only learns the numbers, their boxes wait in a far corner
    lines += ['b %016x' % n for n in away]
    todo = [(f, lone, inside) for f, lone, _, inside in files.values()]
    n = workers()
    with ProcessPoolExecutor(n, initializer=beside) as ex:
        list(ex.map(_files, [(moulds, out, todo[i::4 * n], little) for i in range(4 * n)]))
    plan = dict(area=where, flat=FLAT, blocks=blocks,
                files=[(f, lone, k, inside, ['%016x' % v for v in sorted(stands[n])]) for n, (f, lone, k, inside) in sorted(files.items())], solids=[('%016x' % n, x, y, k) for n, x, y, k in squares])
    return lines, plan


def far(plan):
    """the editor's list of the ground's pieces: file, short number of the file, short number of the piece, middle, half its size"""
    rows = []
    for f, _, _, inside, _ in plan['files']:
        n = number(f)
        for name, level, x, y in inside:
            w = WIDE[LEVELS[level]] / 2
            rows.append((w, x + w, y + w, struct.pack('<QII4f', n, short(f.rsplit('.', 1)[0]), short(name), x + w, y + w, 0.0, w)))
    return b''.join(r[3] for r in sorted(rows))
