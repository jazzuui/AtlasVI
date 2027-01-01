"""make_ground.py <new folder> [paths.ini] [--launcher] [--clean] [--small] [--size=24]: makes the ground AtlasVI builds new maps on, out of your own copy of the game: open sea with a sea bed that the editor can raise into land.

The game is only read, never changed. The new folder must not exist yet and must lie on the same drive as your maps. A second folder, "<new folder> (work)", is used on the way and deleted at the end.
--launcher: also says how far it is in lines that begin with @, for AtlasVI.
--clean: a clean ground: on the maps made from it nothing of the old land comes into being at all (see make_canvas.py).
--small: the ground takes a fifth of the room on the disk (Windows' own compression for files that are only read). It takes longer to make.
--size=: how large: 16 (16.4 x 12.3 km, the usual one), 20 (20.5 x 20.5 km) or 24 (24.6 x 24.6 km)."""
import configparser
import math
import os
import re
import shutil
import sys
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
HOME = os.environ.get('ATLASVI_HOME') or os.path.dirname(os.path.dirname(HERE))
BUILDER = os.path.join(HOME, 'source', 'builder')
sys.path[:0] = [HERE, BUILDER]
import bigmap
import book
import game
import heights
import leaves
import lists
import make_canvas
import maplists
import out
import pictures
import sea
import settings
import sizes

WATER = 'data/levels/americas/water/'
EAST = 12                                          # the grid of the sea lies so many squares of 512 m farther east than the game's own, so that it covers the ground
MORE = 400                                         # how far the big map can be moved beyond the ground, in metres
ZOOM = 0.022                                       # how far the big map zooms out: the ground from side to side
NEEDS = 6 * 1024 ** 3                              # room on the disk while it works, and a little for the first map
SIZE = next((a[7:] for a in sys.argv if a.startswith('--size=')), '16')      # which of ground.SIZES
LITTLE = '--small' in sys.argv                     # the files of the ground take less room (small.py)
SMALL = .45                                        # of the room it needs otherwise


def stream(world):
    return os.path.join(world, 'stream')


def moulds(world):
    return os.path.join(world, 'ground')           # inside the world, so that every copy of it can be built into


def write(path, data):
    with open(path, 'wb') as h:
        h.write(data)
    return 1


def add_settings(world, new):
    with open(os.path.join(world, 'heights.txt'), 'a', encoding='utf-8', newline='\n') as h:
        h.write('\n'.join(new) + '\n')


def shapes(g, world):
    import mapart
    import moulds as M
    try:
        M.make(g.one, moulds(world))
        mapart.moulds(g.one, moulds(world))
        coast.moulds(g.take, book.Book, moulds(world))
    except M.Other as e:
        raise game.other_form(e)
    return len(os.listdir(moulds(world)))


def _packs(g):
    """the unpacked lists of every block, and the numbers of its solid ground"""
    B = tuple(ground.SIZES[SIZE][5]) + (ground.ROADS,)
    inner = {(b, c): ground.TERRAIN + b + '/' + c for b in B for c in ground.cells(b)}
    with ThreadPoolExecutor(6) as ex:
        meta = dict(zip(B, ex.map(lambda b: g.take('levels.rpf', ground.TERRAIN + b + '/' + b + '_metadata'), B)))
        found = dict(zip(inner, ex.map(lambda q: g.numbers('levels.rpf', q), inner.values())))
    solids = {b: ([], []) for b in B}
    for (b, _), files in found.items():
        for n, kind, name in files:
            if kind == 'bound':
                solids[b][name.startswith('hi@')].append(n)
    has = {}
    for b in ground.LEND.get(SIZE, ()):                            # a big ground also takes the names of pieces of blocks that it does not load
        has[b] = ground.names(b, {n for p in (b, b + '_lod') for n, _, _ in g.numbers('levels.rpf', ground.TERRAIN + b + '/' + p)})
    return meta, solids, has


