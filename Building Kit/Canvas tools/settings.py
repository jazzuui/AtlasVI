"""Where things are on this PC. Nothing is written into the tools themselves: every path comes from paths.ini."""
import configparser
import os

from game import Trouble

# paths.ini needs these two places:
#   [game]
#   path=<your own game: the full path of game_scarlett_master.exe>
#   [openrage]
#   folder=<the folder of OpenRage (github.com/openragee/openrage), the one with openrage-cli.exe in it>
NO_GAME = 'Your game was not found. Please give the place of game_scarlett_master.exe (in paths.ini: [game] path=).'
NO_OPENRAGE = 'OpenRage was not found. Please give its folder, the one with openrage-cli.exe in it (in paths.ini: [openrage] folder=).'


class Settings:
    def __init__(self, ini):
        text = open(ini, encoding='utf-8-sig').read()
        c = configparser.ConfigParser(interpolation=None, strict=False, delimiters=('=',), comment_prefixes=(';', '#'))
        c.read_string(text)
        self.exe = c.get('game', 'path', fallback='').strip().strip('"')
        self.openrage = c.get('openrage', 'folder', fallback='').strip().strip('"') or os.environ.get('CANVAS_OPENRAGE', '')
        self.cli = os.path.join(self.openrage, 'openrage-cli.exe')
        self.names = os.path.join(self.openrage, 'gta6_names')
        self.game = os.path.dirname(self.exe)
        if not os.path.isfile(self.exe):
            raise Trouble(NO_GAME)
        if not os.path.isfile(self.cli) or not os.path.isdir(self.names):
            raise Trouble(NO_OPENRAGE)


def find_ini(given=None):
    """the paths.ini that was named, or the nearest one in the folders above the tools"""
    if given:
        if not os.path.isfile(given):
            raise Trouble('The file %s was not found.' % given)
        return given
    d = os.path.dirname(os.path.abspath(__file__))
    while True:
        p = os.path.join(d, 'paths.ini')
        if os.path.isfile(p):
            return p
        up = os.path.dirname(d)
        if up == d:
            raise Trouble('The file paths.ini was not found.')
        d = up
