"""The game's own number for a name: MurmurHash3 (x64, 128 bit, seed 0), the first 64 bits, of the name in small letters."""
FULL = (1 << 64) - 1


def number(name):
    b = name.lower().encode()

    def turn(x, r):
        return (x << r | x >> 64 - r) & FULL

    def mix(k):
        k = (k ^ k >> 33) * 0xFF51AFD7ED558CCD & FULL
        k = (k ^ k >> 33) * 0xC4CEB9FE1A85EC53 & FULL
        return k ^ k >> 33

    def one(k):
        return turn(k * 0x87C37B91114253D5 & FULL, 31) * 0x4CF5AD432745937F & FULL

    def two(k):
        return turn(k * 0x4CF5AD432745937F & FULL, 33) * 0x87C37B91114253D5 & FULL

    h = g = 0
    end = len(b) // 16 * 16
    for i in range(0, end, 16):
        h ^= one(int.from_bytes(b[i:i + 8], 'little'))
        h = ((turn(h, 27) + g) * 5 + 0x52DCE729) & FULL
        g ^= two(int.from_bytes(b[i + 8:i + 16], 'little'))
        g = ((turn(g, 31) + h) * 5 + 0x38495AB5) & FULL
    h ^= one(int.from_bytes(b[end:end + 8], 'little')) ^ len(b)
    g ^= two(int.from_bytes(b[end + 8:], 'little')) ^ len(b)
    h = (h + g) & FULL
    g = (g + h) & FULL
    return (mix(h) + mix((g) & FULL)) & FULL


def file(name):
    """what an unpacked file is called when only its number is known"""
    return 'hash_%016x' % number(name)
