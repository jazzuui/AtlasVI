"""The game's lists of what to load: every pack of its land, houses, rooms and paths is left out, and no far lamps are lit."""
import re

import out
from game import other_form

LEVEL = 'data/levels/americas/'
ITEM = re.compile(rb'[ \t]*<Item>\s*<filename>([^<]*)</filename>(?:(?!</Item>).)*</Item>[ \t]*\r?\n', re.S)
# left out of the main list: people and their daily scenes, roads and pavements, buses, car parks, lifts, moving bridges and cranes, the heights of the old land
MAIN = ('scenario/scenarioregions', 'elevators/elevators', 'sp_manifest', 'road_nodes', 'pavement_nodes', 'publictransportdata', 'ai/carparks', 'environmentalwaterdisturbers',
        'popzonespawnerinfo', 'shapespawnerinfo', 'vehiclegen_', 'dynamicmapscenes', 'terrain/heightmap')
PATHS = ('_vehicles', '_swaps', 'dynamicobject')          # these paths belong to no place: they stay
NO_LAMPS = {'range': '0', 'fadeout': '0.01', 'fadeNear': '90000', 'fadeFar': '99000'}


def _without(game, name, stays):
    b = game.file('common.rpf', LEVEL + name)
    n = len(ITEM.findall(b))
    b = ITEM.sub(lambda m: m[0] if stays(m[1].decode().lower()) else b'', b)
    if not n:
        raise other_form('the list %s' % name)
    return b


def packs(game, world):
    n = 0
    for name in ('ip.meta', 'interiors.meta', 'gameshapes.meta', 'terrain_island_01.meta'):
        n += out.setting(world, LEVEL + name, _without(game, name, lambda f: False))
    n += out.setting(world, LEVEL + 'area.meta', _without(game, 'area.meta', lambda f: False))
    n += out.setting(world, LEVEL + 'navmesh.meta', _without(game, 'navmesh.meta', lambda f: any(w in f for w in PATHS)))
    b = _without(game, 'americas.meta', lambda f: not any(w in f for w in MAIN))
    return n + out.setting(world, LEVEL + 'americas.meta', b, out.CHECKED)


def lamps(game, world):
    """the lamps of the old towns that are drawn far away"""
    s = game.file('common.rpf', 'data/visualsettings.dat').decode('latin1')
    s, n = re.subn(r'(?m)^(lodlight\.(?:distant\.)?(?:interior|small|medium|large)\.(range|fadeout|fadeNear|fadeFar)[ \t]+)[\d.]+', lambda m: m[1] + NO_LAMPS[m[2]], s)
    if n != 16:
        raise other_form('the list of the far lamps')
    return out.setting(world, 'data/visualsettings.dat', s.encode('latin1'), out.CHECKED)


def surf(game, world):
    """the waves that break on beaches: one is kept, far outside of the map, because the list must not be empty"""
    name = LEVEL + 'water/shorewaveplacementdata.xml'
    s = game.file('common.rpf', name).decode('utf-8')
    m = re.search(r'<Patches>\s*?\n( *)<item>.*?\n\1</item>', s, re.S)
    if not m:
        raise other_form('the list of the breaking waves')

    def away(p):
        return '<position x="%.3f" y="%.3f"' % (float(p[1]) - 3500, float(p[2]) + 18000)
    one = re.sub(r'<position x="(-?[\d.]+)" y="(-?[\d.]+)"', away, m[0])
    return out.setting(world, name, (s[:m.start()] + one + '\n  </Patches>' + s[s.index('</Patches>') + 10:]).encode('utf-8'))


STEPS = [('what the game loads: nothing of its land', packs), ('no lamps of old towns', lamps), ('no breaking waves', surf)]
