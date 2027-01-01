"""live_build.py <plan folder> <world> <out folder>: what the Build button of AtlasVI starts. Turns the editor's strokes into real ground, sea and map, and puts it into the world.

The plan: plan.json, terrain.bin (metres to add) and paint.bin, in fields of 64 m. The out folder (a new one each time) gets what a running game has to take over:
  stream\\    every file that differs from what lay in the world before, also originals that come back; no such folder: everything was built already
  lines.txt  for AtlasVI Loader: N a file, S a list that holds one of its pieces, Q new boxes of solid ground, L the list of the beach waves
  build.log  what was done and how long it took
One line of plain words for each step is printed. Exit code 0: good; 1: nothing was built, the last line says why."""
import ctypes
import json
import os
import shutil
import sys
import time
import traceback
from concurrent.futures import ProcessPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import coast
import mapart
import place
import plants
import rock
import sharp
import tall
from formats import Trouble, U, beside, number, short
from ground import LEVELS, SOLID, WIDE
from pieces import Maker, fast

FIELD, BYTES = 64, 16384                                           # a field of the plan: 64 x 64 points
PAINTS = ['golden sand', 'mossy sand', 'fresh grass', 'jungle leaves']
EDGE = 64                                                          # so far round its block a piece may look
MOST = 59000                                                       # loose files a map can bring: the game counts to 65,535, and about 5,700 of them are its own. A little room is left


def say(*a):
    print(*a, flush=True)


def _fields(folder, part, name, kind):
    """{field: its bytes} of the terrain or the paint, without the empty fields, and how many points are changed"""
    F = [tuple(f) for f in part.get('fields', [])]
    if not F:
        return {}, 0
    with open(os.path.join(folder, part.get('file', name)), 'rb') as h:
        b = h.read()
    if len(b) != BYTES * len(F) or len(set(F)) != len(F):
        raise ValueError('%s does not fit to its plan' % name)
    n = mapart.whole([0] * len(F))
    fast().count_points(len(F), b, kind, n)
    return {f: b[BYTES * k:BYTES * (k + 1)] for k, f in enumerate(F) if n[k]}, sum(n)


def read(folder, area):
    with open(os.path.join(folder, 'plan.json'), encoding='utf-8') as h:
        plan = json.load(h)
    if plan.get('format') != 'island-edit' or plan.get('version') != 1:
        raise ValueError('this plan is of another kind')
    paint = plan.get('paint') or {}
    if paint.get('fields') and paint.get('kinds', PAINTS) != PAINTS:
        raise ValueError('this plan has paints I do not know')
    (add, moved), (paint, painted) = _fields(folder, plan.get('terrain') or {}, 'terrain.bin', 0), _fields(folder, paint, 'paint.bin', 1)
    x, y, w, h = area
    if any(not (x <= FIELD * i < x + w and y <= FIELD * j < y + h) for D in (add, paint) for i, j in D):
        raise ValueError('a part of your land lies outside of the map')
    return plan, add, paint, moved, painted


def _mouths(plan):
    """the mouths of the plan's tunnels, [x, y, nx, ny, half, z] each (the editor writes them; none when the map has no tunnel). One that is not six numbers stops the build: a closed mouth stops a car"""
    M = plan.get('mouths') or []
    if any(not isinstance(m, list) or len(m) != 6 or any(not isinstance(v, (int, float)) for v in m) for m in M):
        raise ValueError('the mouths of the tunnels in this plan are of another kind')
    return [[float(v) for v in m] for m in M]


