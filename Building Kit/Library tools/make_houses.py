"""make_houses.py <new folder> [paths.ini] [--launcher]: makes the houses of AtlasVI's Library out of your own copy of the game: whole ones, with solid walls, floors and roofs, their porches and stairs, and in 25 of them real rooms to walk into.
Then the big buildings: skyscrapers, public buildings, shops and piers, each one out of several models with the solid walls that stand around them in the game.
Beside them it makes what lets people drive on the editor's roads and bridges: 88 unseen, solid pieces.

The game is only read, never changed. The new folder must not exist yet and must lie on the same drive as your maps. A second folder, "<new folder> (work)", is used on the way and deleted at the end.
What to take and how to put it together stands in houses.plan beside this file. That is a list of numbers: which file of the game, which of its shapes, where to. Nothing of the game itself is in it.
--launcher: also says how far it is in lines that begin with @, for AtlasVI.

The head of the files (resource) and the lists of kinds (new_list) follow VISE's scripts stream-prop/rsc8.py and map_types.py, MIT License, Copyright (c) 2026 letilav0: see LICENSES.txt."""
import base64
import hashlib
import json
import os
import shutil
import struct
import sys
import time
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(os.path.dirname(HERE), 'Canvas tools')]
import skins
import solids

PLAN = os.path.join(HERE, 'houses.plan')
README = """The whole houses of AtlasVI's Library, made out of your own copy of the game by AtlasVI.
AtlasVI puts them beside every map when it starts. Please don't change or move anything in here,
and never share this folder: these are the game's own files.
"""


def resource(front, back, a, b):
    """a loose file of the game out of its two parts; a, b: the marks of its kind"""
    def pad(x):
        return bytes(x) + bytes(-len(x) % (0x10000 if len(x) > 0x10000 else 16))
    front, back = pad(front), pad(back)
    return struct.pack('<4I', 0x38435352, 0x1F00 | a << 4 | b, a | len(front), b | len(back)) + front + back


def read(path, size):
    with open(path, 'rb') as h:
        d = h.read()
    if d[:4] == b'RSC8':
        d = d[16:]
    if len(d) != size:
        raise ValueError('the file %s has %d bytes and not %d' % (os.path.basename(path), len(d), size))
    return d


def write(path, data):
    with open(path, 'wb') as h:
        h.write(data)


def model(job):
    """one model, with solid shapes inside where the plan has some"""
    out, path, front, size, mould, pieces = job
    d = read(path, size)
    s = bytearray(d[:front])
    if pieces:
        if struct.unpack_from('<Q', s, 0xC8)[0]:
            raise ValueError('the file %s is solid already' % os.path.basename(path))
        kinds = {}
        for file, number, centre, turn, to, wanted in pieces:
            with open(file, 'rb') as h:
                b = h.read()
            m = solids.pick(b[16:] if b[:4] == b'RSC8' else b, number, wanted).move(centre, turn, to)
            kinds.setdefault(m.kind, []).append(m)
        with open(mould, 'rb') as h:
            b = h.read()
        s += bytes(-len(s) % 16)
        struct.pack_into('<Q', s, 0xC8, solids.BASE + len(s))
        s += solids.solid(b[16:] if b[:4] == b'RSC8' else b, [solids.join(m) if len(m) > 1 else m[0] for k in kinds.values() for m in handy(k)], len(s))
    write(out, resource(s, d[front:], 0xB, 0x1))
    return len(s)


def handy(meshes):
    """the meshes of one kind in groups that can each become one: a mesh has room for 65,535 points and as many shapes"""
    groups, points, shapes = [[]], 0, 0
    for m in meshes:
        if groups[-1] and (points + len(m.points) > 60000 or shapes + len(m.shapes) > 60000):
            groups.append([])
            points = shapes = 0
        groups[-1].append(m)
        points, shapes = points + len(m.points), shapes + len(m.shapes)
    return groups


