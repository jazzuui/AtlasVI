"""sea_live.py <world> <out folder>: shows the places in the sea in the RUNNING game about a second after they were changed, without a build (for the Sea page of AtlasVI).

It stays open and waits for <out>\\ask.json: {"n": 7, "sea": {...}}. n counts up; "sea" is what stands in plan.json, null: as the world was built. It paints only what changed since the last answer and leaves
  <out>\\7\\stream\\*.ztd and <out>\\7\\lines.txt    for the running game, as after a build
  <out>\\ready.json  {"n": 7, "files": 3, "ms": 240, "error": ""}    files 0: nothing changed
Nothing is written into the world. The land is the one the world was built from (<world>\\built).
It ends when <out>\\stop is there, when the program that started it is gone, or after 30 minutes without a question."""
import ctypes
import json
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import coast
import place
from live_build import BYTES, numbers

QUIET = 1800


class Live:
    def __init__(self, world):
        self.world, self.sea, self.files = world, None, coast.Files(os.path.join(world, 'ground'))
        self.load()

    def _built(self):
        return os.path.join(self.world, 'built', 'plan.json')

    def stamp(self):
        return os.stat(self._built()).st_mtime_ns if os.path.exists(self._built()) else 0

    def load(self):
        """the land and the sea the world was built with: that is what the running game shows"""
        self.at, plan, metres, fields = self.stamp(), {}, b'', []
        if self.at:
            with open(self._built(), encoding='utf-8') as h:
                plan = json.load(h)
            land = plan.get('terrain') or {}
            fields = [tuple(f) for f in land.get('fields', [])]
            if fields:
                with open(os.path.join(self.world, 'built', land.get('file', 'terrain.bin')), 'rb') as h:
                    metres = h.read()
                if len(metres) != BYTES * len(fields):
                    raise ValueError('terrain.bin does not fit to its plan')
        if self.sea:
            self.sea.close()
        self.first = self.now = plan.get('sea') or {}
        self.sea, self.colours = coast.Sea(fields, metres, bool(self.now.get('calm_coast', True)), coast.places(self.now), coast.lakes(self.now)), {}
        self.look()

    def look(self):
        self.whole, self.strong, self.waves = self.sea.colour_all(), (self.sea.strength(), self.sea.level()), self.sea.waves()
        self.beach = self.sea.beach()

    def change(self, sea, out):
        """gives back how many files lie in <out> now"""
        sea = self.first if sea is None else sea
        zones, waters = coast.places(sea), coast.lakes(sea)
        if sea == self.now:
            return 0
        N = sorted(coast.tinted(self.now.get('zones', [])) | coast.tinted(zones) | coast.wet(coast.lakes(self.now)) | coast.wet(waters) | set(self.colours))
        self.colours.update(self.sea.colour([n for n in N if n not in self.colours]))      # as the game has them now
        whole, strong, waves, (squares, all_) = self.whole, self.strong, self.waves, self.beach
        self.sea.turn(bool(sea.get('calm_coast', True)), zones, waters)
        self.now = sea
        self.look()
        made, new_list, make = {}, None, self.files.make
        for n, d in self.sea.colour(N).items():
            if d != self.colours[n]:
                made['waterfogatlas-%d.ztd' % n] = make('fog', d)
                self.colours[n] = d
        for i, f in enumerate(('waterfogatlas_gfb.ztd', 'waterfogatlas_gfb2.ztd')):
            if whole[i] != self.whole[i]:
                made[f] = make('fog%d' % i, [self.whole[i]])
        if strong != self.strong:
            f = 'ocean_control_maps.ztd'
            with open(next(p for p in (os.path.join(self.world, d, f) for d in ('before-edits', 'stream')) if os.path.exists(p)), 'rb') as h:
                made[f] = make('strong', [self.strong[0]], self.files.second(h.read()), self.strong[1])
        if waves != self.waves:
            now, over = self.beach
            for n in sorted(set(squares) | set(now)):
                if squares.get(n) != now.get(n):
                    made['shorewave-%d.ztd' % n] = make('beach', [now.get(n, coast.EMPTY)])
            if all_ != over:
                made['shore_wave_placement_set1_gfb.ztd'] = make('beach0', [over])
            new_list = coast.as_memory(self.waves or coast.nothing())
        if not made:
            return 0
        os.makedirs(os.path.join(out, 'stream'), exist_ok=True)
        lines = []
        for f, d in made.items():
            with open(os.path.join(out, 'stream', f), 'wb') as h:
                h.write(d)
            lines.append('N %02X %016x %08x %s' % (*numbers(f), f))
        if new_list:
            with open(os.path.join(out, 'stream', 'waves.bin'), 'wb') as h:
                h.write(new_list)
            lines.append('L waves.bin')
        place.write(os.path.join(out, 'lines.txt'), '\n'.join(lines) + '\n')
        return len(made)


def answer(out, **words):
    p = os.path.join(out, 'ready.json')
    with open(p + '.new', 'w', encoding='utf-8') as h:
        json.dump(words, h)
    for _ in range(300):                                           # Windows refuses while somebody reads the old answer in this very moment
        try:
            os.replace(p + '.new', p)
            return
        except PermissionError:
            time.sleep(.01)


def main(a):
    if len(a) != 2:
        print(__doc__)
        return 1
    world, out = map(os.path.abspath, a)
    os.makedirs(out, exist_ok=True)
    k = ctypes.WinDLL('kernel32')
    k.OpenProcess.restype, k.WaitForSingleObject.argtypes = ctypes.c_void_p, (ctypes.c_void_p, ctypes.c_uint32)
    parent = k.OpenProcess(0x00100000, False, os.getppid())
    ask, stop, last, seen, done = os.path.join(out, 'ask.json'), os.path.join(out, 'stop'), time.time(), 0, None
    try:
        live = Live(world)
    except Exception as e:
        answer(out, n=0, files=0, ms=0, error=str(e) or type(e).__name__)
        return 1
    answer(out, n=0, files=0, ms=int(1000 * (time.time() - last)), error='')
    print('ready', flush=True)
    while not os.path.exists(stop) and time.time() - last < QUIET and not (parent and k.WaitForSingleObject(parent, 0) == 0):
        time.sleep(.03)
        try:
            t = os.stat(ask).st_mtime_ns
            if t == seen:
                continue
            with open(ask, encoding='utf-8') as h:
                q = json.load(h)
        except (OSError, ValueError):                              # not there yet, or half written
            continue
        seen, n = t, int(q.get('n', 0))
        if n == done:
            continue
        start = last = time.time()
        files, error = 0, ''
        try:
            if live.stamp() != live.at:                            # built meanwhile: another land
                live.load()
            files = live.change(q.get('sea'), os.path.join(out, str(n)))
        except Exception as e:
            error = str(e) or type(e).__name__
        done, ms = n, int(1000 * (time.time() - start))
        answer(out, n=n, files=files, ms=ms, error=error)
        print(n, files, 'files', ms, 'ms', error, flush=True)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
