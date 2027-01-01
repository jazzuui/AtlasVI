"""map_swap.py <world that is running> <world to come> <out folder>: another map while the game runs, for two maps made from the same ground.

Only what differs is exchanged, the way live_build.py does it: <out>\\stream gets the files the running game has to take over, <out>\\lines.txt says what they are. Nothing is written into either world.
Border, names, fog, scripts and the player's place are the editor's own. So the lines G, Z and E of heights.txt may differ; the line K may not: what stands outside of it was left out for good when the game started.
One line of plain words is printed. Exit code 0: good ("Nothing differs": no out\\stream); 2: these two maps need the game to start anew, the line says why; 1: a fault."""
import json
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import coast
import place
from live_build import numbers, read

SETTINGS = [os.path.join(c, 'data', 'levels', 'americas', 'water', f) for c in ('common', 'commoncrc') for f in ('watersystemheightmap.meta', 'waterfogatlas_gridinfo.meta', 'waterfogatlas_gridinfo2.meta', 'shore_wave_placement_set1.meta')]
MOST = 6000                                                        # files a running game can take in one go


class Anew(Exception):
    """the game has to start anew; the words say why"""


def files(world):
    """{name: (size and time, path)} of the loose files; two names of one file have the same size and time"""
    return {e.name: ((e.stat().st_size, e.stat().st_mtime_ns), e.path) for e in os.scandir(os.path.join(world, 'stream')) if e.name.rsplit('.', 1)[-1] in place.KINDS}


def _rest(settings):
    """the settings lines that must be the same; "# R" is a square of the old sea that has a picture of ours now"""
    return sorted(q[2:] if q[:4] == '# R ' else q for q in settings if q[:2] not in ('P ', 'Q ', 'G ', 'Z ', 'E '))


def empty_sea(world, names):
    """the new map's sea for the squares only the old one has a picture for: its colour depends on how far the next shore is"""
    moulds, built = os.path.join(world, 'ground'), os.path.join(world, 'built')
    with open(os.path.join(moulds, 'ground.json')) as h:
        area = json.load(h)['area']
    plan, add = read(built, area)[:2] if os.path.exists(os.path.join(built, 'plan.json')) else ({}, {})
    sea = plan.get('sea') or {}
    s, F, out = coast.Sea(list(add), b''.join(add.values()), bool(sea.get('calm_coast', True)), sea.get('zones', []), coast.lakes(sea)), coast.Files(moulds), {}
    try:
        for f in names:
            kind, n = f[:-4].rsplit('-', 1)
            n = int(n)
            out[f] = F.make('fog', s.colour([n])[n]) if kind == 'waterfogatlas' else F.make('deep', [s.deep([n])[n][0]]) if kind == 'watersystemheightmap' else F.make('beach', [coast.EMPTY])
    finally:
        s.close()
    return out


def swap(old, new, out):
    ground = [place.content(os.path.join(w, 'ground.txt')) for w in (old, new)]
    if ground[0] is None or ground[0] != ground[1]:
        raise Anew('These two maps have different ground')
    if any(place.content(os.path.join(old, f)) != place.content(os.path.join(new, f)) for f in SETTINGS):
        raise Anew('The sea of these two maps is laid out differently')
    A, B = (place.lines(os.path.join(w, 'heights.txt')) for w in (old, new))
    a, b = ({place.key(q): q for q in L if q[:2] in ('P ', 'Q ')} for L in (A, B))
    if set(a) != set(b) or _rest(A) != _rest(B):
        raise Anew('These two maps are made of different pieces')
    FA, FB = files(old), files(new)
    look = [f for f in FB if f not in FA or FA[f][0] != FB[f][0]]
    H = place.contents(w[f][1] for f in look for w in (FA, FB) if f in w)
    take = sorted(f for f in look if f not in FA or H[FA[f][1]] != H[FB[f][1]])
    gone, boxes = sorted(set(FA) - set(FB)), [b[k] for k in sorted(b) if a[k] != b[k]]
    if any(not coast.SMALL.fullmatch(f) and not f.endswith('.zbn') for f in gone):
        raise Anew('The new map lacks pieces the old one has')
    solid = {'hash_%s.zbn' % q.split()[1] for q in boxes if q[0] == 'Q'}
    take += sorted(f for f in solid if f in FB and f not in take)  # solid ground that only moves
    waves = place.content(os.path.join(old, 'waves.bin')) != place.content(os.path.join(new, 'waves.bin'))
    if not (take or gone or boxes or waves):
        return 0
    stream, lines, holders = os.path.join(out, 'stream'), [], set()
    os.makedirs(stream)
    S = place.known_lists(old)
    for k, v in place.known_lists(new).items():
        S[k] = sorted(set(S.get(k, ())) | set(v))

    def one(f):
        kind, n, s = numbers(f)
        lines.append('N %02X %016x %08x %s' % (kind, n, s, f))
        holders.update(S.get('%016x' % n, ()))
    for f in take:
        place.second_name(FB[f][1], os.path.join(stream, f))
        one(f)
    for f, data in empty_sea(new, [f for f in gone if coast.SMALL.fullmatch(f)]).items():
        with open(os.path.join(stream, f), 'wb') as h:
            h.write(data)
        one(f)
    for f in gone:                                                 # solid ground only the old map has: the same file, but where its line in the new map says, which is a far corner
        if f in solid:
            place.second_name(FA[f][1], os.path.join(stream, f))
            one(f)
    if len(lines) > MOST:
        raise Anew('Too much differs (%d files)' % len(lines))
    have = {q.split()[2] for q in lines}
    if any(q.split()[1] not in have for q in boxes):
        raise Anew('A piece of solid ground has no file')
    if waves:
        place.second_name(os.path.join(new, 'waves.bin'), os.path.join(stream, 'waves.bin'))
        lines.append('L waves.bin')
    n = len(take) + len(gone)
    lines += ['S %s %08x' % (k, numbers('hash_%s.zmap' % k)[2]) for k in sorted(holders)] + boxes
    place.write(os.path.join(out, 'lines.txt'), '\n'.join(lines) + '\n')
    return n


def main(a):
    if len(a) != 3:
        print(__doc__)
        return 1
    t, (old, new, out) = time.time(), map(os.path.abspath, a)
    for w in (old, new):
        if not os.path.exists(os.path.join(w, 'heights.txt')):
            print('There is no world in ' + w)
            return 1
    try:
        n = swap(old, new, out)
    except Anew as e:
        print('%s: the game has to start anew' % e)
        return 2
    print('%d files differ, %.0f seconds' % (n, time.time() - t) if n else 'Nothing differs')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
