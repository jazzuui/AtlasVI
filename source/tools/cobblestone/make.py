"""make.py: AtlasVI's own cobblestone, from numbers to the four files in door\\pictures. No photo and no picture of a game is in it.
cobble.exe and bc1.exe must lie beside this file (HOW.txt). The game's own list only says where the old picture stands, how large it is and in which pieces it is read; for that paths.ini must name your game"""
import configparser, os, struct, subprocess, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.normpath(os.path.join(HERE, '..', '..', '..')); sys.path.insert(0, os.path.join(ROOT, 'Building Kit', 'Canvas tools')); import leaves
WHAT = {'clean': (0x811A5345704D2AAE, '6_7', 72, 'cobblestone'), 'dirty': (0xB4374C681DBF0869, '1_7', 72, 'cobblestone-dirty'), 'heights': (0xD8C19812B9A1359C, '4_7', 71, 'cobblestone-heights'), 'bumps': (0xB5068E5EECCB6296, '6_7', 71, 'cobblestone-bumps')}


def main(look='quiet'):
    work, to = os.path.join(HERE, 'out'), os.path.join(ROOT, 'door', 'pictures'); os.makedirs(work, exist_ok=True); os.makedirs(to, exist_ok=True)
    ini = configparser.ConfigParser(); ini.read(os.path.join(ROOT, 'paths.ini'), encoding='utf-8-sig'); game = os.path.dirname(ini['game']['path'])
    subprocess.run([os.path.join(HERE, 'cobble.exe'), work, look], check=True)
    for part, (number, book, form, name) in WHAT.items():
        raw = os.path.join(work, '%s-%s' % (look, part)); subprocess.run([os.path.join(HERE, 'bc1.exe'), raw + '.raw', raw + '.bc1', 'colour' if form == 72 else 'plain'], check=True, stdout=subprocess.DEVNULL)
        book = 'data\\ttdb\\terrain\\ttdb_terrain_%s.ttpf' % book; row, _, pieces = leaves._picture(os.path.join(game, book), number, form)
        with open(raw + '.bc1', 'rb') as h: squeezed = h.read()
        levels, at = [], 0
        for size in range(leaves.SIZES): n = max(1, leaves.SIDE // 4 >> size) ** 2 * 8; levels.append(squeezed[at:at + n]); at += n
        data = b''.join(leaves._laid(levels)); assert at == len(squeezed) and len(data) == sum(pieces), 'the picture has another size than the game reads'
        head, r = bytearray(512), bytearray(row); struct.pack_into('<I', r, 8, struct.unpack_from('<I', r, 8)[0] & ~0x1FFFFF); head[:24] = struct.pack('<4sIIIQ', b'DGTX', 2, 1, 65536, number); head[24:40] = r
        struct.pack_into('<II%dI' % len(pieces), head, 40, len(data), len(pieces), *pieces); struct.pack_into('<H', head, 176, len(book)); head[178:178 + len(book)] = book.encode('ascii')
        p = os.path.join(to, name + '.dgtex')
        with open(p + '.new', 'wb') as h: h.write(head + data)
        os.replace(p + '.new', p); print(name, len(head) + len(data), 'bytes')


if __name__ == '__main__': main(*sys.argv[1:2])
