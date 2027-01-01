"""make_pictures.py <new folder> [paths.ini] [--launcher]: draws the small pictures of AtlasVI's Library out of your own copy of the game, and reads the names of its things, so that you can see and search what you place.

The game is only read, never changed. The new folder must not exist yet. It gets pictures.pic, names.txt and lists.txt, which belong into the folder Assets. A second folder, "<new folder> (work)", is used on the way and deleted at the end.
What is drawn: everything on the lists (*.bin) in Assets. Which packs of the game these things are in stands in packs.txt beside this file. Whole houses are drawn with their doors, lamps and porches when the folder House pieces is there (make_houses.py makes it).
Nearly everything has a real screenshot, the pictures of the catalog, when the file photos.pic is in Assets. Then only the rest is drawn here. Without it everything is drawn.
Pictures and names that are in Assets already and that this tool can't make, such as those of your own models, are kept.
--launcher: also says how far it is in lines that begin with @, for AtlasVI."""
import collections
import glob
import hashlib
import math
import os
import re
import shutil
import struct
import sys
import time
from concurrent.futures import FIRST_COMPLETED, ProcessPoolExecutor, ThreadPoolExecutor, wait

HERE = os.path.dirname(os.path.abspath(__file__))
KIT = os.path.dirname(HERE)
sys.path[:0] = [HERE, os.path.join(KIT, 'Canvas tools')]
import photo

ASSETS, PIECES, FAST = os.path.join(KIT, 'Assets'), os.path.join(KIT, 'House pieces'), os.path.join(os.path.dirname(KIT), 'source', 'builder', 'fast')
PHOTOS = os.path.join(ASSETS, 'photos.pic')             # real screenshots of nearly everything, in the form of pictures.pic: the editor shows them first, so these need no drawing
ROOM = 3 * 1024 ** 3                                   # bytes that must be free: the packs in hand and the result
GROUP = 24                                             # things for one worker at a time
u = struct.unpack_from


# ---- what there is to draw
def lists(folder=ASSETS):
    """the paths of the Library's lists, without Mine.bin: the buildings taken from the catalog have their photos and names already"""
    return sorted((p for p in glob.glob(os.path.join(glob.escape(folder), '**', '*.bin'), recursive=True) if os.path.basename(p).lower() != 'mine.bin'), key=lambda p: os.path.relpath(p, folder).lower())


def numbers(paths):
    """the numbers of all things on the lists"""
    out = set()
    for p in paths:
        with open(p, 'rb') as h:
            b = h.read()
        if b[:4] == b'THG1':
            groups, kinds, things = u('<3I', b, 4)
            at = 16 + 24 * groups + 40 * kinds
            out.update(u('<Q', b, at + 32 * i)[0] for i in range(things))
    return out


def own_names(paths):
    """names that are written in the lists' texts: 0x<number>  <name>, 10 x 16 x 4 m, ..."""
    out = {}
    for p in paths:
        if os.path.isfile(p[:-4] + '.txt'):
            with open(p[:-4] + '.txt', encoding='utf-8-sig', errors='replace') as h:
                for l in h:
                    m = re.match(r'0x([0-9A-Fa-f]{1,16})\s+(.+?)(?:, [\d.]+ x [\d.]+.*)?$', l.strip())
                    if m:
                        out[int(m[1], 16)] = re.sub(r' \(fragment\).*', '', m[2])
    return out


def turned(t, at):
    """a house's part as three rows: how it is turned (pitch, roll, heading) and where it is"""
    (a, b), (c, d), (e, f) = ((math.cos(v), math.sin(v)) for v in t)
    return [e * c - f * b * d, -f * a, e * d + f * b * c, at[0], f * c + e * b * d, e * a, f * d - e * b * c, at[1], -a * d, b, a * c, at[2]]


def houses(folder=ASSETS):
    """{house: [(part, how it stands)]}, only what can be seen from outside"""
    out = {}
    for p in glob.glob(os.path.join(glob.escape(folder), '**', '*.parts'), recursive=True):
        with open(p, 'rb') as h:
            b = h.read()
        if b[:4] == b'THP1':
            n = u('<I', b, 4)[0]
            for i in range(n):
                house, first, count = u('<QII', b, 16 + 16 * i)
                parts = [u('<Q3f3ffI', b, 16 + 16 * n + 40 * (first + k)) for k in range(count)]
                out[house] = [(q[0], turned(q[4:7], q[1:4])) for q in parts if not q[8] & 3]           # 1: seen from its rooms, 2: a second skin for them
    return out