def block(a):
    """all changed files of one block of 4 km: its pieces and its solid ground"""
    (x, y, w, h), flat, files, solids, add, paint, moulds, out, mouths, stone = a
    x0, y0, w, h, d = x - EDGE, y - EDGE, w + 2 * EDGE + 1, h + 2 * EDGE + 1, fast()
    d.set_mouths((ctypes.c_double * (6 * len(mouths) or 1))(*[v for m in mouths for v in m]), len(mouths))      # the mouths of tunnels: the solid ground stays open there (mouths.hpp)
    H, W = (ctypes.c_float * (w * h))(), (ctypes.c_uint8 * (4 * w * h))()
    top = d.part_land(H, W, w, h, x0, y0, flat, len(add), mapart.whole([v for f in add for v in f]), b''.join(add.values()), len(paint), mapart.whole([v for f in paint for v in f]), b''.join(paint.values()))
    if top > tall.HIGHEST + .5:
        raise ValueError('your land is %s m high at one place. More than %s m does not work' % (format(top, ',.0f'), format(tall.HIGHEST, ',.0f')))
    land, m = (ctypes.addressof(H), ctypes.addressof(W), w, h, x0, y0), Maker(moulds, flat)
    if stone:
        m.rock = rock.Rock(stone, m, H, w, h, x0, y0)
    lines = []
    for name, lone, inside in files:
        made = [(n, m.body(n, LEVELS[k], px, py, WIDE[LEVELS[k]], WIDE[LEVELS[k]], land if changed else None)) for n, k, px, py, changed in inside]
        for n, (s, _) in made:                                     # its box: from 0x30 on the lowest corner, from 0x40 on the highest one
            if U('<f', s, 0x48)[0] > tall.USUAL:
                lines.append('T %08x %.1f %.1f' % (short(n), U('<f', s, 0x38)[0], U('<f', s, 0x48)[0]))
        with open(os.path.join(out, 'stream', name), 'wb') as q:
            q.write(m.file(made, lone))
    if solids:
        if stone:
            m.rock.under(W, solids)                                # rock is rock under one's feet too
        t = os.path.join(out, 'boxes %d %d.txt' % (x, y))
        k = d.solids(H, W, w, h, x0, y0, '\n'.join('%d %d %s' % (px, py, n) for n, px, py in solids).encode(), os.path.join(moulds, 'solid.bin'), os.path.join(out, 'stream'), t)
        if k != len(solids):
            raise ValueError('the solid ground could not be made (%d of %d)' % (k, len(solids)))
        for q in place.lines(t):
            n, *v = q.split()
            v = [float(e) for e in v]
            lines.append('Q %s ' % n + ' '.join('%.2f' % e for e in [e - .06 for e in v[:3]] + [e + .06 for e in v[3:]]))
        os.remove(t)
    return lines


