"""The lists behind the big map: how large it is, which names, borders, places and icons are on it. Everything of the game's land goes, nothing new comes."""
import os
import random
import re
import struct

import bigmap
import names
import out
from game import other_form

UI = 'data/ui/loose/map/'
SHAPES = 'levels/americas/gameshapes/americascommon'
BORDERS = ('map_regions_10_states', 'map_regions_20_counties')       # one region each, as large as the whole map
NOTHING = ('map_regions_30_districts', 'map_regions_40_city_town_rural', 'map_regions_50_neighborhoods', 'map_regions_97_water', 'shops_mapstates',
           'map_locations_poi', 'map_locations_discoveryactivities_fishinghotspots', 'map_locations_discoveryactivities_huntingzones')
FOG = 'map_regions_90_subneighborhoods'      # the fog on the big map lifts field by field of this list; without a single field it never lifts
FIELDS = 28, 21                              # so many of them on the area for building, and two more on each side out to the edge of the map (the game has 837)
LIST, SHAPE, POINTS, PIECES, TALL = 'hash_2FEEA5D2', 'hash_FC24FA58', 'hash_6120CADE', 'hash_34C0A703', 'hash_F187B0D3'     # words of these files whose names are not known
OWN = 'hash_E30A73B2'                        # the number of a region
NAME, NAME_AGAIN, PICTURE = 'hash_1EE7BE1E', 'hash_9FEAE987', 'hash_5AAE9029'


def short(name):
    """the game's short number for a name"""
    h = 0
    for c in name.lower().encode():
        h = (h + c) * 1025 & 0xFFFFFFFF
        h ^= h >> 6
    h = h * 9 & 0xFFFFFFFF
    h ^= h >> 11
    return h * 32769 & 0xFFFFFFFF


def _whole(border):
    w, s, e, n = border
    return _shape([(w, s), (e, s), (e, n), (w, n)])


def _shape(P):
    """a region with these corners, counter-clockwise, without a bay in it"""
    def points(deep):
        return ''.join('%s<Item x="%r" y="%r"/>\n' % (' ' * deep, *p) for p in P)
    return ('      <Shape type="%s">\n        <%s>\n%s        </%s>\n        <%s>\n          <Item>\n            <%s>\n%s            </%s>\n          </Item>\n        </%s>\n'
            '        <ZPos value="-100.0"/>\n        <%s value="1600.0"/>\n      </Shape>\n') % (SHAPE, POINTS, points(10), POINTS, PIECES, POINTS, points(14), POINTS, PIECES, TALL)


def _fields(area):
    """the fields of the fog: a grid whose crossings are a little out of place, so that no hard squares show"""
    w, s, e, n = area
    side, rnd, lines = bigmap.SIDE, random.Random(7), []
    for lo, hi, many, first, last in ((w, e, FIELDS[0], bigmap.WEST * side, (bigmap.EAST + 1) * side), (s, n, FIELDS[1], bigmap.SOUTH * side, (bigmap.NORTH + 1) * side)):
        outer = [v for a, b in ((first, lo), (last, hi)) if abs(b - a) > 200 for v in (float(a), (a + b) / 2)]
        lines.append(sorted(outer + [lo + (hi - lo) * i / many for i in range(many + 1)]))
    X, Y = lines
    rx, ry = (min(b - a for a, b in zip(q, q[1:])) * .22 for q in lines)
    P = {(i, j): (round(x + rnd.uniform(-rx, rx) * (0 < i < len(X) - 1), 2), round(y + rnd.uniform(-ry, ry) * (0 < j < len(Y) - 1), 2)) for i, x in enumerate(X) for j, y in enumerate(Y)}
    return [[P[i, j], P[i + 1, j], P[i + 1, j + 1], P[i, j + 1]] for j in range(len(Y) - 1) for i in range(len(X) - 1)]


