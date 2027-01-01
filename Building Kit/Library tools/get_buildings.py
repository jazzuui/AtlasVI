#!/usr/bin/env python3
# AtlasVI - Library tools: get_buildings.py, whole buildings one by one, for the catalog in the editor.
# Copyright (C) 2026 jazzuui. GNU General Public License v3 or later, see LICENSES.txt.
r"""get_buildings.py <assets folder> <folder for the pieces> [houses=<House pieces>] [live=<folder>] [paths=<paths.ini>]

Makes the folder for the pieces ("My buildings") hold exactly the buildings that stand in <assets>\mine.txt (one number a line): what is missing
is taken out of your own copy of the game, what is not wanted any more goes away. What belongs to a building stands in catalog.plan beside this
file: numbers only. The game itself is only read, never changed.
Writes: hash_<number>.zdr (the models, with their walls inside), atlasvi_mine.ztyp (one list of kinds for all of them), lines.txt, and in the
assets folder Buildings\Mine.bin and Mine.parts, by which the editor and the builder know them.
live=: a folder for the running game: the new list by itself, and live.txt, all files the game has to take in, in this order.
Everything it says goes to the screen, one line each: "<n> of <all>", at the end "done ..." or "failed <why>"."""
import json, lzma, os, shutil, struct, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.environ.get('ATLASVI_CANVAS_TOOLS') or os.path.join(os.path.dirname(HERE), 'Canvas tools')]
sys.dont_write_bytecode = True
import make_houses as H

MINE = 'atlasvi_mine.ztyp'


class Catalog:
    def __init__(self, path):
        self.path, self.parts = path, {}
        with open(path, 'rb') as h:
            if h.read(4) != b'CATQ':
                raise ValueError('catalog.plan is of another version')
            n = struct.unpack('<I', h.read(4))[0]
            self.head, self.start = json.loads(lzma.decompress(h.read(n))), 8 + n
        self.packs = [['levels.rpf', p] for p in self.head['packs']]

    def find(self, number):
        """[number, kind, name, box, stand, models, lists, parts], or None"""
        at = self.head['index'].get(number)
        if at is None:
            return None
        if at[0] not in self.parts:
            begin, size = self.head['parts'][at[0]]
            with open(self.path, 'rb') as h:
                h.seek(self.start + begin)
                self.parts[at[0]] = json.loads(lzma.decompress(h.read(size)))
        return self.parts[at[0]][at[1]]


def wanted(assets):
    """what one has gotten, in the order of the file"""
    try:
        with open(os.path.join(assets, 'mine.txt'), encoding='ascii', errors='ignore') as h:
            return list(dict.fromkeys(q.strip().lower().rjust(16, '0') for q in h if q.strip()))
    except FileNotFoundError:
        return []


