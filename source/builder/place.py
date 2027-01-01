"""place.py: puts what was built into a world, and takes back what is no longer in the plan.

A plan always counts from the untouched sea bed, so every build takes the place of the one before: files of an earlier build that the new one does not touch get their originals back.
The originals lie in <world>\\before-edits (as second names of the files, which costs no room), with their lines of heights.txt. No file is ever written into, because it may be shared with other maps: a new one gets its name.
<world>\\built holds the plan as it was built, for the editor."""
import hashlib
import json
import os
import re
import shutil
from concurrent.futures import ThreadPoolExecutor

from formats import long

KINDS = dict(zdr=0x02, zdd=0x04, ztd=0x05, zbn=0x06, zmap=0x49, ztyp=0x4A)
SEA = re.compile(r'(waterfogatlas|watersystemheightmap|shorewave)-\d+\.ztd')
SKIN = re.compile(r'n1(6_w05|5_w06|6_w06)_0(2[5-9]|3[0-2]|5[7-9]|6[0-4])_hd\.zdr')    # the files of painted rock arches (arches.py: skin()). As long as nobody paints one the start script puts an empty one there
WAVES = ('shorewaveplacementdata.xml', os.path.join('common', 'data', 'levels', 'americas', 'water', 'shorewaveplacementdata.xml')), ('waves.bin', 'waves.bin')      # the list of the beach waves: for the next start, and for the running game
PLAN = 'plan.json', 'terrain.bin', 'paint.bin', 'plants.bin', 'rock.bin', 'skins.bin'
_seen = {}


def second_name(a, b):
    """gives a file a second name; on another drive, or where a drive knows no second names, it is copied"""
    try:
        os.link(a, b)
    except FileExistsError:
        raise
    except OSError:
        shutil.copyfile(a, b)


def content(p):
    """what a file holds, as a number; None if it is not there. Files are never written into while this runs (only sharp.py does that, before a map starts), so one look at each is enough"""
    try:
        s = os.stat(p)
        k = s.st_dev, s.st_ino, s.st_size, s.st_mtime_ns
        if k not in _seen:
            with open(p, 'rb') as h:
                _seen[k] = hashlib.md5(h.read()).digest()
        return _seen[k]
    except FileNotFoundError:
        return None


def contents(paths):
    paths = list(paths)
    with ThreadPoolExecutor(8) as ex:
        return dict(zip(paths, ex.map(content, paths)))


def put(a, b):
    """file a gets the second name b, whatever had that name before"""
    if os.path.exists(b + '.new'):
        os.remove(b + '.new')
    second_name(a, b + '.new')
    os.replace(b + '.new', b)


def write(p, text):
    with open(p + '.new', 'w', encoding='utf-8', newline='\n') as h:
        h.write(text)
    os.replace(p + '.new', p)


def comes_and_goes(f):
    """files a map may have or not: the game knows their numbers either way"""
    return SEA.fullmatch(f) or SKIN.fullmatch(f)


def lines(p):
    if not os.path.exists(p):
        return []
    with open(p, encoding='utf-8') as h:
        return [q for q in h.read().split('\n') if q]


def key(line):
    return tuple(line.split()[:2])


