"""ground.py: a flat sea bed the size of 4 x 3 blocks of 4 km that the editor can raise, made of the game's own lists of its ground.

Twelve blocks of the game's ground (2,048 m each) are laid out at twice their size. Everything inside a block keeps its number and its family (which piece stands for which four finer ones); only place, size and content are ours.
Pieces of one block: 1,024 of 128 m (a point every 2 m), 256 of 256 m, 16 of 1,024 m, 4 of 2,048 m and one of 4,096 m. All hang at sea level and have roomy boxes, so land may rise 505 m without a list being changed.
The game's finest pieces keep their places in the lists, as the game wants it, but wear the 128 m piece they lie on."""
import collections
import json
import math
import os
import struct
from concurrent.futures import ProcessPoolExecutor

from formats import F, PUT, Lists, Trouble, U, contents, long, number, resource, short

TERRAIN = 'levels/americas/map/terrain/'
BLOCKS = ('n05_e01_n08_e04', 'n05_w17_n08_w20', 'n13_w09_n16_w12', 's01_w09_s04_w12',           # south row, from the west; all complete, and nothing but ground in their lists
          's01_w13_s04_w16', 's05_w09_s08_w12', 's09_w01_s12_w04', 's09_w05_s12_w08',
          's09_w09_s12_w12', 's13_w05_s16_w08', 's13_w09_s16_w12', 's05_w01_s08_w04')
ROADS = 'n13_w05_n16_w08'                                          # the editor's road pieces belong to this block: it is loaded too, but nothing of it is placed
EAST, NORTH, BLOCK = 4, 3, 4096
X0, Y0 = -6144, -5120                                              # the south-west corner of the ground, in the world's metres
AREA = X0, Y0, EAST * BLOCK, NORTH * BLOCK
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


def _files(a):
    """makes flat pieces: every file once"""
    import pieces as P
    moulds, out, files = a
    m = P.Maker(moulds, FLAT)
    for name, lone, inside in files:
        with open(os.path.join(out, name), 'wb') as h:
            h.write(m.file([(n, m.body(n, LEVELS[level], x, y, WIDE[LEVELS[level]], WIDE[LEVELS[level]])) for n, level, x, y in inside], lone))
    return len(files)


def workers():
    return max(1, min(10, os.cpu_count() or 4))


def make(meta, solids, moulds, out):
    """meta: {block: the folder with its unpacked lists}; solids: {block: (numbers of its solid ground by cell, numbers of other solids)}; out: the folder for the files.
    Gives back the settings lines and the plan of the ground for the builder"""
    os.makedirs(out, exist_ok=True)
    with ProcessPoolExecutor(workers()) as ex:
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
    lines += ['m %016x' % n for n, m in _lists(meta[ROADS]) if m.fields.get(m.kind, {}).get(F['entities']) is not None]
    away += sorted(solids[ROADS][0]) + sorted(solids[ROADS][1])
    lines += ['V %016x' % n for n in sorted(map(long, files))]
    lines += ['Q %016x 31000.00 31000.00 -1500.00 31256.00 31256.00 -1400.00' % q[0] for q in squares]      # no solid ground yet: the game only learns the numbers, their boxes wait in a far corner
    lines += ['b %016x' % n for n in away]
    todo = [(f, lone, inside) for f, lone, _, inside in files.values()]
    n = workers()
    with ProcessPoolExecutor(n) as ex:
        list(ex.map(_files, [(moulds, out, todo[i::4 * n]) for i in range(4 * n)]))
    plan = dict(area=AREA, flat=FLAT, blocks=[(*corner(k), BLOCK, BLOCK) for k in range(len(BLOCKS))],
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