def mark(paths):
    """so that the launcher sees when a new version has other things: a sum of all lists and of the tool"""
    s = hashlib.sha256()
    for p in [*paths, os.path.join(HERE, 'packs.txt')]:
        with open(p, 'rb') as h:
            b = h.read()
        s.update(hashlib.sha256(b.replace(b'\r\n', b'\n') if p.endswith('.txt') else b).digest())
    return s.hexdigest()


# ---- files of pictures and names
def read_pictures(path):
    if not os.path.isfile(path):
        return {}
    with open(path, 'rb') as h:
        b = h.read()
    if b[:4] != b'PIC1':
        return {}
    out = {}
    for i in range(u('<I', b, 4)[0]):
        k, at, size, _ = u('<QQII', b, 8 + 24 * i)
        out[k] = b[at:at + size]
    return out


def write_pictures(path, pictures):
    keys = sorted(pictures)
    at = 8 + 24 * len(keys)
    with open(path, 'wb') as h:
        h.write(b'PIC1' + struct.pack('<I', len(keys)))
        for k in keys:
            h.write(struct.pack('<QQII', k, at, len(pictures[k]), 0))
            at += len(pictures[k])
        for k in keys:
            h.write(pictures[k])


def read_names(path):
    if not os.path.isfile(path):
        return {}
    with open(path, encoding='utf-8-sig', errors='replace') as h:
        return {int(m[1], 16): m[2] for m in (re.match(r'([0-9A-Fa-f]{16})\t(.+)', l.rstrip('\r\n')) for l in h) if m}