def regions(game, world):
    """the areas of the map: a state and a county as large as the whole map and without a name; no towns, no shops, no places"""
    d = game.take('levels.rpf', SHAPES)
    for name in BORDERS + NOTHING + (FOG,):
        full = 'americascommon/%s/all' % name
        like = os.path.join(d, names.file(full))
        s = game.as_text(like)
        a, b = s.index('  <%s>\n' % LIST), s.index('  </%s>\n' % LIST)
        head, items, tail = s[:a], s[a + len(LIST) + 5:b], s[b + len(LIST) + 6:]
        if name in NOTHING:
            s = head + '  <%s/>\n' % LIST + tail
        elif name == FOG:
            one, fields = '    <Item>\n' + re.split(r'(?m)^    <Item>\n', items)[1], []
            one = re.sub(r'(<Item type="[^"]*">\n)(\s*</Item>)', r'\1<hash_00000001 value="0"/>\n\2', one)      # OpenRage writes an empty thing only with something in it, and leaves that out
            for i, P in enumerate(_fields(game.sizes.area)):
                q = re.sub(r'      <Shape type=.*?</Shape>\n', lambda m: _shape(P), one, count=1, flags=re.S)
                q = re.sub(r'<Name>[^<]*</Name>', '<Name>hash_%08X</Name>' % short('own_fog_field_%d' % i), q, count=1)
                fields.append(re.sub(r'<%s value="\d+"/>' % OWN, '<%s value="%d"/>' % (OWN, short('own_fog_number_%d' % i)), q, count=1))
            s = head + '  <%s>\n' % LIST + ''.join(fields) + '  </%s>\n' % LIST + tail
        else:
            one = '    <Item>\n' + re.split(r'(?m)^    <Item>\n', items)[1]
            one = re.sub(r'      <Shape type=.*?</Shape>\n', lambda m: _whole(game.sizes.border), one, count=1, flags=re.S)
            one = re.sub(r'<(%s|%s)>[^<]*</\1>' % (NAME, NAME_AGAIN), r'<\1/>', one)
            one = re.sub(r'<(%s|GlowTexture) value="\d+"/>' % PICTURE, r'<\1 value="0"/>', one)
            s = head + '  <%s>\n' % LIST + one + '  </%s>\n' % LIST + tail
        out.stream(world, '%s_%08x.zmt' % (names.file(full), short(full)), game.from_text(s, like))
    return len(BORDERS + NOTHING) + 1


def _swap(s, old, new, times):
    if s.count(old) != times:
        raise other_form('the list of the big map')
    return s.replace(old, new)


def size(game, world):
    """the map is made of 31 columns instead of 21, can be zoomed out farther, and has no words on it"""
    like = game.path('data.rpf', UI + 'data/map_data')
    s = game.as_text(like)
    s, n = re.subn(r'<textData>.*</textData>', '<textData/>', s, flags=re.S)
    if n != 1:
        raise other_form('the list of the big map')
    rows, was = bigmap.NORTH - bigmap.SOUTH + 1, bigmap.GAME_EAST - bigmap.WEST + 1
    now = bigmap.EAST - bigmap.WEST + 1
    s = _swap(s, '<cols value="%d"/>' % was, '<cols value="%d"/>' % now, 6)
    s = _swap(s, '<totalTiles value="%d"/>' % (was * rows), '<totalTiles value="%d"/>' % (now * rows), 6)
    s = s.replace(' value="%.1f"/>' % (was * bigmap.SIDE), ' value="%.1f"/>' % (now * bigmap.SIDE))
    s, n = re.subn(r'<startMinZoom value="0\.0500000\d*"/>(\s*<\w+) value="0\.0599999\d*"/>', r'<startMinZoom value="0.01"/>\1 value="0.015"/>', s)
    if n != 2:
        raise other_form('the list of the big map')
    return out.data(world, UI + 'data/map_data', game.from_text(s, like))


def moving(game, world):
    """how far the big map can be moved"""
    b = bytearray(game.file('data.rpf', UI + 'controllers/mapcontroller'))
    west, south, north, east = -12288.0, -8198.0, 10228.0, 4096.0
    old = struct.pack('<8f', west, south, west, north, east, north, east, south)
    if b.count(old) != 1:
        raise other_form('the reach of the big map')
    w, s, e, n = game.sizes.move
    at = b.index(old)
    b[at:at + 32] = struct.pack('<8f', w, s, w, n, e, n, e, s)
    return out.data(world, UI + 'controllers/mapcontroller', bytes(b))


# what stays: people and the player's own marker with its route (whole families), and the plain base all icons stand on
FAMILIES, SINGLE = {0x6026A382, 0x7B9C0B71}, {0xE4DF46D5}
BASES, HIDDEN = {0xE4DF46D5, 0x4A05FDF3}, short('BLIP_MODIFIER_HIDDEN')
SIZE, KIND = 40, 0x102


