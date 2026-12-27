"""The sizes of the canvas, from sizes.txt. Everything that depends on them is worked out here, so nobody has to change more than that one file."""
import configparser
import os

import bigmap
from game import Trouble

FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sizes.txt')


class Sizes:
    def __init__(self, path=FILE):
        c = configparser.ConfigParser(interpolation=None, strict=False, delimiters=('=',), comment_prefixes=(';', '#'))
        try:
            with open(path, encoding='utf-8-sig') as h:
                c.read_string(h.read())
        except (OSError, configparser.Error):
            raise Trouble('The file sizes.txt of the canvas tools could not be read.')

        def value(part, name):
            try:
                return float(c.get(part, name).replace(',', '.'))
            except (configparser.Error, ValueError):
                raise Trouble('In sizes.txt "%s" is missing or is not a number.' % name)
        w, s, e, n = self.area = [value('build', k) for k in ('west', 'south', 'east', 'north')]
        self.zoom, dx, dy = value('big map', 'zoom'), value('big map', 'beside'), value('big map', 'above and below')
        side = bigmap.SIDE
        most = bigmap.WEST * side, bigmap.SOUTH * side, (bigmap.EAST + 1) * side, (bigmap.NORTH + 1) * side
        if not (e - w >= 1000 and n - s >= 1000):
            raise Trouble('In sizes.txt the area must be at least 1000 m wide and high, with west smaller than east and south smaller than north.')
        if not (most[0] <= w and most[1] <= s and e <= most[2] and n <= most[3]):
            raise Trouble('In sizes.txt the area is too big: the map ends at %d and %d (west, east) and at %d and %d (south, north).' % (most[0], most[2], most[1], most[3]))
        if not 0.01 <= self.zoom <= 0.1:
            raise Trouble('In sizes.txt "zoom" must be between 0.01 and 0.1.')
        if not (0 <= dx <= 20000 and 0 <= dy <= 20000):
            raise Trouble('In sizes.txt "beside" and "above and below" must be between 0 and 20000.')
        self.move = w - dx, s - dy, e + dx, n + dy
        self.border = [float(v) for v in self.area]          # the border line of the map runs round the area
        self.middle = (w + e) / 2, (s + n) / 2

    def settings(self, text):
        """the lines K, Z and G of heights.txt"""
        new = {'K': self.area, 'Z': [self.zoom], 'G': self.move}
        return '\n'.join('%s %s' % (l[0], ' '.join('%g' % round(v, 4) if abs(v) < 1 else '%d' % round(v) for v in new[l[0]])) if l[:1] in new and l[1:2] == ' ' else l for l in text.split('\n'))