def build(folder, world, out, log):
    """makes all files of a plan in <out>; gives back {number of a changed file: the lists that hold its pieces}"""
    moulds = os.path.join(world, 'ground')
    with open(os.path.join(moulds, 'ground.json')) as h:
        G = json.load(h)
    for d in ('stream', 'built'):
        os.makedirs(os.path.join(out, d))
    for f in place.PLAN:                                           # a copy first: the editor may save again meanwhile
        if os.path.exists(os.path.join(folder, f)):
            shutil.copyfile(os.path.join(folder, f), os.path.join(out, 'built', f))
    plan, add, paint, moved, painted = read(os.path.join(out, 'built'), G['area'])
    say('Read %d moved points and %d painted ones' % (moved, painted))
    mouths, stone = _mouths(plan), rock.read(os.path.join(out, 'built'), plan)
    if stone and not rock.is_ready(world):
        say('The rock is saved, but not shown: this map is not ready for it yet')
        stone = None
    fields = set(add) | set(paint) | set(stone[2] if stone else ())

    def touched(x, y, w, more):
        """does a stroke reach into this square, or `more` metres beside it?"""
        return any((i, j) in fields for i in range((x - more) // FIELD, (x + w + more) // FIELD + 1) for j in range((y - more) // FIELD, (y + w + more) // FIELD + 1))
    files, solids, lists, near = [[] for _ in G['blocks']], [[] for _ in G['blocks']], {}, 0
    for name, lone, k, inside, stands in G['files']:
        q = []
        for n, level, x, y in inside:
            w = WIDE[LEVELS[level]]
            q.append((n, level, x, y, bool(fields) and touched(x, y, w, w // (64 if level < 2 else 128))))
        if any(e[4] for e in q):
            files[k].append((name, lone, q))
            lists['%016x' % number(name)] = stands
            near += sum(e[4] for e in q if e[1] == 0)
    for n, x, y, k in G['solids']:
        if fields and touched(x, y, SOLID, 2):
            solids[k].append((n, x, y))
    stream = os.path.join(world, 'stream')
    there = set(os.listdir(stream))
    total = len(there) + sum('hash_%s.zbn' % n not in there for q in solids for n, _, _ in q)
    if total > MOST:
        raise ValueError('this map would get %d files, and the game takes %d at most. Please take away some land' % (total, MOST))
    A = []
    for k, (x, y, w, h) in enumerate(G['blocks']):
        if files[k] or solids[k]:
            def mine(D):
                return {f: v for f, v in D.items() if x - 128 <= FIELD * f[0] < x + w + 128 and y - 128 <= FIELD * f[1] < y + h + 128}
            A.append(((x, y, w, h), G['flat'], files[k], solids[k], mine(add), mine(paint), moulds, out, mouths, stone and (*stone[:2], mine(stone[2]))))
    stream_out = os.path.join(out, 'stream')
    M = mapart.jobs(add, paint, plan, stream_out, G['flat'], moulds, stream)
    had = {number(f) for f in place.lines(os.path.join(world, 'before-edits', 'new-files.txt')) if f.endswith('.zmap')}
    green, planted = [], 0
    if (plan.get('plants') or {}).get('kinds') and not plants.is_ready(world):
        say('The plants are saved, but not planted: this map is not ready for them yet')
    else:
        green, planted = plants.build(plan, os.path.join(out, 'built'), G['area'], moulds, had, out)
    if planted:
        say('Planting %d plants' % planted)
    if plan.get('skins'):
        import arches
        many = arches.painted(os.path.join(out, 'built'), plan, stream_out, moulds)
        if many:
            say('Painting %d arch%s' % (many, '' if many == 1 else 'es'))
    if A:
        say('Shaping %d pieces of ground and %d views from afar' % (near, sum(map(len, files))))
        say('Making the ground solid (%d squares)' % sum(map(len, solids)))
    if M:
        say('Drawing your islands on the map')
    t = time.time()
    with ProcessPoolExecutor(max(1, min(12, os.cpu_count() or 4, len(A) + len(M) + 1)), initializer=beside) as ex:
        sea = ex.submit(coast.paint, plan, add, world, out, moulds)
        land, squares = [ex.submit(block, a) for a in A], [ex.submit(mapart.square, a) for a in M]
        lines = [q for r in land for q in r.result()]
        high, lines = tall.boxes(q for q in lines if q[:2] == 'T '), [q for q in lines if q[:2] != 'T ']
        drawn = sum(len(r.result()) for r in squares)
        if sea.result():
            say('The sea has its shallows, calm water and waves')
    log.write('%d files of ground, %d solid squares, %d files of the map, %d of the sea, %.1f s\n' % (sum(map(len, files)), len(lines), drawn, sea.result(), time.time() - t))
    place.write(os.path.join(out, 'lines.txt'), ''.join(q + '\n' for q in lines + green))
    return lists, high


def numbers(f):
    """kind, number and short number of a loose file, as the game works them out of its name"""
    return place.KINDS[f.rsplit('.', 1)[1]], number(f), short(f.rsplit('.', 1)[0])


def take_over(world, out, all_, lists, log):
    """puts the new files into the world and leaves what a running game needs in <out>. Gives back how many files changed"""
    stream, keep, water = (os.path.join(world, n) for n in ('stream', 'before-edits', 'waves.bin'))
    F = sorted({f for d in (os.path.join(all_, 'stream'), keep) if os.path.isdir(d) for f in os.listdir(d) if f.rsplit('.', 1)[-1] in place.KINDS})

    def now():
        return place.contents(os.path.join(stream, f) for f in F), place.content(water)
    had, waves = now()
    keys = {place.key(q) for d in (all_, keep) for q in place.lines(os.path.join(d, 'lines.txt'))}
    before = place.boxes(world, keys)
    place.place(all_, world, False)                                # a look first: what does not fit is found before anything is touched
    say('Putting it into the map')
    try:
        place.place(all_, world, True)
    except OSError:                                                # somebody had a file open for a moment: every step may be done twice
        time.sleep(1)
        place.place(all_, world, True)
    have, rolled = now()
    new = [f for f in F if have[os.path.join(stream, f)] not in (None, had[os.path.join(stream, f)])]
    moved = [q for k, q in place.boxes(world, keys).items() if before.get(k) != q]
    new += [f for f in ('hash_%s.zbn' % q.split()[1] for q in moved) if f not in new and os.path.exists(os.path.join(stream, f))]      # solid ground that only moves: the running game may not have its file yet
    S = place.known_lists(world, lists)
    if not new:
        return 0
    shutil.rmtree(os.path.join(out, 'stream'), ignore_errors=True)  # somebody built into the same folder before: those were only second names
    os.makedirs(os.path.join(out, 'stream'))
    lines, holders = [], set()
    for f in new:
        kind, n, s = numbers(f)
        place.second_name(os.path.join(stream, f), os.path.join(out, 'stream', f))
        lines.append('N %02X %016x %08x %s' % (kind, n, s, f))
        holders.update(S.get('%016x' % n, ()))
    if rolled != waves:
        place.second_name(water, os.path.join(out, 'stream', 'waves.bin'))
        lines.append('L waves.bin')
    lines += ['S %s %08x' % (n, short('hash_' + n)) for n in sorted(holders)]
    solid = {f[5:21] for f in new if f.endswith('.zbn')}
    lines += [q for q in moved if q.split()[1] in solid]
    ours = {f[5:21] for f in new if f.endswith('.zmap')}
    lines += [q for q in boxes_of(world, keys) if q.split()[1] in ours]
    place.write(os.path.join(out, 'lines.txt'), '\n'.join(lines) + '\n')
    log.write('%d files changed, %d lists, %d boxes\n' % (len(new), len(holders), len(moved)))
    return len(new)


def boxes_of(world, keys):
    """the boxes of our lists of plants: the running game may never have heard of them"""
    return [q for k, q in place.boxes(world, {k for k in keys if k[0] == 'P'}).items()]


def main(a):
    if len(a) == 3 and a[0] == '--ready':                          # AtlasVI asks this before a map starts
        good = plants.ready(os.path.abspath(a[1]), os.path.abspath(a[2]))
        print('ready' if good else 'not')
        return 0
    if len(a) == 4 and a[0] == '--bridges':                        # and this: the Library's stone bridges, once for a folder "Road pieces"
        import bridges
        pieces, world, kit = map(os.path.abspath, a[1:])
        print('ready' if bridges.ready(pieces, os.path.join(world, 'ground'), kit) else 'not')
        return 0
    if len(a) in (6, 7) and a[0] == '--arches':                    # and this: the Library's arches of rock, once for each kind of rock its maps use. A seventh word: this kind, too (the editor, when somebody wants an arch in another rock)
        import arches
        to, pieces, world, kit, plan = map(os.path.abspath, a[1:6])
        kinds = {*arches.wanted(plan), *arches.made(to), *(rock.KINDS.index(k) for k in a[6:])}
        print('ready' if arches.ready(to, pieces, os.path.join(world, 'ground'), kit, sorted(kinds) if a[6:] else arches.wanted(plan)) else 'not')
        return 0
    if len(a) > 1 and a[0] == '--rock':                            # and this: may these maps show rock? (the first one is the map that starts)
        good = []
        for w in map(os.path.abspath, a[1:]):
            sharp.ready(w)                                         # once for every map: pictures of the ground in full size
            coast.fill(w)                                          # lakes that were saved while the running game held the file of its water
            tall.ready(w)                                          # land higher than the lists of the map allow for
            try:
                good.append(rock.ready(w))
            except Exception:                                      # another map that is in use or broken does not stop the one that starts
                if not good:
                    raise
        print('ready' if good[0] else 'not')
        return 0
    if len(a) != 3:
        print(__doc__)
        return 1
    import msvcrt
    t0, (folder, world, out) = time.time(), map(os.path.abspath, a)
    if not os.path.isfile(os.path.join(folder, 'plan.json')):
        say('There is nothing saved to build yet')
        return 1
    if not os.path.exists(os.path.join(world, 'ground', 'ground.json')):
        say('This map has no ground to build into')
        return 1
    os.makedirs(out, exist_ok=True)
    all_ = os.path.join(out, 'all')
    with open(os.path.join(world, 'ground', 'one-at-a-time.lock'), 'a+') as lock, open(os.path.join(out, 'build.log'), 'w', encoding='utf-8') as log:
        try:
            lock.seek(0)
            msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        except OSError:
            say('Another build is still running')
            return 1
        step = 'It could not be built: '
        try:
            say('Reading your changes')
            lists, high = build(folder, world, all_, log)
            step = 'It could not be put into the map, please build again: '
            n = take_over(world, out, all_, lists, log)
            tall.note(world, high)                                 # the lists get boxes that fit before the next start
            if coast.widen(world):
                log.write('the water lies as far east as its pictures from the next start on\n')
            k = coast.fill(world)
            if k:
                log.write('%d pieces of the lakes are new in the file of the water\n' % k if k > 0 else 'the file of the water is in use: the lakes go into it before the next start\n')
        except Exception as e:
            log.write(traceback.format_exc())
            say(step + (str(e) or type(e).__name__))
            return 2 if step.startswith('It could not be built') and type(e) in (ValueError, Trouble) and str(e) else 1       # 2: a reason in plain words. It would not work the second time either, so the editor shows it at once
        finally:
            shutil.rmtree(all_, ignore_errors=True)                # what is used of it has a name in the world now
        log.write('%.1f s\n' % (time.time() - t0))
    say('Built: %d files in %.0f seconds' % (n, time.time() - t0) if n else 'Everything was built already')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
