"""better_ground.py <new folder> [paths.ini] [--launcher]: the better look of the ground, for everybody whose ground was made before AtlasVI 1.15. Out of your own copy of the game: finer grass, soft light and dark
on meadows and in woods, and the ground's four pictures (grass, leaves, sand, sand with moss) in fresher colours.

The game is only read, never changed. The new folder must not exist yet. It gets piece.bin and piece.json, the shell of every piece of ground, and four small pictures (.dgtex, for VISE's plugin vise-textures).
AtlasVI puts them into Building Kit\\Ground: every new map has them from then on. A new ground has them already (make_ground.py).
--launcher: also says how far it is in lines that begin with @, for AtlasVI."""
import os
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
HOME = os.environ.get('ATLASVI_HOME') or os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(HOME, 'source', 'builder')]
SHELL = 'piece.bin', 'piece.json'


def make(folder, paths, tell):
    import game
    import leaves
    import moulds
    import settings
    if os.path.exists(folder) and os.listdir(folder):
        raise game.Trouble('The folder %s exists already. Please give a new one.' % folder)
    s = settings.Settings(settings.find_ini(paths))
    work = folder + ' (work)'
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    try:
        tell('step 1 2 Looking at the ground')
        g = game.Game(s, None, work)
        moulds.make(g.one, os.path.join(work, 'shell'))
        tell('step 2 2 Fresh colours for the ground')
        os.makedirs(folder, exist_ok=True)
        for n in leaves.PICTURES:
            leaves.make(g, n, os.path.join(folder, n + '.dgtex'))
        leaves.contents(g, HOME)
        for n in SHELL:
            shutil.copyfile(os.path.join(work, 'shell', n), os.path.join(folder, n))
    except (moulds.Other, ValueError, struct.error, IndexError) as e:
        shutil.rmtree(folder, ignore_errors=True)
        raise game.other_form(e)
    except BaseException:
        shutil.rmtree(folder, ignore_errors=True)
        raise
    finally:
        shutil.rmtree(work, ignore_errors=True)
    n = len(leaves.PICTURES) + len(SHELL)
    print('Done: %d files' % n)
    tell('done %d' % n)


if __name__ == '__main__':
    import make_canvas
    sys.exit(make_canvas.main(make, __doc__))