def pieces(g, world):
    import json
    meta, solids, has = _packs(g)
    before = len(os.listdir(stream(world)))
    new, plan = ground.make(meta, solids, moulds(world), stream(world), SIZE, has, LITTLE)
    with open(os.path.join(moulds(world), 'ground.json'), 'w') as h:
        json.dump(plan, h, separators=(',', ':'))
    from moulds import PICTURES, ROAD_PICTURES
    add_settings(world, ['', '# The grid of the sea lies so many squares of 512 m farther east', 'W %d' % EAST, '', '# The ground, made by make_ground.py. U: its pictures; m and b: lists and solid ground of the game that stay out; P and Q: where our lists and solid ground lie; V: our pieces']
                 + ['U %016x' % n for n in PICTURES + ROAD_PICTURES] + new)
    folder = os.path.join(os.path.dirname(world), 'lists')
    os.makedirs(folder)
    write(os.path.join(folder, 'far.bin'), ground.far(plan))
    write(os.path.join(folder, 'tiles.bin'), b'')
    with open(os.path.join(moulds(world), sharp.MARK), 'w') as h:       # these pieces are right from the start: no map has to look through them
        h.write('The pictures of this map are shown in full size (0 files were put right).\n')
    return len(os.listdir(stream(world))) - before + 4


def packs(g, world):
    """the main list of the ground: only the packs of our blocks are loaded"""
    name = lists.LEVEL + 'terrain_island_01.meta'
    used = set(ground.SIZES[SIZE][5]) | {ground.ROADS}
    lend = ground.LEND.get(SIZE, ())                               # of these only the packs with the 3D files
    b = g.file('common.rpf', name)
    seen = set()

    def stays(m):
        q = re.search(r'terrain/([ns]\d\d_[ew]\d\d_[ns]\d\d_[ew]\d\d)/([^/<]*)', m[1].decode())
        if q:
            seen.add(q[1])
        return m[0] if not q or q[1] in used or q[1] in lend and q[2].lower() in (q[1] + '.rpf', q[1] + '_lod.rpf') else b''
    b = lists.ITEM.sub(stays, b)
    if not used | set(lend) <= seen:
        raise game.other_form('the list of its ground')
    out.setting(world, name, b)
    return 0                                       # the canvas has this file already


def open_sea(g, world):
    """the sea in squares of 768 m over the whole ground and 4 km more all round, each with a picture of its colour: beside the viewer the game shows nothing better for a square that has none. Of how deep it is and of its waves one picture each stays; for all other squares those of the whole sea count, until land comes near"""
    F, s, S = coast.Files(moulds(world)), coast.Sea(), stream(world)
    there = len(os.listdir(S))
    try:
        glow, dim = s.colour_all()
        write(os.path.join(S, 'waterfogatlas_gfb.ztd'), F.make('fog0', [glow]))
        write(os.path.join(S, 'waterfogatlas_gfb2.ztd'), F.make('fog1', [dim]))
        write(os.path.join(S, 'watersystemheightmap_gfb.ztd'), F.make('deep0', [s.deep_all()]))
        p = os.path.join(S, 'ocean_control_maps.ztd')
        with open(p, 'rb') as h:
            rest = F.second(h.read())
        write(p, F.make('strong', [s.strength()], rest))
        if s.waves():
            raise game.other_form('the sea')
        write(os.path.join(S, 'shore_wave_placement_set1_gfb.ztd'), F.make('beach0', [s.beach()[1]]))
        away = []
        for where, name in ((coast.COLOUR, 'waterfogatlas'), (coast.DEEP, 'watersystemheightmap'), (coast.WAVES, 'shorewave')):
            N = sorted(int(m[1]) for f in os.listdir(g.take(*where)) if (m := re.fullmatch(name + r'-(\d+)', f.split('.')[0])))
            if not N or N[-1] >= 32 * 66:
                raise game.other_form('the squares of the sea')
            n = N.pop()
            data = F.make('fog', s.colour([n])[n]) if name == 'waterfogatlas' else F.make('deep', [s.deep([n])[n][0]]) if name == 'watersystemheightmap' else F.make('beach', [coast.EMPTY])
            write(os.path.join(S, '%s-%d.ztd' % (name, n)), data)
            own = {n}
            if name == 'waterfogatlas':
                write(os.path.join(S, 'waterfogatlas-fallback.ztd'), data)
                own = coast.FRAME
                for k, d in s.colour(sorted(own - {n})).items():
                    write(os.path.join(S, '%s-%d.ztd' % (name, k)), F.make('fog', d))
            away += ['R %016x' % formats.long('%s-%d' % (name, k)) for k in N if k not in own]
    finally:
        s.close()
    add_settings(world, ['', '# Small pictures of the game\'s own sea that stay out'] + away)
    return len(os.listdir(S)) - there