def _checked(b):
    """the sum at the end of the file, made anew"""
    b = bytearray(b)
    at = b.rindex(b'CHKS')
    b[at + 8:at + 16] = bytes(8)
    h = 0x3FAC7125
    for c in b:
        h = h + (c - 256 if c > 127 else c) & 0xFFFFFFFF
        h = h * 1025 & 0xFFFFFFFF
        h ^= h >> 6
    h = h * 9 & 0xFFFFFFFF
    h ^= h >> 11
    b[at + 8:at + 16] = struct.pack('>2I', len(b), h * 32769 & 0xFFFFFFFF)
    return bytes(b)


def _table(b):
    """where the list of icons lies: the file begins with a list of its blocks (kind, size); eight p's end that list, and 8 filling bytes may stand behind an entry"""
    u, at, size, blocks = struct.unpack_from, 8, 0, []
    while b[at:at + 8] != b'p' * 8:
        blocks.append(u('<2I', b, at))
        at += 16 if b[at + 8:at + 16] in (b'\xaa' * 8, b'p' * 8) else 8
        if b[at - 8:at] == b'p' * 8:
            at -= 8
            break
    at += 8
    for kind, size in blocks:
        if kind == KIND and size % SIZE == 0 and size > 500 * SIZE:
            return at, size // SIZE
        at += size + 15 & ~15
    raise other_form('the list of the icons')


def icons(game, world):
    """every icon of the story gets the game's own switch for hidden icons; none is deleted"""
    b = bytearray(game.file('data.rpf', UI + 'data/blip_data'))
    u = struct.unpack_from
    first, n = _table(b)
    places = [first + SIZE * i for i in range(n)]
    key = [u('<I', b, a)[0] for a in places]
    if key != sorted(key) or HIDDEN not in key:
        raise other_form('the list of the icons')
    parent = {k: u('<I', b, a + 8)[0] for k, a in zip(key, places)}

    def line(k):                                            # the icon and everything it is made from
        out_ = []
        while k and len(out_) < 20:
            out_.append(k)
            k = parent.get(k, 0)
        return out_
    hide = struct.pack('<3I', 0, HIDDEN, 0) + bytes(SIZE - 16)
    for k, a in zip(key, places):
        l = line(k)
        if k not in SINGLE and not FAMILIES & set(l) and BASES & set(l):
            b[a + 4:a + SIZE] = hide
    return out.data(world, UI + 'data/blip_data', _checked(b))


# A clean canvas (--clean): the big map's lists of the old land's houses are written anew without a single entry, where a canvas otherwise keeps the game's own lists and
# AtlasVI Loader moves their shapes out of sight in every game. `SHAPES_GONE`: the list's file and the one part of it that holds the entries.
SHAPES_GONE = (('map_interiors', 'interiorStore'), ('map_interiors_attr', 'hash_626F95CF'), ('map_buildings', 'hash_28A415A5'))


def no_shapes(game, world):
    """the shapes of the old land's shops, rooms and houses on the big map: none"""
    for name, part in SHAPES_GONE:
        like = game.path('data.rpf', UI + 'data/' + name)
        s, n = re.subn(r'<%s>.*</%s>' % (part, part), '<%s/>' % part, game.as_text(like), flags=re.S)
        if n != 1:
            raise other_form('the list of the shapes on the big map (%s)' % name)
        out.data(world, UI + 'data/' + name, game.from_text(s, like))
    return len(SHAPES_GONE)


CLEAN_LINES = ('', '# Nothing of the old land comes into being on this map: its scripts never start, its places are hidden from the first moment (AtlasVI Loader 1.1.0 or newer)', 'S clean 1')


def clean_line(game, world):
    """the map says itself that it is a clean one: the line goes with every map that is made from it"""
    path = os.path.join(world, 'heights.txt')
    with open(path, encoding='utf-8', newline='') as h:
        text = h.read()
    end = '\r\n' if '\r\n' in text else '\n'
    with open(path, 'w', encoding='utf-8', newline='') as h:
        h.write(text.rstrip('\r\n') + end + end.join(CLEAN_LINES) + end)
    return 0                                     # no new file


STEPS = [('how large the map is', size), ('how far the map moves', moving), ('borders, towns and places', regions), ('the icons of the map', icons)]
CLEAN_STEPS = [('no shapes of old houses on the map', no_shapes), ('the map says that it is clean', clean_line)]
