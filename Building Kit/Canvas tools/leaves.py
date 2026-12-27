"""leaves.py <a new file, leaves.dgtex> <paths.ini>: green jungle leaves for the ground, made from your own game.

The game's own picture of leaves on the ground is brown. This takes that one picture out of your game, gives its colours a fresh green and writes it into a small file (0.7 MB)
for VISE's plugin vise-textures, which shows it in the place of the brown one (the file belongs into mods\\textures). The game's own files stay as they are, and no picture is part of this tool: only the way to the green.
The order of the blocks in a picture follows VISE's scripts stream-texture\\ttpf.py and dgtex.py (MIT License, letilav0)."""
import colorsys
import ctypes
import msvcrt
import os
import struct
import sys
import tempfile

import settings
import sizes
from game import Game, Trouble, other_form

POOL = 'data\\ttdb\\terrain\\ttdb_terrain_image_based_1_1.ttpf'
LEAVES = 0xB9672769AAE6AA3D
SIDE, SIZES, KIND = 1024, 9, 72                              # what the picture must be: 1024 dots, 9 sizes, BC1
ACROSS, DOWN, TILE = 32, 16, 4096                            # blocks in one tile of 4 KB
ORDER = [0, 0, 0, 1, -1, -2, 2, 3, -3, 4, -4, 5]             # which bit of the place comes from which bit of x (above 0) or y (below 0)