def frames(g, world):
    """where the pictures of the sea lie, and the empty list of the beach waves"""
    q = coast.SQUARE
    new = (r'<origin x="[^"]*" y="[^"]*"', '<origin x="%.1f" y="%.1f"' % coast.GRID), (r'<width value="\d+"', '<width value="%d"' % (32 * q)), (r'<height value="\d+"', '<height value="%d"' % (66 * q)), \
        (r'<tileSize value="\d+"', '<tileSize value="%d"' % q), (r'<streamRadius value="[\d.]+"', '<streamRadius value="%d.0"' % q)
    n = 0
    for f in ('watersystemheightmap.meta', 'waterfogatlas_gridinfo.meta', 'waterfogatlas_gridinfo2.meta', 'shore_wave_placement_set1.meta'):
        s = g.file('common.rpf', WATER + f).decode('utf-8')
        for a, b in new:
            s, k = re.subn(a, b, s)
            if k != 1:
                raise game.other_form('a list of the sea')
        for c in (out.SETTINGS, out.CHECKED):
            n += out.setting(world, WATER + f, s.encode('utf-8'), c)
    coast.lists(world, coast.nothing())
    to = os.path.join(world, out.SETTINGS, *WATER.split('/'))
    os.replace(os.path.join(world, 'shorewaveplacementdata.xml'), os.path.join(to, 'shorewaveplacementdata.xml'))
    return n + 2


def blank(g, world):
    import mapart
    return mapart.blank(stream(world), moulds(world))


def green(g, world):
    """green meadows and leaves, golden sand: four pictures for VISE's plugin vise-textures (they belong into mods\\textures)"""
    for n in leaves.PICTURES:
        leaves.make(g, n, os.path.join(os.path.dirname(world), 'textures', n + '.dgtex'))
    try:
        leaves.contents(g, HOME)
    except (game.Trouble, OSError) as e:           # everything else works without it
        print('The ground will have the old colours: %s' % e, flush=True)
    return len(leaves.PICTURES)


def streets(g, world):
    """blank pieces the editor bends into roads"""
    import moulds as shapes_of
    import roads
    d = g.take('levels.rpf', ground.TERRAIN + roads.BLOCK + '/' + roads.BLOCK + '_metadata')
    with open(os.path.join(d, roads.LIST), 'rb') as h:
        types = h.read()
    try:
        return roads.make(g.one, types, os.path.join(g.work, 'roads'), os.path.join(os.path.dirname(world), 'Road pieces'))
    except shapes_of.Other as e:
        raise game.other_form(e)


def little(g, world):
    """everything that is not small yet: the pieces of the ground were made so"""
    if LITTLE:
        F = [os.path.join(d, f) for d, _, files in os.walk(os.path.dirname(world)) for f in files]
        with ThreadPoolExecutor(8) as ex:
            list(ex.map(small.shrink, [f for f in F if small.room(f) >= os.path.getsize(f)]))
    return 0


