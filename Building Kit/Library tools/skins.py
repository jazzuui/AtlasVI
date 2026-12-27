"""The second skin of a house. The game draws every face from its front only, and most houses were never meant to be walked into: from inside one looks right through their walls. The second skin is the same model with its faces turned round and lit from the other side. It stands exactly where the house stands."""
import struct
import zlib

GET, PUT = struct.unpack_from, struct.pack_into


def lead(d, at):
    """where a pointer into the first part of the file goes"""
    p = GET('<Q', d, at)[0]
    return p & 0xFFFFFFF if p >> 28 == 5 else None


def parts(d, at=0):
    """every part of the model in the first half of its file, those of the coarser looks too: (which look, where the part is, its points, its triangles, how its points are written, where its paint stands)"""
    group, paints, out = lead(d, at + 16), [], []
    if group is not None:
        paints = [lead(d, lead(d, group + 16) + 8 * i) for i in range(GET('<H', d, group + 24)[0])]
    for look in range(4):
        l = lead(d, at + 80 + 8 * look)
        for i in range(GET('<H', d, l + 8)[0] if l is not None else 0):
            m = lead(d, lead(d, l) + 8 * i)
            use = lead(d, m + 32)
            for j in range(GET('<H', d, m + 16)[0]):
                g = lead(d, lead(d, m + 8) + 8 * j)
                points, paint = lead(d, g + 8), GET('<H', d, use + 2 * j)[0] if use is not None else 0
                out.append((look, g, points, lead(d, lead(d, g + 64)), lead(d, points + 64), paints[paint] if paint < len(paints) else None))
    return out


def place(d, front, buffer):
    """where the bytes of a list begin in the whole file"""
    return front + (GET('<Q', d, buffer + 24)[0] & 0xFFFFFFF)


def other_way(u):
    """the opposite direction. A direction is a point on a ball that was folded flat into a square: two numbers of 10 bits; the 12 bits above them stay"""
    x, y = u & 1023, u >> 10 & 1023
    a, b = min(y, 1023 - y), min(x, 1023 - x)
    return u & 0xFFF00000 | (511 - a if x > 511 else 512 + a) | (511 - b if y > 511 else 512 + b) << 10


def turned(d, front, keep):
    """the second skin of the model d, whose second half begins at front; keep: one bit for each triangle, in the order of the file (packed): is it needed? Glass, and what lies close to another face, is not"""
    d, keep, k, known = bytearray(d), zlib.decompress(keep), 0, {}
    for _, g, points, triangles, form, _ in parts(d):
        at = place(d, front, triangles)
        groups, many, _ = GET('<3I', d, at)
        groups &= 0xFFFF if groups & 0x40000000 else 0x7FFFFFFF
        at += 12 + 16 * groups
        words = GET('<%dI' % many, d, at)
        PUT('<%dI' % many, d, at, *[w & 0xFFE0007F | w >> 7 & 0x3F80 | (w & 0x3F80) << 7 if keep[i >> 3] >> (i & 7) & 1 else w & 0xFFE00000 for i, w in enumerate(words, k)])
        k += many
        if d[form + 0xD0 + 4] == 4 and d[form + 0x104 + 4] == 41:
            n, at = GET('<I', d, form + 0x138)[0] >> 10, place(d, front, points) + GET('<I', d, form + 16)[0]
            old = GET('<%dI' % n, d, at)
            for u in set(old).difference(known):
                known[u] = other_way(u)
            PUT('<%dI' % n, d, at, *[known[u] for u in old])
        PUT('<Q', d, g + 48, GET('<Q', d, g + 48)[0] ^ 0x5EC0D5C100000000)      # a part's own number: the game must not take the two for one and the same
    if k > 8 * len(keep):
        raise ValueError('a house has %d triangles and not %d' % (k, 8 * len(keep)))
    return bytes(d)
