"""make_ground.py <new folder> [paths.ini] [--launcher]: makes the ground AtlasVI builds new maps on, out of your own copy of the game: open sea with a sea bed of 16.4 x 12.3 km that the editor can raise into land.

The game is only read, never changed. The new folder must not exist yet and must lie on the same drive as your maps. A second folder, "<new folder> (work)", is used on the way and deleted at the end.
--launcher: also says how far it is in lines that begin with @, for AtlasVI."""
import configparser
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
MORE = 400                                         # how far the big map can be moved beyond the ground, in metres
ZOOM = 0.022                                       # how far the big map zooms out: the ground from side to side
NEEDS = 6 * 1024 ** 3                              # room on the disk while it works, and a little for the first map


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
    B = ground.BLOCKS + (ground.ROADS,)
    inner = {(b, c): ground.TERRAIN + b + '/' + c for b in B for c in ground.cells(b)}
    with ThreadPoolExecutor(6) as ex:
        meta = dict(zip(B, ex.map(lambda b: g.take('levels.rpf', ground.TERRAIN + b + '/' + b + '_metadata'), B)))
        found = dict(zip(inner, ex.map(lambda q: g.numbers('levels.rpf', q), inner.values())))
    solids = {b: ([], []) for b in B}
    for (b, _), files in found.items():
        for n, kind, name in files:
            if kind == 'bound':
                solids[b][name.startswith('hi@')].append(n)
    return meta, solids


def pieces(g, world):
    import json
    meta, solids = _packs(g)
    before = len(os.listdir(stream(world)))
    new, plan = ground.make(meta, solids, moulds(world), stream(world))
    with open(os.path.join(moulds(world), 'ground.json'), 'w') as h:
        json.dump(plan, h, separators=(',', ':'))
    from moulds import PICTURES, ROAD_PICTURES
    add_settings(world, ['', '# The grid of the sea lies so many squares of 512 m farther east', 'W 12', '', '# The ground, made by make_ground.py. U: its pictures; m and b: lists and solid ground of the game that stay out; P and Q: where our lists and solid ground lie; V: our pieces']
                 + ['U %016x' % n for n in PICTURES + ROAD_PICTURES] + new)
    folder = os.path.join(os.path.dirname(world), 'lists')
    os.makedirs(folder)
    write(os.path.join(folder, 'far.bin'), ground.far(plan))
    write(os.path.join(folder, 'tiles.bin'), b'')
    return len(os.listdir(stream(world))) - before + 3


def packs(g, world):
    """the main list of the ground: only the packs of our blocks are loaded"""
    name = lists.LEVEL + 'terrain_island_01.meta'
    used = set(ground.BLOCKS) | {ground.ROADS}
    b = g.file('common.rpf', name)
    seen = set()

    def stays(m):
        q = re.search(r'terrain/([ns]\d\d_[ew]\d\d_[ns]\d\d_[ew]\d\d)/', m[1].decode())
        if q:
            seen.add(q[1])
        return m[0] if not q or q[1] in used else b''
    b = lists.ITEM.sub(stays, b)
    if not used <= seen:
        raise game.other_form('the list of its ground')
    out.setting(world, name, b)
    return 0                                       # the canvas has this file already


def open_sea(g, world):
    """the sea in squares of 768 m over the whole ground and 4 km more all round. One small picture of each kind stays; for all other squares the pictures of the whole sea count, until land comes near"""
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
            if name == 'waterfogatlas':
                write(os.path.join(S, 'waterfogatlas-fallback.ztd'), data)
            away += ['R %016x' % formats.long('%s-%d' % (name, k)) for k in N]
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
    """the leaves on the ground in green: one picture for VISE's plugin vise-textures (it belongs into mods\\textures)"""
    leaves.make(g, os.path.join(os.path.dirname(world), 'textures', 'leaves.dgtex'))
    try:
        leaves.contents(g, HOME)
    except (game.Trouble, OSError) as e:           # everything else works without it
        print('The leaves will be brown: %s' % e, flush=True)
    return 1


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


def ini(g, world):
    """what AtlasVI reads: every path counts from this file"""
    folder = os.path.dirname(world)
    x, y, w, h = ground.AREA
    text = ['; the ground every new map gets, made by make_ground.py out of your own game; AtlasVI reads this', 'world=world', r'tiles=lists\tiles.bin', r'twins=lists\far.bin', 'builder=' + os.path.join(os.path.relpath(BUILDER, folder), 'live_build.py'), 'scripts=scripts', 'textures=textures', 'roads=Road pieces',
            'floor=%d' % ground.FLAT, '; where the ground is (west, south, width, height, in metres) and where one arrives', 'area=%d %d %d %d' % (x, y, w, h), 'start=%d %d' % (x + w // 2, y + h // 2)]
    write(os.path.join(folder, 'ground.ini'), ('\r\n'.join(text) + '\r\n').encode('utf-8-sig'))
    return write(os.path.join(world, 'ground.txt'), ('ground=%d %d %d %d\nflat=%d\nversion=1\n' % (x, y, w, h, ground.FLAT)).encode()) + 1


STEPS = [('settings, scripts and readme', make_canvas.own)] + sea.STEPS[3:] + heights.STEPS + pictures.STEPS + bigmap.STEPS + maplists.STEPS + lists.STEPS[:2] + [
    ('the shapes everything is made in', shapes), ('the pieces of the ground', pieces), ('the list of the ground', packs), ('the sea', open_sea), ('where the sea pictures lie', frames), ('empty squares for the big map', blank), ('green leaves for the ground', green), ('blank pieces for roads', streets), ('the note for AtlasVI', ini)]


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
    if shutil.disk_usage(up).free < NEEDS:
        raise game.Trouble('There is not enough room on drive %s: %d GB are needed.' % (drive(folder).upper(), NEEDS // 1024 ** 3))
    x, y, w, h = ground.AREA
    z.area = z.border = [float(x), float(y), float(x + w), float(y + h)]
    z.move, z.middle = (x - MORE, y - MORE, x + w + MORE, y + h + MORE), (x + w / 2, y + h / 2)
    z.zoom = ZOOM
    work = folder + ' (work)'
    shutil.rmtree(work, ignore_errors=True)
    try:
        g, world, made = game.Game(s, z, work), os.path.join(folder, 'world'), 0
        for i, (name, step) in enumerate(STEPS, 1):
            tell('step %d %d %s' % (i, len(STEPS), name[0].upper() + name[1:]))
            t = time.time()
            try:
                n = step(g, world)
            except formats.Trouble as e:
                raise game.Trouble(str(e))
            made += n
            print('%2d of %d  %-44s %5d files  %4.1f s' % (i, len(STEPS), name, n, time.time() - t), flush=True)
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
    sys.exit(make_canvas.main(make, __doc__))