def place(out, world, go):
    """out: the folder with stream\\, water\\, built\\ and lines.txt. go=False only looks whether everything fits, and changes nothing"""
    stream, keep = os.path.join(world, 'stream'), os.path.join(world, 'before-edits')
    if go:
        os.makedirs(keep, exist_ok=True)
    new = set(os.listdir(os.path.join(out, 'stream')))
    old = {f for f in (os.listdir(keep) if os.path.isdir(keep) else []) if f.rsplit('.', 1)[-1] in KINDS}
    born = set(lines(os.path.join(keep, 'new-files.txt')))         # files the world did not have before the first stroke
    contents(os.path.join(d, f) for f in new | old for d in (os.path.join(out, 'stream'), stream, keep))
    settings = lines(os.path.join(world, 'heights.txt'))
    known = {key(q) for q in settings if q[:2] == 'Q '} | {key(q) for q in lines(os.path.join(out, 'lines.txt')) if q[:2] == 'P '}
    for f in sorted(new):
        a, b, k = os.path.join(out, 'stream', f), os.path.join(stream, f), os.path.join(keep, f)
        if f not in born:
            if content(b) is None:
                if not comes_and_goes(f) and not (f.endswith('.zbn') and ('Q', f[5:21]) in known) and not (f.endswith('.zmap') and ('P', f[5:21]) in known):      # solid ground the game only knows the number of (when it is taken back its box goes away again and the file lies there unused), and lists of plants
                    raise ValueError('the map has no such file: ' + f)
                born.add(f)
            elif go and content(a) != content(b) and not os.path.exists(k):
                second_name(b, k)
        if go and content(a) != content(b):
            put(a, b)
    for f in sorted(old - new):
        if go and content(os.path.join(stream, f)) != content(os.path.join(keep, f)):
            put(os.path.join(keep, f), os.path.join(stream, f))
    for f in sorted(born - new):
        if comes_and_goes(f):                                      # a square of sea, or a painted arch, that is no longer needed
            born.discard(f)
            if go and os.path.exists(os.path.join(stream, f)):
                os.remove(os.path.join(stream, f))
    for f, where in WAVES:
        a, b, k = os.path.join(out, 'water', f), os.path.join(world, where), os.path.join(keep, 'water-' + f)
        a = a if os.path.exists(a) else k if os.path.exists(k) else None
        if not a or content(a) == content(b):
            continue
        if content(b) is None:
            raise ValueError('the map has no list of beach waves')
        if go:
            if not os.path.exists(k):
                second_name(b, k)
            put(a, b)
    # the lines of heights.txt: boxes of solid ground, and squares of sea of the old land that are left out (R) only as long as the map has none of its own there
    first, want, found = ({key(q): q for q in lines(p)} for p in (os.path.join(keep, 'lines.txt'), os.path.join(out, 'lines.txt'), ''))
    own, changed = {'%016x' % long(f[:-4]) for f in born if SEA.fullmatch(f)}, False
    for i, q in enumerate(settings):
        k = key(q)
        if q[:2] == 'R ' and k[1] in own:
            settings[i] = '# ' + q
        elif q[:4] == '# R ' and q.split()[2] not in own:
            settings[i] = q[2:]
        elif k in want or k in first:
            found[k] = first.setdefault(k, q)
            settings[i] = want.get(k, first[k])
        changed |= settings[i] != q
    for k in sorted(set(want) - set(found)):                       # a square that gets its first plants
        if k[0] == 'P':
            settings.append(want[k])
            found[k], changed = want[k], True
    if not set(want) <= set(found):
        raise ValueError('the settings of the map have no place for its new solid ground')
    if not go:
        return
    write(os.path.join(keep, 'lines.txt'), ''.join(q + '\n' for q in first.values()))
    write(os.path.join(keep, 'new-files.txt'), ''.join(f + '\n' for f in sorted(born)))
    if changed:
        write(os.path.join(world, 'heights.txt'), '\n'.join(settings) + '\n')
    built = os.path.join(world, 'built')
    os.makedirs(built, exist_ok=True)
    for f in PLAN:
        a, b = os.path.join(out, 'built', f), os.path.join(built, f)
        if os.path.exists(a):
            with open(a, 'rb') as h, open(b + '.new', 'wb') as q:
                q.write(h.read())
            os.replace(b + '.new', b)
        elif os.path.exists(b):
            os.remove(b)


def boxes(world, keys):
    """the lines of heights.txt with these keys"""
    return {key(q): q for q in lines(os.path.join(world, 'heights.txt')) if key(q) in keys}


def known_lists(world, more=None):
    """{number of a file of pieces: the lists that hold its pieces} of everything that was ever built into this world"""
    p = os.path.join(world, 'before-edits', 'lists.json')
    D = {}
    if os.path.exists(p):
        with open(p) as h:
            D = json.load(h)
    if more is not None:
        D.update(more)
        write(p, json.dumps(D))
    return D