def spans(steps):
    """[so many left out, so many taken, left out, taken ...] as [(first, behind the last)]"""
    o, at = [], 0
    for gap, many in zip(steps[::2], steps[1::2]):
        o.append((at + gap, at + gap + many))
        at += gap + many
    return o


def second_skin(job):
    """the same model with its faces turned round, for looking at the walls of a house from inside"""
    out, path, front, size, keep = job
    d = skins.turned(read(path, size), front, base64.b64decode(keep))
    write(out, resource(d[:front], d[front:], 0xB, 0x1))


def numbers(name):
    """the game knows a thing by a long and by a short number, both made from its name"""
    import names
    short = 0
    for c in name.encode():
        short = (short + c) * 1025 & 0xFFFFFFFF
        short ^= short >> 6
    short = short * 9 & 0xFFFFFFFF
    return names.number(name), (short ^ short >> 11) * 32769 & 0xFFFFFFFF


def renamed(entry, name):
    """the line of a list of kinds, for a copy of that model with a name of its own"""
    import names
    e, (long, short) = bytearray(entry), numbers(name)
    for at in (8, 32):
        struct.pack_into('<Q', e, at, long)
    for at in (120, 136):
        struct.pack_into('<I', e, at, short)
    for at in (160, 168):                          # and by the number of this line
        struct.pack_into('<Q', e, at, names.number('line of ' + name))
    return bytes(e)


def road_solid(job):
    """one unseen, solid piece for the editor's roads: 448 loose squares, tiny and deep down, in a box of 96 m to all sides. The editor lays them under the road one sees while the game runs. Around them is a small model of the game that draws nothing any more"""
    out, path, front, size, mould, r = job
    d, reach, points, shapes = bytearray(read(path, size)), r['reach'], [], []
    for _, _, _, triangles, _, _ in skins.parts(d):
        at = skins.place(d, front, triangles)
        groups, many, _ = struct.unpack_from('<3I', d, at)
        at += 12 + 16 * (groups & 0xFFFF if groups & 0x40000000 else 0x7FFFFFFF & groups)
        struct.pack_into('<%dI' % many, d, at, *[w & 0xFFE00000 for w in struct.unpack_from('<%dI' % many, d, at)])
    for k in range(r['squares']):
        points += [(0.0, 0.0, -90.0), (.02, 0.0, -90.0), (.02, .02, -90.0), (0.0, .02, -90.0)]
        shapes += [(bytearray(struct.pack('<4B6H', 0, 0, 0, 0, 4 * k + a, 4 * k + b, 4 * k + c, 0, 0, 0)), int(r['stuff'], 16), 0) for a, b, c in ((0, 1, 2), (0, 2, 3))]
    points += [(-reach,) * 3, (reach,) * 3]            # no shape uses these two: they give the box its size
    with open(mould, 'rb') as h:
        b = h.read()
    b = b[16:] if b[:4] == b'RSC8' else b
    m = solids.Mesh(bytes.fromhex(r['kind']), solids.pick(b, 0, []).head, points, shapes)
    s = bytearray(d[:front])
    s += bytes(-len(s) % 16)
    struct.pack_into('<Q', s, 0xC8, solids.BASE + len(s))
    s += solids.solid(b, [m], len(s), ([-reach] * 3, [reach] * 3))
    write(out, resource(s, d[front:], 0xB, 0x1))


def road_entry(entry, r):
    """the line of a list of kinds, for such a piece: how big it is, from how far it counts, and that its solid shape is its own"""
    e, reach = bytearray(entry), r['reach']
    struct.pack_into('<Q', e, 48, 0x01D20000)
    struct.pack_into('<f', e, 56, 300.0)
    struct.pack_into('<10fI', e, 64, *[-reach] * 3, *[reach] * 3, 0, 0, 0, reach * 3 ** .5, 0x01100000)
    e[128:132] = e[120:124]                        # its solid shape is known by its own name
    e[176] = 3
    return bytes(e)