def _soft(a, b, x):
    t = max(0.0, min(1.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def green(r, g, b):
    """brown and olive become a lush green as bright as before; what is grey stays grey, and the palest straws stay straws"""
    light = .3 * r + .59 * g + .11 * b
    _, strong, bright = colorsys.rgb_to_hsv(r, g, b)
    much, q = _soft(.08, .16, strong) * (1 - _soft(.56, .70, bright) * (1 - _soft(.26, .36, strong))), .115 + .44 * light
    return tuple(max(0.0, min(1.0, old * (1 - much) + new * much)) for old, new in zip((r, g, b), (q * .80, q * 1.20, q * .36)))


def _colour(c, seen={}):
    if c not in seen:
        r, g, b = green((c >> 11) / 31, (c >> 5 & 63) / 63, (c & 31) / 31)
        seen[c] = round(r * 31) << 11 | round(g * 63) << 5 | round(b * 31)
    return seen[c]


def _paint(blocks):
    """new colours for blocks of 4 x 4 dots: two colours each and which dot lies where between them; the order of the two says how many steps there are, so it stays"""
    out = bytearray()
    for a, b, dots in struct.iter_unpack('<HHI', blocks):
        c, d = _colour(a), _colour(b)
        if a > b:
            if c == d:
                c, d, dots = (c, c - 1, 0) if c else (1, 0, 0x55555555)
            elif c < d:
                c, d, dots = d, c, dots ^ 0x55555555
        elif c > d:
            c, d, dots = d, c, dots ^ (~(dots >> 1) & 0x55555555)
        out += struct.pack('<HHI', c, d, dots)
    return bytes(out)


def _place(v, x):
    return sum((v >> (abs(s) - 1) & 1) << bit for bit, s in enumerate(ORDER) if (s > 0) == x and s)


def _laid(levels):
    """the sizes of the picture in the order the game reads them: the smallest ones share the first tile, then from small to big"""
    X, Y = [_place(x, True) for x in range(ACROSS)], [_place(y, False) for y in range(DOWN)]
    sides = [max(1, SIDE // 4 >> i) for i in range(SIZES)]
    small = next(i for i, n in enumerate(sides) if n <= ACROSS // 2 and n <= DOWN)
    first, rest = bytearray(TILE), []
    for i in range(small, SIZES):
        entry = 7 - (i - small)
        place = 16 << entry if entry > 6 else entry << 8
        x0, y0 = (8 * sum((place >> (9 + 2 * k) & 1) << k for k in range(6)), 4 * sum((place >> (8 + 2 * k) & 1) << k for k in range(6)))
        n = sides[i]
        for y in range(n):
            for x in range(n):
                at = _place(x + x0, True) | _place(y + y0, False)
                first[at:at + 8] = levels[i][(y * n + x) * 8:][:8]
    for i in reversed(range(small)):
        n = sides[i]
        wide = -(-n // ACROSS)
        size = bytearray(wide * -(-n // DOWN) * TILE)
        for y in range(n):
            for x in range(n):
                at = (y // DOWN * wide + x // ACROSS) * TILE + (X[x % ACROSS] | Y[y % DOWN])
                size[at:at + 8] = levels[i][(y * n + x) * 8:][:8]
        rest.append(bytes(size))
    return [bytes(first)] + rest


def _picture(file):
    """where the picture stands in the game's file: its row, its number among the others, the sizes of the pieces it is read in"""
    with open(file, 'rb') as f:
        kind, many, room = struct.unpack('<4sIQ', f.read(16))
        if kind != b'RDS5' or not 3 <= many <= 4000000:
            raise other_form('the file with the pictures of the ground')
        rows = struct.unpack('<%dQ' % many, f.read(8 * many))
        f.seek((24 + (many - 1) * 8 + 255) // 256 * 256)
        kind, _, count, _ = struct.unpack('<4sIII', f.read(16))
        if kind != b'ETPF' or not count < 1000000:
            raise other_form('the file with the pictures of the ground')
        records, keys = f.read(16 * count), struct.unpack('<%dQ' % count, f.read(8 * count))
    if LEAVES not in keys:
        raise other_form('the picture of the leaves')
    i = keys.index(LEAVES)
    row = records[16 * i:16 * i + 16]
    a, b, c = struct.unpack_from('<III', row)
    if ((a & 0x3FFF) + 1, (a >> 14 & 0x3FFF) + 1, (a >> 28) + (b & 7), b >> 3 & 0x7F, b >> 23) != (SIDE, SIDE, SIZES, KIND, 4):
        raise other_form('the picture of the leaves')
    at, need, pieces = (c & 0x1FFFFF) * 4096, _room(), []
    starts = [(v >> 30 & 0x3FFFFF) * 4096 for v in rows]
    if at not in starts:
        raise other_form('the picture of the leaves')
    k = starts.index(at)
    while sum(pieces) < need:
        pieces.append(starts[k + 1] - starts[k])
        k += 1
    if sum(pieces) != need:
        raise other_form('the picture of the leaves')
    return row, i, pieces


def _room():
    sides = [SIDE // 4 >> i for i in range(SIZES) if SIDE // 4 >> i > ACROSS // 2]
    return TILE * (1 + sum(-(-n // ACROSS) * -(-n // DOWN) for n in sides))


def make(game, file):
    """writes the green leaves into this file"""
    pool = os.path.join(game.s.game, POOL)
    if not os.path.isfile(pool):
        raise other_form('the file with the pictures of the ground')
    row, i, pieces = _picture(pool)
    with tempfile.TemporaryDirectory() as t:
        game._run('ttpf', 'export', pool, t, '--format', 'dds', '--index', str(i))
        found = [f for f in os.listdir(t) if f.endswith('.dds')]
        if len(found) != 1:
            raise other_form('the picture of the leaves')
        with open(os.path.join(t, found[0]), 'rb') as f:
            d = f.read()
    want = [max(1, SIDE // 4 >> i) ** 2 * 8 for i in range(SIZES)]
    at = len(d) - sum(want)
    if d[:4] != b'DDS ' or at not in (128, 148):
        raise other_form('the picture of the leaves')
    levels = []
    for n in want:
        levels.append(_paint(d[at:at + n]))
        at += n
    data = b''.join(_laid(levels))
    head = bytearray(512)
    row = bytearray(row)
    struct.pack_into('<I', row, 8, struct.unpack_from('<I', row, 8)[0] & ~0x1FFFFF)      # the plugin finds a place of its own for it
    head[:24] = struct.pack('<4sIIIQ', b'DGTX', 2, 1, 65536, LEAVES)
    head[24:40] = row
    struct.pack_into('<II%dI' % len(pieces), head, 40, len(data), len(pieces), *pieces)
    struct.pack_into('<H', head, 176, len(POOL))
    head[178:178 + len(POOL)] = POOL.encode('ascii')
    os.makedirs(os.path.dirname(os.path.abspath(file)), exist_ok=True)
    with open(file + '.new', 'wb') as f:
        f.write(head + data)
    os.replace(file + '.new', file)


def contents(game, home):
    """vise-textures wants to read the table of contents of the picture file in <the folder that holds the door>\\game\\data. This writes only that table there (0.1 MB), into a file that says it is as big as
    the game's own: Windows keeps no room for the empty rest. So nothing there leads into the person's game. A game that lies there for real stays as it is"""
    pool, to = os.path.join(game.s.game, POOL), os.path.join(home, 'game', POOL)
    size = os.path.getsize(pool)
    with open(pool, 'rb') as f:
        many = struct.unpack('<4sI', f.read(8))[1]
        head = (24 + (many - 1) * 8 + 255) // 256 * 256
        f.seek(head + 8)
        count = struct.unpack('<I', f.read(4))[0]
        f.seek(0)
        table = f.read(head + 16 + 24 * count)
    if os.path.exists(to):
        with open(to, 'rb') as f:
            if os.path.getsize(to) == size and f.read(len(table)) == table:
                return
        if os.path.exists(os.path.join(home, 'game', 'game_scarlett_master.exe')):
            return
    os.makedirs(os.path.dirname(to), exist_ok=True)
    with open(to + '.new', 'wb') as f:
        k, n, at = ctypes.WinDLL('kernel32'), ctypes.c_uint32(), msvcrt.get_osfhandle(f.fileno())
        k.DeviceIoControl.argtypes = [ctypes.c_void_p, ctypes.c_uint32] + [ctypes.c_void_p, ctypes.c_uint32] * 2 + [ctypes.c_void_p] * 2
        k.SetFilePointerEx.argtypes, k.SetEndOfFile.argtypes = [ctypes.c_void_p, ctypes.c_int64, ctypes.c_void_p, ctypes.c_uint32], [ctypes.c_void_p]
        f.write(table)
        f.flush()
        # "keep no room for what is empty", then the end far behind the table (Python's own way would write zeros)
        if not (k.DeviceIoControl(at, 0x900C4, None, 0, None, 0, ctypes.byref(n), None) and k.SetFilePointerEx(at, size, None, 0) and k.SetEndOfFile(at)):
            raise Trouble('The small file for the green leaves could not be made. The drive of AtlasVI must be an NTFS drive.')
    os.replace(to + '.new', to)


if __name__ == '__main__':
    if not 2 <= len(sys.argv) <= 3:
        raise SystemExit(__doc__)
    try:
        make(Game(settings.Settings(settings.find_ini(*sys.argv[2:])), sizes.Sizes(), None), sys.argv[1])
        print('Done: ' + sys.argv[1])
    except Trouble as e:
        raise SystemExit('Stopped: %s' % e)
