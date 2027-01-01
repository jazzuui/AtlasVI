"""sharp.py: makes the game show the pictures of AtlasVI's own ground in full size.

A 3D piece tells the game how large its pictures lie on it: a list at 0xB0, and in it, at 0x30, for each of its parts from which to which of its inner boxes it has. For a part without a box the game never asks for the finer
sizes of its pictures. AtlasVI's own pieces had none until version 1.15.0: sand, grass, rock and asphalt were seen at an eighth of their size, also from near. Pieces that are built now name the box they have, and ready()
puts right what older versions built: two bytes for each part, and the settings in SOFTER. (The blank pieces of the roads: asked_for() in plugin\\strips.inl.)"""
import os
import struct
from concurrent.futures import ThreadPoolExecutor

U, PACK, SYS, HEAD = struct.unpack_from, struct.pack, 0x50000000, 16
FAMILY = 0x360E396B                                                    # the number of the ground's family of paints
RELIEF, DEEP = 68, struct.pack('<4f', 1.0, 1.0, 1.0, .7)               # how deep the relief of each ground looks (golden sand, sand with moss, grass, leaves): the first of the four settings, and what older versions built
SOFTER = {52: .5, 68: .2, 69: .5, 70: .5, 71: .35}                      # setting: what it is now (52: how strong the bumps of golden sand are). These had been made for small pictures: in full size the shadows were too dark, and seen from above the sand had rows of dark dots
# Which ground shows where two mix is decided by the heights in their pictures. The palm leaves lie so low in theirs that only their stalks came through grass, one every few metres; higher by this they lie in patches.
# The same number is right for every look of the leaves (LOOK in Canvas tools\leaves.py): for another look nothing changes here.
# Only a paint that is the ground's own: LEVEL is what it says about heights (how much they count, from where on, how sharp the edges are) for its four grounds. In the paint of a rock two of the four are the rock
LEVEL, HIGHER = 88, {95: -.35}
PLAIN = struct.pack('<11f', 1, 1, 1, 1, 0, 0, 0, .65, .63, .69, .61)    # all but the leaves' own
MARK = 'sharp-2.txt'                                                   # stands beside the moulds of a map that was looked through


def changes(system):
    """what has to change in the first part of a piece: [(where, bytes)]"""
    n, out = len(system), []

    def lead(at):
        p = U('<Q', system, at)[0]
        return p - SYS if SYS <= p < SYS + n else None      # the mould has its pairs in its very last bytes
    many = U('<H', system, 0x38)[0]
    first = lead(0x30) if U('<Q', system, 0x18)[0] == 1 and 0 < many < 200 else None      # a file with several pieces, or with one
    for m in [0] if first is None else [lead(first + 8 * i) for i in range(many)]:
        x = None if m is None else lead(m + 0xB0)
        if x is None:
            continue
        # a part that says it has no inner box, although its piece has one: "from" becomes 0
        a, parts, boxes = lead(x + 0x30), U('<H', system, x + 0x38)[0], U('<H', system, x + 0x48)[0]
        if a is not None and lead(x + 0x40) is not None and 0 < boxes < 65535 and a + 4 * parts <= n:
            out += [(a + 4 * i, b'\0\0') for i in range(parts) if U('<HH', system, a + 4 * i) == (boxes, boxes)]
        # the ground's paint
        book = lead(m + 0x10)
        paints = None if book is None else lead(book + 0x10)
        for i in range(0 if paints is None else U('<H', system, book + 0x18)[0]):
            paint = lead(paints + 8 * i) if paints + 8 * i + 8 <= n else None
            if paint is None or U('<I', system, paint)[0] != FAMILY:
                continue
            block = lead(paint + 8)
            c = None if block is None else lead(block)
            if c is not None and system[c + 4 * RELIEF:c + 4 * RELIEF + 16] == DEEP:
                out += [(c + 4 * k, PACK('<f', v)) for k, v in SOFTER.items()]
            if c is not None and system[c + 4 * LEVEL:c + 4 * LEVEL + 28] + system[c + 4 * LEVEL + 32:c + 4 * LEVEL + 48] == PLAIN:
                out += [(c + 4 * k, PACK('<f', v)) for k, v in HIGHER.items() if system[c + 4 * k:c + 4 * k + 4] != PACK('<f', v)]
    return out


def right(system):
    """the first part of a piece, put right"""
    S = bytearray(system)
    for at, b in changes(S):
        S[at:at + len(b)] = b
    return bytes(S)


def file(path):
    """puts one file right, in its place: every map that shares it has it then. Its time stays as it was. Gives back how many changes there were"""
    with open(path, 'rb') as h:                                    # only read at first: opened for writing, a file that Windows has made small gets large again
        head = h.read(HEAD)
        if head[:4] not in (b'RSC8', b'8CSR'):
            return 0
        wrong = changes(h.read(U('<I', head, 8)[0] & 0x7FFFFFF0))
    if wrong:
        with open(path, 'r+b') as h:
            was = os.fstat(h.fileno())
            for at, b in wrong:
                h.seek(HEAD + at)
                h.write(b)
            h.flush()
            os.utime(path, ns=(was.st_atime_ns, was.st_mtime_ns))
    return len(wrong)


def ready(world):
    """once for every map: looks through its 3D pieces. Gives back how many files were put right"""
    mark = os.path.join(world, 'ground', MARK)
    if os.path.exists(mark) or not os.path.isdir(os.path.dirname(mark)):
        return 0
    pieces = [os.path.join(d, f) for folder in ('stream', 'built', 'before-edits') for d, _, files in os.walk(os.path.join(world, folder)) for f in files if f.endswith(('.zdd', '.zdr'))]

    def one(path):
        try:
            return file(path) > 0
        except struct.error:
            return False                                           # of another form: it stays as it is
        except OSError:
            return None                                            # in use: the map is looked through again at the next start
    with ThreadPoolExecutor(8) as ex:
        said = list(ex.map(one, pieces))
    n = said.count(True)
    if None not in said:
        try:
            with open(mark, 'w') as h:
                h.write('The pictures of this map are shown in full size (%d files were put right).\n' % n)
        except OSError:
            pass                                                   # it is looked through again at the next start
    return n