def ini(g, world):
    """what AtlasVI reads: every path counts from this file"""
    folder = os.path.dirname(world)
    x, y, w, h = ground.area(SIZE)
    text = ['; the ground every new map gets, made by make_ground.py out of your own game; AtlasVI reads this', 'world=world', r'tiles=lists\tiles.bin', r'twins=lists\far.bin', 'builder=' + os.path.join(os.path.relpath(BUILDER, folder), 'live_build.py'), 'scripts=scripts', 'textures=textures', 'roads=Road pieces',
            'floor=%d' % ground.FLAT, '; where the ground is (west, south, width, height, in metres) and where one arrives', 'area=%d %d %d %d' % (x, y, w, h), 'start=%d %d' % (x + w // 2, y + h // 2)]
    write(os.path.join(folder, 'ground.ini'), ('\r\n'.join(text) + '\r\n').encode('utf-8-sig'))
    return write(os.path.join(world, 'ground.txt'), ('ground=%d %d %d %d\nflat=%d\nversion=1\n' % (x, y, w, h, ground.FLAT)).encode()) + 1


STEPS = [('settings, scripts and readme', make_canvas.own)] + [('the water itself', lambda g, world: sea.water(g, world, EAST))] + heights.STEPS + pictures.STEPS + bigmap.STEPS + maplists.STEPS + lists.STEPS[:2] + [
    ('the shapes everything is made in', shapes), ('the pieces of the ground', pieces), ('the list of the ground', packs), ('the sea', open_sea), ('where the sea pictures lie', frames), ('empty squares for the big map', blank), ('green leaves for the ground', green), ('blank pieces for roads', streets), ('the note for AtlasVI', ini)] + ([('less room on the disk', little)] if LITTLE else [])


def drive(p):
    return os.path.splitdrive(os.path.realpath(p))[0].lower()


def maps_folder(paths):
    c = configparser.ConfigParser(interpolation=None, strict=False, delimiters=('=',), comment_prefixes=(';', '#'))
    with open(paths, encoding='utf-8-sig') as h:
        c.read_string(h.read())
    return c.get('maps', 'folder', fallback='').strip().strip('"') or os.path.join(HOME, 'maps')


def make(folder, paths, tell):
    if os.path.exists(folder):
        raise game.Trouble('This folder exists already, nothing was done: ' + folder)
    if sys.version_info < (3, 10):
        raise game.Trouble('Python 3.10 or newer is needed, this is %d.%d.' % sys.version_info[:2])
    paths = settings.find_ini(paths)
    s, z, maps = settings.Settings(paths), sizes.Sizes(), maps_folder(paths)
    if drive(maps) != drive(folder):
        raise game.Trouble('The ground must lie on the same drive as your maps (%s): maps share its files, so they cost almost no room.' % maps)
    up = os.path.dirname(folder)
    os.makedirs(up, exist_ok=True)
    x, y, w, h = ground.area(SIZE)
    needs = NEEDS * w * h / (16384 * 12288) * (SMALL if LITTLE else 1)
    if shutil.disk_usage(up).free < needs:
        raise game.Trouble('There is not enough room on drive %s: %d GB are needed.' % (drive(folder).upper(), math.ceil(needs / 1024 ** 3)))
    z.area = z.border = [float(x), float(y), float(x + w), float(y + h)]
    z.move, z.middle = (x - MORE, y - MORE, x + w + MORE, y + h + MORE), (x + w / 2, y + h / 2)
    z.zoom = min(ZOOM, round(360 / w, 4))              # the picture of the big map is 433 m / zoom wide
    work = folder + ' (work)'
    shutil.rmtree(work, ignore_errors=True)
    try:
        g, world, made, all_steps = game.Game(s, z, work), os.path.join(folder, 'world'), 0, make_canvas.steps(STEPS)
        for i, (name, step) in enumerate(all_steps, 1):
            tell('step %d %d %s' % (i, len(all_steps), name[0].upper() + name[1:]))
            t = time.time()
            try:
                n = step(g, world)
            except formats.Trouble as e:
                raise game.Trouble(str(e))
            made += n
            print('%2d of %d  %-44s %5d files  %4.1f s' % (i, len(all_steps), name, n, time.time() - t), flush=True)
        there = sum(len(f) for _, _, f in os.walk(folder))
        if there != made:
            raise game.Trouble('%d files were made, but %d are in the folder.' % (made, there))
    except BaseException:                          # half a ground is of no use; the folder is new, so everything in it is from here
        shutil.rmtree(folder, ignore_errors=True)
        raise
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print('Done: ' + folder)
    tell('done %d' % there)


if __name__ == '__main__':
    if not os.path.isfile(os.path.join(BUILDER, 'ground.py')):
        print('Stopped: the folder source\\builder of AtlasVI is missing.')
        if '--launcher' in sys.argv:
            print('@stop The folder source\\builder of AtlasVI is missing.')
        sys.exit(1)
    import coast
    import formats
    import ground
    import sharp
    import small
    if SIZE not in ground.SIZES:
        print('There is no ground of the size %s. Choose one of these: %s' % (SIZE, ', '.join(ground.SIZES)))
        sys.exit(1)
    sys.exit(make_canvas.main(make, __doc__))