def photographed(path=PHOTOS):
    """the numbers of all things that have a real screenshot. One of no length only says that the catalog leaves the thing out"""
    if not os.path.isfile(path):
        return set()
    with open(path, 'rb') as h:
        b = h.read(8)
        if b[:4] != b'PIC1':
            return set()
        b = h.read(24 * u('<I', b, 4)[0])
    return {k for k, _, size, _ in struct.iter_unpack('<QQII', b[:len(b) // 24 * 24]) if size}


# ---- the workers
def begin(folder, paints):
    global camera
    if os.name == 'nt':
        import ctypes
        k = ctypes.windll.kernel32
        k.GetCurrentProcess.restype = ctypes.c_void_p
        k.SetPriorityClass(ctypes.c_void_p(k.GetCurrentProcess()), 0x4000)      # below normal: the PC stays quick for everything else
    camera = photo.Camera(folder, paints)


def load(path):
    with open(path, 'rb') as h:
        return photo.Model(h.read())


def draw(things):
    """[(number, its name, its picture or None)] for [(number, file, wanted)]"""
    out = []
    for number, path, wanted in things:
        try:
            m = load(path)
            out.append((number, m.name, camera.photo(camera.parts(m)[0]) if wanted else None))
        except (OSError, struct.error, ValueError, IndexError, TypeError):
            out.append((number, '', None))
    return out


def draw_house(house):
    number, path, parts = house
    try:
        got, keep = camera.parts(load(path))
        for file, place in parts:
            q, k = camera.parts(load(file), place)
            got += q
            keep += k
        return number, camera.photo(got, True)
    except (OSError, struct.error, ValueError, IndexError, TypeError):
        return number, None


def number_of(file):
    import names
    return int(file[5:21], 16) if file.startswith('hash_') else names.number(file.rsplit('.', 1)[0])


def make(folder, paths, tell):
    import game
    import settings
    if os.path.exists(folder) and os.listdir(folder):
        raise game.Trouble('The folder %s exists already. Please give a new one.' % folder)
    s = settings.Settings(settings.find_ini(paths))
    if not os.path.isfile(os.path.join(FAST, 'fast.dll')):
        raise game.Trouble('The file fast.dll is missing in %s.' % FAST)
    up = os.path.dirname(folder)
    os.makedirs(up, exist_ok=True)
    if shutil.disk_usage(up).free < ROOM:
        raise game.Trouble('There is not enough room on this drive: it needs %.0f GB while it draws.' % (ROOM / 1024 ** 3))
    found = lists()
    want, build, photos = numbers(found), houses(), photographed()
    pieces = {int(f[5:21], 16): os.path.join(PIECES, f) for f in os.listdir(PIECES) if re.fullmatch(r'hash_[0-9a-f]{16}\.zdr', f)} if os.path.isdir(PIECES) else {}
    for_houses = {q for h, parts in build.items() if h in pieces and h not in photos for q, _ in parts} - set(pieces)
    with open(os.path.join(HERE, 'packs.txt'), encoding='utf-8') as h:
        packs = [l.strip() for l in h if l.strip() and l[0] != ';']
    work = folder + ' (work)'
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.join(work, 'kept'))
    pictures, names, t0, n = {}, {}, time.time(), 0

    def step(words):
        nonlocal n
        n += 1
        tell('step %d %d %s' % (n, len(packs) + 3, words))
    try:
        g = game.Game(s, None, work)
        step('Looking at what there is')
        paints = photo.Paints(os.path.join(s.game, 'data', 'ttdb'))
        if not len(paints.keys):
            raise game.other_form('the packs with its pictures')
        workers = max(1, min(8, (os.cpu_count() or 2) - 1))
        with ThreadPoolExecutor(2) as fetch, ProcessPoolExecutor(workers, initializer=begin, initargs=(FAST, paints)) as ex:
            def unpack(i):
                d = g._unpack('levels.rpf', os.path.join(work, str(i)), packs[i])
                return [(number_of(f), os.path.join(a, f)) for a, _, F in os.walk(d) for f in F]
            waiting, busy, left = collections.deque(range(len(packs))), {}, collections.Counter()
            while waiting or busy:
                # a few packs at a time, so that it never takes much room
                while waiting and len({i for i in busy.values()}) < 4:
                    i = waiting.popleft()
                    busy[fetch.submit(unpack, i)] = i
                for f in wait(busy, return_when=FIRST_COMPLETED).done:
                    i = busy.pop(f)
                    if i in left:
                        for number, name, picture in f.result():
                            if name:
                                names[number] = name
                            if picture:
                                pictures[number] = picture
                        left[i] -= 1
                    else:                              # the pack is there now: shared out to the workers
                        things = []
                        for number, path in f.result():
                            if number in for_houses:
                                shutil.copyfile(path, os.path.join(work, 'kept', '%016x' % number))
                            if number in want and not (number in pieces and number in build):
                                things.append((number, path, number not in photos))
                        groups = [things[k:k + GROUP] for k in range(0, len(things), GROUP)]
                        left[i] = len(groups)
                        for q in groups:
                            busy[ex.submit(draw, q)] = i
                    if not left[i]:
                        shutil.rmtree(os.path.join(work, str(i)), ignore_errors=True)
                        step('Drawing the pictures, %d of %d' % (len(pictures), len(want - photos)))
            step('Drawing the houses')
            kept = {int(f, 16): os.path.join(work, 'kept', f) for f in os.listdir(os.path.join(work, 'kept'))}
            jobs = []
            for h in (want & set(pieces)) - photos:
                jobs.append((h, pieces[h], [(pieces.get(q) or kept.get(q), place) for q, place in build.get(h, []) if q in pieces or q in kept]))
            for number, picture in ex.map(draw_house, jobs, chunksize=2):
                if picture:
                    pictures[number] = picture
        step('Checking it')
        if len(pictures) < len(want - photos) // 2:
            raise game.other_form('its models')
        made = len(pictures)
        for k, v in read_pictures(os.path.join(ASSETS, 'pictures.pic')).items():
            pictures.setdefault(k, v)
        names = {**read_names(os.path.join(ASSETS, 'names.txt')), **names, **own_names(found)}
        os.makedirs(folder, exist_ok=True)
        write_pictures(os.path.join(folder, 'pictures.pic'), {k: v for k, v in pictures.items() if k in want and k not in photos})
        with open(os.path.join(folder, 'names.txt'), 'w', encoding='utf-8', newline='\n') as h:
            h.writelines('%016X\t%s\n' % (k, names[k]) for k in sorted(names) if k in want)
        with open(os.path.join(folder, 'lists.txt'), 'w', encoding='ascii', newline='\n') as h:
            h.write(mark(found) + (' photos' if photos else '') + '\n')      # photos: without that file most pictures would be missing, so the launcher offers to draw them
    except (ValueError, struct.error, IndexError) as e:
        shutil.rmtree(folder, ignore_errors=True)
        raise game.other_form(e)
    except BaseException:
        shutil.rmtree(folder, ignore_errors=True)
        raise
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print('Done: %d pictures of %d things (%d have a real screenshot) and %d names, %d MB, in %.0f s' % (made, len(want), len(want & photos), sum(k in names for k in want), sum(os.path.getsize(os.path.join(folder, f)) for f in os.listdir(folder)) // 1024 ** 2, time.time() - t0))
    tell('done %d' % len(os.listdir(folder)))


if __name__ == '__main__':
    import make_canvas
    sys.exit(make_canvas.main(make, __doc__))
