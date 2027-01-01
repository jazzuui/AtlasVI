"""tall.py: land higher than a map's lists allow for.

Every piece of ground has a box in the game's lists. They reach 512 m up (ground.py), and what is higher the game may leave out: it does not see that the piece is in the picture.
A build notes how high its pieces are where they are higher than that (<world>\\ground\\tall.json). Before the map starts the next time, the lists get boxes that fit: only these pieces, and only the lists that hold them. All others stay as they are.
When the land is lower again, the pieces get their old boxes back."""
import json
import math
import os

import place
from formats import F, PUT, Lists, U, number, short
from ground import FETCH, LEVELS, SEEN, TALL, WIDE

USUAL = 505.0                                                      # as high as the boxes of a new map are good for
HIGHEST = 4500.0                                                   # as high as land may be at all. The editor has the same number (editor.inl, kLandTop)
ROOM = 150.0                                                       # so much land may still be added or taken away while the game runs
SKY = 7990.0                                                       # no box goes beyond the end of the game's world. By itself that ends at 2,700 m; the editor sets it to 8,000 m when the game starts (limits.inl, world_top)


def boxes(lines):
    """{short number of a piece: (low, high)} out of the lines of a build (T <number> <low> <high>)"""
    return {q.split()[1]: [float(v) for v in q.split()[2:4]] for q in lines}


def note(world, T):
    """what the lists have to hold from the next start on"""
    p = os.path.join(world, 'ground', 'tall.json')
    if T or os.path.exists(p):
        place.write(p, json.dumps(T, sort_keys=True))


def _read(p):
    try:
        with open(p, encoding='utf-8') as h:
            return {k: (float(v[0]), float(v[1])) for k, v in json.load(h).items()}
    except FileNotFoundError:
        return {}


def _put(p, m):
    """a list may be shared with other maps: never written into, a new file gets its name"""
    b = m.file()
    with open(p + '.new', 'wb') as h:
        h.write(b)
    os.replace(p + '.new', p)


def ready(world):
    """brings the lists of a map that does not run to the height of its land. Gives back how many files are new"""
    want_, have_ = (os.path.join(world, 'ground', n) for n in ('tall.json', 'tall-done.json'))
    want, have = _read(want_), _read(have_)
    if want == have:
        return 0
    with open(os.path.join(world, 'ground', 'ground.json')) as h:
        G = json.load(h)
    stream = os.path.join(world, 'stream')
    level, holders = {}, set()                                     # {short number: which size of piece}, and the lists that hold one of those that differ
    differ = {int(k, 16) for k in set(want) | set(have) if want.get(k) != have.get(k)}
    for _, _, _, inside, stands in G['files']:
        for n, l, _, _ in inside:
            j = short(n)
            level[j] = LEVELS[l]
            if j in differ:
                holders.update(stands)

    def box(j):
        w = want.get('%08x' % j)
        return (-TALL, TALL) if w is None else (max(-TALL, w[0] - ROOM), min(SKY, w[1] + ROOM))
    new = 0
    for f in sorted(os.listdir(stream)):                           # the lists of models
        if not f.endswith('.ztyp'):
            continue
        p = os.path.join(stream, f)
        with open(p, 'rb') as h:
            raw = h.read()
        try:
            m = Lists(raw)
        except (ValueError, KeyError):
            continue
        hit = False
        for o, f_ in m.rows('archetypes'):
            j = U('<I', m.s, o + f_[F['name']])[0]
            if j not in differ:
                continue
            w, (low, high) = WIDE[level[j]] / 2, box(j)
            PUT('<3f', m.s, o + f_[F['bbMin']], -w, -w, low)
            PUT('<3f', m.s, o + f_[F['bbMax']], w, w, high)
            PUT('<3f', m.s, o + f_[F['bsCentre']], 0.0, 0.0, (low + high) / 2)
            PUT('<f', m.s, o + f_[F['bsRadius']], math.hypot(w, w, (high - low) / 2) + .01)
            hit = True
        if hit:
            _put(p, m)
            new += 1
    lines = {}
    for n in sorted(holders):                                      # the lists that say what stands where
        p = os.path.join(stream, 'hash_%s.zmap' % n)
        with open(p, 'rb') as h:
            m = Lists(h.read())
        low, high, far = [9e9] * 3, [-9e9] * 3, 0.0
        for o, _ in m.rows('entities'):
            j, at = U('<I', m.s, o + 0x44)[0], U('<3f', m.s, o + 0x38)
            if j not in level or at[2] < -2000:                    # what nobody needs lies 3 km under the sea
                continue
            w, (a, b) = WIDE[level[j]] / 2, box(j)
            low = [min(v, q) for v, q in zip(low, (at[0] - w, at[1] - w, a))]
            high = [max(v, q) for v, q in zip(high, (at[0] + w, at[1] + w, b))]
            seen = U('<f', m.s, o + 0x60)[0]
            far = max(far, max(FETCH[k] for k, v in SEEN.items() if abs(v - seen) < .5))
        mid = [(a + b) / 2 for a, b in zip(low, high)]
        half = max((b - a) / 2 for a, b in zip(low, high)) + far
        q = [v - half for v in mid], [v + half for v in mid], low, high
        for o, v in zip((0x90, 0xA0, 0xB0, 0xC0), q):
            PUT('<3f', m.s, m.root + o, *v)
        _put(p, m)
        new += 1
        lines['P', n] = 'P %s ' % n + ' '.join('%.2f' % v for e in q for v in e)
    p = os.path.join(world, 'heights.txt')
    old = place.lines(p)
    L = [lines.get(place.key(q), q) if q[:2] == 'P ' else q for q in old]
    if L != old:
        place.write(p, '\n'.join(L) + '\n')
    place.write(have_, json.dumps({k: list(v) for k, v in want.items()}, sort_keys=True))
    return new


__all__ = 'HIGHEST', 'USUAL', 'boxes', 'note', 'number', 'ready'
