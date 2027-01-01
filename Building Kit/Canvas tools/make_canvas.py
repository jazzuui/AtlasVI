"""make_canvas.py <new folder> [paths.ini] [--launcher] [--clean]: makes an Empty Canvas, open sea and nothing else, out of your own copy of the game.

The game is only read, never changed. The new folder must not exist yet. A second folder, "<new folder> (work)", is used on the way and deleted at the end.
--launcher: also says how far it is in lines that begin with @, for AtlasVI.
--clean: a clean canvas. On it nothing of the old land comes into being at all (no script of it ever starts, its places and the shapes of its houses are not there),
where an Empty Canvas lets the game bring them along and keeps them out of sight."""
import os
import shutil
import sys
import time
import traceback

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bigmap
import game
import heights
import lists
import maplists
import pictures
import sea
import settings
import sizes

HERE = os.path.dirname(os.path.abspath(__file__))
OWN = (('heights.txt', 'world'), ('vehicles.txt', 'world'), ('empty_map.luau', 'scripts'), ('README.txt', ''))


def own(g, world):
    """the few files that are not made out of the game: settings, the script, the readme"""
    for name, folder in OWN:
        to = os.path.join(os.path.dirname(world), folder)
        os.makedirs(to, exist_ok=True)
        with open(os.path.join(HERE, 'own', name), encoding='utf-8', newline='') as h:
            text = h.read()
        if name == 'heights.txt':
            text = g.sizes.settings(text)
        elif name.endswith('.luau'):               # you start in the middle of the area
            text = text.replace('@X@', '%.1f' % g.sizes.middle[0]).replace('@Y@', '%.1f' % g.sizes.middle[1])
        with open(os.path.join(to, name), 'w', encoding='utf-8', newline='') as h:
            h.write(text)
    return len(OWN)


STEPS = sea.STEPS + heights.STEPS + pictures.STEPS + bigmap.STEPS + maplists.STEPS + lists.STEPS + [('settings, script and readme', own)]
CLEAN = False                                 # --clean


def steps(usual):
    return usual + (maplists.CLEAN_STEPS if CLEAN else [])


def make(folder, ini, tell):
    if os.path.exists(folder):
        raise game.Trouble('This folder exists already, nothing was done: ' + folder)
    s, z = settings.Settings(settings.find_ini(ini)), sizes.Sizes()
    work = folder + ' (work)'
    shutil.rmtree(work, ignore_errors=True)
    try:
        _make(game.Game(s, z, work), folder, tell)
    except BaseException:                    # half a canvas is of no use; the folder is new, so everything in it is from here
        shutil.rmtree(folder, ignore_errors=True)
        raise
    finally:
        shutil.rmtree(work, ignore_errors=True)


def _make(g, folder, tell):
    made, all_steps = 0, steps(STEPS)
    for i, (name, step) in enumerate(all_steps, 1):
        tell('step %d %d %s' % (i, len(all_steps), name[0].upper() + name[1:]))
        t = time.time()
        n = step(g, os.path.join(folder, 'world'))
        made += n
        print('%2d of %d  %-44s %5d files  %4.1f s' % (i, len(all_steps), name, n, time.time() - t), flush=True)
    there = sum(len(f) for _, _, f in os.walk(folder))
    if there != made:
        raise game.Trouble('%d files were made, but %d are in the folder.' % (made, there))
    print('Done: ' + folder)
    tell('done %d' % there)


def main(make=make, words=__doc__):
    global CLEAN
    a = [x for x in sys.argv[1:] if x not in ('--launcher', '--clean', '--small') and not x.startswith('--size=')]
    launcher, CLEAN = '--launcher' in sys.argv, '--clean' in sys.argv
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(encoding='utf-8', errors='replace')

    def tell(line):
        if launcher:
            print('@' + ' '.join(line.split()), flush=True)
    if not 1 <= len(a) <= 2:
        print(words)
        tell('stop The canvas tools were started without the name of a new folder.')
        return 2
    try:
        make(os.path.abspath(a[0]), a[1] if len(a) > 1 else None, tell)
        return 0
    except game.Trouble as e:
        print('\nStopped: %s' % e, flush=True)
        tell('stop %s' % e)
    except OSError as e:
        print('\nStopped: %s' % e, flush=True)
        tell('stop A file could not be read or written: %s' % e)
    except Exception as e:
        traceback.print_exc()
        tell('stop Something unexpected happened in the canvas tools: %s' % (str(e) or type(e).__name__))
    return 1


if __name__ == '__main__':
    sys.exit(main())
