"""make_plants.py <new folder> [paths.ini] [--launcher]: takes what AtlasVI's brush for plants needs out of your own copy of the game: one list of plants from near, one from afar and one of the little pictures on the horizon.

The game is only read, never changed. The new folder must not exist yet. It gets plants-near.bin, plants-far.bin and plants-picture.bin: only the front part of each list. AtlasVI empties them and fills in what you plant.
--launcher: also says how far it is in lines that begin with @, for AtlasVI."""
import os
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(os.path.dirname(HERE), 'Canvas tools')]

PACK = 'levels/americas/map/terrain/s13_w05_s16_w08/s13_w05_s16_w08_instance_placement'
SYS, BEHIND = 0x50000000, 0x10000000
ROWS, PICTURES = 0xba049770, 0x7c475b5d                # the blocks a list of plants and one of pictures have
u = struct.unpack_from


def front(b):
    """the front part of a list and the kinds of its blocks; nothing if this is no such list"""
    n, table, end = u('<H', b, 0x4C)[0], u('<Q', b, 0x38)[0] - SYS, 0
    if not 0 < n < 32 or not 0x60 <= table <= len(b) - 16 * n:
        return b'', ()
    blocks = [u('<IIQ', b, table + 16 * i) for i in range(n)]
    for _, long, at in blocks:
        if at - SYS >= BEHIND:
            end = max(end, at - SYS - BEHIND + long)
    cut = len(b) - (end + 15 & ~15)
    if cut < table or any(at - SYS + long > cut for _, long, at in blocks if at - SYS < BEHIND):
        return b'', ()
    return b[:cut], tuple(t for t, _, _ in blocks)


def make(folder, paths, tell):
    import game
    import settings
    if os.path.exists(folder) and os.listdir(folder):
        raise game.Trouble('The folder %s exists already. Please give a new one.' % folder)
    s = settings.Settings(settings.find_ini(paths))
    work = folder + ' (work)'
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    try:
        tell('step 1 2 Looking for the plants')
        g = game.Game(s, None, work)
        d = g._unpack('levels.rpf', os.path.join(work, 'plants'), PACK)
        F = sorted((os.path.getsize(os.path.join(a, f)), f, os.path.join(a, f)) for a, _, q in os.walk(d) for f in q)
        found = {}
        for size, name, path in F:                     # the smallest one of each kind
            kind = 'near' if '_long_hd_' in name else 'far' if '_long_lod_' in name else 'picture' if '_slod_' in name or name.startswith('hash_') else ''
            if not kind or kind in found or size < 0x60:
                continue
            with open(path, 'rb') as h:
                b, blocks = front(h.read())
            if (PICTURES if kind == 'picture' else ROWS) in blocks and len(set(blocks)) == len(blocks) and (kind != 'picture' or {0x4a, 0x4f} <= set(blocks)):
                found[kind] = b
        if len(found) < 3:
            raise game.other_form('its lists of plants')
        tell('step 2 2 Checking it')
        os.makedirs(folder, exist_ok=True)
        for kind, b in found.items():
            with open(os.path.join(folder, 'plants-%s.bin' % kind), 'wb') as h:
                h.write(b)
    except (ValueError, struct.error, IndexError) as e:
        shutil.rmtree(folder, ignore_errors=True)
        raise game.other_form(e)
    except BaseException:
        shutil.rmtree(folder, ignore_errors=True)
        raise
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print('Done: ' + ', '.join('%s %d bytes' % (k, len(b)) for k, b in sorted(found.items())))
    tell('done 3')


if __name__ == '__main__':
    import make_canvas
    sys.exit(make_canvas.main(make, __doc__))