def solid_too(entry):
    """the line of a list of kinds, for a model with a solid shape of its own. In the game's rooms the room itself sees to that; here the line has to say it"""
    e = bytearray(entry)
    struct.pack_into('<Q', e, 48, 0x02020020)
    struct.pack_into('<I', e, 104, 0x02020020)
    e[176] = 3
    return bytes(e)


def new_list(mould, p, entries):
    """a list of kinds with exactly these entries; mould: one of the game's own lists, p: where its table and its root are.
    Some of the game's lamps have their light as an extra in their old list (the 16 bytes at 144 say where). That stays behind: here it would point at nothing, and the game would stop"""
    d = bytearray(mould)
    d += bytes(-len(d) % 16)
    first = len(d)
    for e in entries:
        d += e[:144] + bytes(16) + e[160:]
    d += bytes(-len(d) % 16)
    names = len(d)
    d += b''.join(struct.pack('<Q', p['entries'] | i * p['size'] << 20) for i in range(len(entries)))
    for block, at, length in ((p['entries'], first, len(entries) * p['size']), (p['names'], names, len(entries) * 8)):
        struct.pack_into('<IQ', d, p['table'] + 16 * (block - 1) + 4, length, solids.BASE + at)
    struct.pack_into('<Q2H', d, p['root'], p['names'], len(entries), len(entries))
    return d


class Packs:
    """the packs the plan needs, unpacked one kind at a time: in some of them two files of different kinds have the same number"""
    def __init__(self, plan, g):
        self.g, self.packs, self.found = g, plan['packs'], {}

    def open(self, pack, kind):
        import names
        archive, inner = self.packs[pack]
        folder = self.g._unpack(archive, os.path.join(self.g.work, '%d %s' % (pack, kind)), inner, '--kind', kind)
        self.found[pack, kind] = {int(f[5:21], 16) if f.startswith('hash_') else names.number(f.rsplit('.', 1)[0] if '.' in f else f): os.path.join(a, f) for a, _, F in os.walk(folder) for f in F}

    def single(self, wanted):
        """takes single files out of their packs, some at a time: [(pack, kind, number)]. The packs of the big buildings are 39 GB, and one file in twenty is needed"""
        def one(q):
            pack, kind, number = q
            archive, inner = self.packs[pack]
            folder = self.g._unpack(archive, os.path.join(self.g.work, 'single', '%d %s %s' % (pack, kind, number)), inner, '--kind', kind, '--entry', 'hash_' + number, quiet=True)
            there = [os.path.join(a, f) for a, _, F in os.walk(folder) for f in F] if folder else []
            return q, there[0] if len(there) == 1 else None
        with ThreadPoolExecutor(max(2, min(8, os.cpu_count() or 2))) as ex:
            for (pack, kind, number), path in ex.map(one, wanted):
                if path is None:
                    raise ValueError('the file %s is not in %s' % (number, self.packs[pack][1].rsplit('/', 1)[-1]))
                self.found.setdefault((pack, kind), {})[int(number, 16)] = path

    def drop(self, wanted):
        """these single files are not needed any more"""
        for pack, kind, number in wanted:
            self.found[pack, kind].pop(int(number, 16))
            to = os.path.join(self.g.work, 'single', '%d %s %s' % (pack, kind, number))
            shutil.rmtree(to, ignore_errors=True)
            if os.path.isfile(to + '.done'):                 # another building may want the same file later: then it is taken again
                os.remove(to + '.done')

    def file(self, pack, kind, number):
        try:
            return self.found[pack, kind][int(number, 16)]
        except KeyError:
            raise ValueError('the file %s is not in %s' % (number, self.packs[pack][1].rsplit('/', 1)[-1]))


def gigabytes(n):
    return '%.1f GB' % (n / 1024 ** 3)