def lists(assets, catalog, buildings):
    """Mine.bin (the things, by kinds) and Mine.parts (what each of them brings along), as the other lists of the Library"""
    folder = os.path.join(assets, 'Buildings')
    os.makedirs(folder, exist_ok=True)
    kinds = {}
    for b in buildings:
        kinds.setdefault(b[1], []).append(b)
    head, items = b'', b''
    for k in sorted(kinds):
        head += catalog.head['kinds'][k][1].encode('ascii')[:27].ljust(28, b'\0') + struct.pack('<3I', 0, len(items) // 32, len(kinds[k]))
        for b in kinds[k]:
            items += struct.pack('<Q6f', int(b[0], 16), *b[3])
    data = b'THG1' + struct.pack('<3I', 1, len(kinds), len(items) // 32) + b'Buildings'.ljust(24, b'\0') + head + items
    rows, parts, stand = b'', b'', b''
    for b in sorted(buildings, key=lambda q: int(q[0], 16)):
        rows += struct.pack('<QII', int(b[0], 16), len(parts) // 40, len(b[7]))
        parts += b''.join(struct.pack('<Q7fI', int(b[5][p[0]][0], 16), *p[1:8], p[8]) for p in b[7])
        stand += struct.pack('<f', b[4])
    for name, d in (('Mine.bin', data), ('Mine.parts', b'THP1' + struct.pack('<3I', len(buildings), len(parts) // 40, 1) + rows + parts + stand)):
        path = os.path.join(folder, name)
        if buildings:
            H.write(path + '.new', d)
            os.replace(path + '.new', path)
        elif os.path.exists(path):
            os.remove(path)


def run(assets, folder, houses=None, live=None, paths=None, tell=print):
    import game, settings
    c = Catalog(os.path.join(HERE, 'catalog.plan'))
    with open(H.PLAN, encoding='utf-8') as h:
        plan = json.load(h)
    all_ = [b for b in (c.find(n) for n in wanted(assets)) if b]
    os.makedirs(folder, exist_ok=True)
    there = {f[5:21] for f in os.listdir(folder) if f.startswith('hash_') and f.endswith('.zdr')}
    shared = {f[5:21] for f in os.listdir(houses) if f.startswith('hash_') and f.endswith('.zdr')} if houses and os.path.isdir(houses) else set()
    need = {q[0]: q for b in all_ for q in b[5] if q[0] not in shared}                    # what the big houses of the Library have already is not taken twice
    new = [b for b in all_ if any(q[0] in need and q[0] not in there for q in b[5])]
    work = os.path.join(folder, 'work')
    shutil.rmtree(work, ignore_errors=True)
    g = game.Game(settings.Settings(settings.find_ini(paths)), None, work)
    more, base = H.Packs({'packs': c.packs}, g), H.Packs(plan, g)
    m, r, made, left = plan['mould'], plan['rooms'], [], []
    try:
        base.single([(m[0], 'bound', m[1]), (r['mould'][0], 'map types', r['mould'][1])])
        mould = base.file(m[0], 'bound', m[1])
        for n, b in enumerate(new):
            todo, solid = [q for q in b[5] if q[0] in need and q[0] not in there], set()
            have = lambda q: q[:2] in more.found and int(q[2], 16) in more.found[q[:2]]
            try:
                for k in range(0, len(todo), 24):                                         # some parts at a time: it never takes much room, and one sees how far it is
                    tell('%d of %d' % (n + 1, len(new)) + (', %d %%' % (100 * k // len(todo)) if len(todo) > 24 else ''))
                    some = todo[k:k + 24]
                    solid |= {(s[0], 'bound', s[1]) for q in some for s in q[5]}
                    looks = [(q[1], 'drawable', q[0]) for q in some]
                    more.single([q for q in sorted(solid) + looks if not have(q)])
                    for num, p, front, size, at, S in some:
                        out = os.path.join(folder, 'hash_%s.zdr' % num)
                        H.model((out + '.new', more.file(p, 'drawable', num), front, size, mould, [(more.file(s[0], 'bound', s[1]), s[2], at[:3], at[3:], (0.0, 0.0, 0.0), H.spans(s[3])) for s in S]))
                        os.replace(out + '.new', out)
                        there.add(num)
                        made.append(out)
                    more.drop([q for q in looks if have(q)])
            except (ValueError, OSError, struct.error) as e:                              # one that cannot be made never takes the others with it
                left.append(b[0])
                tell('left out %s: %s' % (b[0], ' '.join(str(e).split())[:160]))
            more.drop([q for q in solid | {(q[1], 'drawable', q[0]) for q in todo} if have(q)])
        all_ = [b for b in all_ if b[0] not in left]
        keep = {q[0] for b in all_ for q in b[5]}
        for num in there - (keep & set(need)):                                            # nobody needs these any more
            os.remove(os.path.join(folder, 'hash_%s.zdr' % num))
        where = {}
        for b in all_:
            for p, num, size, lines, solid in b[6]:
                q = where.setdefault((p, num), [size, set(), set()])
                q[1].update(lines)
                q[2].update(solid)
        more.single([(p, 'map types', num) for p, num in where])
        entries, fresh, seen = [], [], set()
        now = {os.path.basename(f)[5:21] for f in made}
        for (p, num), (size, lines, solid) in where.items():
            d = H.read(more.file(p, 'map types', num), size)
            for a in sorted(lines):
                e = d[a:a + r['size']]
                number = '%016x' % struct.unpack_from('<Q', e, 8)[0]
                if number in shared or number in seen:
                    continue
                seen.add(number)
                e = H.solid_too(e) if a in solid else e
                entries.append(e)
                if number in now:
                    fresh.append(e)
        shape = H.read(base.file(r['mould'][0], 'map types', r['mould'][1]), r['mould'][2])
        write = lambda path, l: (H.write(path + '.new', H.resource(H.new_list(shape, r, l), b'', 0, 3)), os.replace(path + '.new', path))
        if entries:
            write(os.path.join(folder, MINE), entries)
        elif os.path.exists(os.path.join(folder, MINE)):
            os.remove(os.path.join(folder, MINE))
        with open(os.path.join(folder, 'lines.txt'), 'w') as h:
            h.write('')
        lists(assets, c, all_)
        if live and fresh:
            os.makedirs(live, exist_ok=True)
            name = os.path.join(live, 'atlasvi_mine_%s.ztyp' % time.strftime('%H%M%S'))
            write(name, fresh)
            with open(os.path.join(live, 'live.txt'), 'w', encoding='utf-8', newline='\n') as h:
                h.writelines(os.path.abspath(f) + '\n' for f in [*made, name])
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return len(all_), len(new) - len(left), len(made), left


if __name__ == '__main__':
    opt = dict(a.split('=', 1) for a in sys.argv[3:] if '=' in a)
    t = time.time()
    try:
        n, new, models, left = run(sys.argv[1], sys.argv[2], opt.get('houses'), opt.get('live'), opt.get('paths'), lambda s: print(s, flush=True))
        print('done: %d buildings, %d new ones with %d models, %d left out, %.1f s' % (n, new, models, len(left), time.time() - t), flush=True)
    except Exception as e:                                                                # the editor shows this line
        print('failed ' + ' '.join(str(e).split())[:300], flush=True)
        sys.exit(1)