def make(folder, paths, tell):
    import game
    import settings
    with open(PLAN, encoding='utf-8') as h:
        plan = json.load(h)
    if os.path.exists(folder) and os.listdir(folder):
        raise game.Trouble('The folder %s exists already. Please give a new one.' % folder)
    s = settings.Settings(settings.find_ini(paths))
    up = os.path.dirname(folder)
    os.makedirs(up, exist_ok=True)
    if shutil.disk_usage(up).free < plan['room']['work']:
        raise game.Trouble('There is not enough room on this drive: it needs %s while it works and %s in the end.' % (gigabytes(plan['room']['work']), gigabytes(plan['room']['done'])))
    work = folder + ' (work)'
    shutil.rmtree(work, ignore_errors=True)
    try:
        g = game.Game(s, None, work)
        packs, big = Packs(plan, g), plan['more']
        many_packs = Packs(big, g)
        os.makedirs(folder, exist_ok=True)
        need = list(dict.fromkeys([(p, 'drawable') for _, p, *_ in plan['models']] + [(q[0], 'bound') for m in plan['models'] for q in m[5]] + [(f[1], f[2]) for f in plan['files']] + [(p, 'map types') for p, *_ in plan['rooms']['from']] + [(k[3], 'map types') for k in plan['skins']]))
        groups = [plan['models'][i:i + 40] for i in range(0, len(plan['models']), 40)]
        some = [big['models'][i:i + 60] for i in range(0, len(big['models']), 60)]
        many, n, t0 = len(need) + len(groups) + 6 + 2 * len(some), 0, time.time()

        def step(words):
            nonlocal n
            n += 1
            tell('step %d %d %s' % (n, many, words))
            print('%2d of %d  %-50s %5.1f s' % (n, many, words, time.time() - t0), flush=True)
        try:
            for p, kind in need:
                step({'drawable': 'Unpacking houses and rooms', 'bound': 'Unpacking walls and floors'}.get(kind, 'Unpacking the lists'))
                packs.open(p, kind)
            mould = packs.file(plan['mould'][0], 'bound', plan['mould'][1])
            with ProcessPoolExecutor(max(1, min(6, (os.cpu_count() or 2) - 1))) as ex:
                for i, group in enumerate(groups):
                    step('Building, %d of %d' % (min(40 * i + 40, len(plan['models'])), len(plan['models'])))
                    list(ex.map(model, [(os.path.join(folder, 'hash_%s.zdr' % out), packs.file(p, 'drawable', num), front, size, mould,
                                         [(packs.file(q[0], 'bound', q[1]), *q[2:]) for q in pieces]) for out, p, num, front, size, pieces in group]))
                step('Building the insides of walls')
                list(ex.map(second_skin, [(os.path.join(folder, name + '.zdr'), packs.file(m[1], 'drawable', m[2]), m[3], m[4], keep) for name, m, keep in ((k[0], plan['models'][k[1]], k[2]) for k in plan['skins'])]))
            step('Taking the walls of the big buildings')
            many_packs.single([(p, 'bound', number) for p, number in big['solids']])
            with ProcessPoolExecutor(max(1, min(6, (os.cpu_count() or 2) - 1))) as ex:
                for i, group in enumerate(some):
                    step('Taking the big buildings, %d of %d' % (min(60 * i + 60, len(big['models'])), len(big['models'])))
                    one = [(p, 'drawable', number) for number, p, *_ in group]
                    many_packs.single(one)
                    step('Building, %d of %d' % (min(60 * i + 60, len(big['models'])), len(big['models'])))
                    list(ex.map(model, [(os.path.join(folder, 'hash_%s.zdr' % number), many_packs.file(p, 'drawable', number), front, size, mould,
                                         [(many_packs.file(big['solids'][k][0], 'bound', big['solids'][k][1]), which, at[:3], at[3:], (0.0, 0.0, 0.0), spans(steps)) for k, which, steps in pieces]) for number, p, front, size, at, pieces in group]))
                    many_packs.drop(one)
            step('Building what makes roads solid')
            roads = plan['roads']
            pieces = [roads['name'] % i for i in range(roads['many'])]
            for name in pieces:
                road_solid((os.path.join(folder, name + '.zdr'), packs.file(roads['shell'][0], 'drawable', roads['shell'][1]), roads['shell'][2], roads['shell'][3], mould, roads))
            step('Writing the lists')
            for name, p, kind, num, front, size, changes in plan['files']:
                d = bytearray(read(packs.file(p, kind, num), size))
                for at, new in changes:
                    b = bytes.fromhex(new)
                    d[at:at + len(b)] = b
                write(os.path.join(folder, name), resource(d[:front], d[front:], 0, 3))
            r, entries = plan['rooms'], []
            for p, num, size, where, solid in r['from']:
                d = read(packs.file(p, 'map types', num), size)
                entries += [solid_too(d[at:at + r['size']]) if at in solid else d[at:at + r['size']] for at in where]
            entries += [renamed(read(packs.file(p, 'map types', num), size)[at:at + r['size']], name) for name, _, _, p, num, size, at in plan['skins']]
            p, num, size, at = roads['line']
            line = read(packs.file(p, 'map types', num), size)[at:at + r['size']]
            entries += [road_entry(renamed(line, name), roads) for name in pieces]
            shape = read(packs.file(r['mould'][0], 'map types', r['mould'][1]), r['mould'][2])
            write(os.path.join(folder, r['name']), resource(new_list(shape, r, entries), b'', 0, 3))
            many_packs.single([(p, 'map types', num) for _, all_ in big['lists'] for p, num, *_ in all_ if (p, 'map types') not in many_packs.found or int(num, 16) not in many_packs.found[p, 'map types']])
            for name, all_ in big['lists']:
                entries = []
                for p, num, size, where, solid in all_:
                    d = read(many_packs.file(p, 'map types', num), size)
                    entries += [solid_too(d[at:at + r['size']]) if at in solid else d[at:at + r['size']] for at in where]
                write(os.path.join(folder, name), resource(new_list(shape, r, entries), b'', 0, 3))
        except (ValueError, struct.error, IndexError) as e:
            raise game.other_form(e)
        step('Checking it')
        with open(os.path.join(folder, 'lines.txt'), 'w', encoding='utf-8', newline='\n') as h:
            h.write('\n'.join(plan['lines']) + '\n')
        with open(os.path.join(folder, 'README.txt'), 'w', encoding='utf-8', newline='\n') as h:
            h.write(README)
        with open(PLAN, 'rb') as h:
            made_after = hashlib.sha256(h.read()).hexdigest()
        with open(os.path.join(folder, 'plan.txt'), 'w', encoding='ascii', newline='\n') as h:
            h.write(made_after + '\n')               # so that the launcher sees when a new version has other houses
        with open(os.path.join(folder, 'solids.txt'), 'w', encoding='ascii', newline='\n') as h:
            h.write(''.join('%016X %08X %s\n' % (*numbers(name), name) for name in pieces))      # AtlasVI tells the editor by this list
        there = os.listdir(folder)
        made = len({m[0] for m in plan['models']} | {m[0] for m in big['models']}) + len(big['lists']) + len(plan['skins']) + len(plan['files']) + len(pieces) + 5
        if len(there) != made:
            raise game.Trouble('%d files were made, but %d are in the folder.' % (made, len(there)))
    except BaseException:                          # half the houses are of no use; the folder is new, so everything in it is from here
        shutil.rmtree(folder, ignore_errors=True)
        raise
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print('Done: %s, %d MB' % (folder, sum(os.path.getsize(os.path.join(folder, f)) for f in there) // 1024 ** 2))
    tell('done %d' % made)


if __name__ == '__main__':
    import make_canvas
    sys.exit(make_canvas.main(make, __doc__))
