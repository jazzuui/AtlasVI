# AtlasVI Loader

A plugin for [VISE](https://github.com/letilav0/VISE) that lets the game start on a map made with AtlasVI, and lets AtlasVI's editor show what it built while the game is running.

It changes nothing on the disk and holds nothing of the game. It only answers some of the game's own questions about its files: which files there are, where they stand, how high the ground is, which pictures belong to them. The map itself lies in a folder of its own and is made on the player's PC from the player's own copy of the game.

It knows one build of the game, 1.0.2.1. With any other it does nothing and says so in VISE's log.

## Settings

Without a list it does nothing at all. Settings come from the surroundings the game was started in, or from a file `AtlasVILoader.ini` beside the plugin. AtlasVI's launcher uses the first way.

| in the ini file | in the surroundings | what it is |
|---|---|---|
| `list` | `ATLASVI_LOADER_LIST` | the map's list, `heights.txt`; the folder it lies in is the map's folder |
| `bare_map` | `ATLASVI_LOADER_BARE_MAP` | `1`: what the old land brings along by itself stays away (icons and the rows and lists of places at the left of the big map, the game's notes about things unlocked, painted areas, scenes, townsfolk, parked cars, zones, forbidden and warned areas, ropes and strings of lamps, its view blockers, the far little place of the story pack; its balls and other loose weapons are laid out far outside the map) |
| `missions` | `ATLASVI_LOADER_MISSIONS` | `off` (or the line `S missions off` in the map's list): for a map that is the old land itself, without its missions. None starts (walking to the place where one begins does nothing), those places have no marks on the maps or in the world, and the big map has no story row. A save that wants a mission the moment it is read no longer waits behind the loading picture. Shops, activities, the scenes of the street and hideouts stay as they are. Not needed with `bare_map`, where nothing of the old land starts anyway. Best used with a save with the story finished (100 %). |
| `clean` | `ATLASVI_LOADER_CLEAN` | `1` (or the line `S clean 1` in the map's list), together with `bare_map`: nothing of the old land comes into being. Its scripts never start and its places are hidden from the first moment on, where `bare_map` alone lets the game begin as always and keeps everything away once the player has arrived. Best used with a save with the story finished (100 %). |
| `story_note` | `ATLASVI_LOADER_STORY_NOTE` | a file's path, used with `missions` or `clean`: the Loader writes `story=<per cent>` there as soon as the game says how far the save's story is (about 25 s after the start, again when it changes). It also logs the number and sends the event `atlasvi:story` (`{"percent":N}`). The Loader refuses nothing itself; whoever started the game may read the file. |
| `old_sounds` | `ATLASVI_LOADER_OLD_SOUNDS` | With `bare_map` the old land's own sounds stay away: its about eleven thousand sound areas (far traffic, motors, voices, machines at their old places) are switched off with the game's own switch, and the far police sirens too. The sea, the weather and everything that is on the map itself (cars, weapons, things placed later) sound as always. `on` keeps the old land's sounds. |
| `pools` | `ATLASVI_LOADER_POOLS` | a folder with ground pictures in the map's own colours; optional |
| `places` | `ATLASVI_LOADER_PLACES` | a file to write every placement file with its two boxes into; for looking things up, optional |

```ini
list = ..\mods\mymap\heights.txt
bare_map = 1
```

A path in the ini file may begin at the plugin's own folder, as here.

Beside the list may lie `vehicles.txt`, the places where vehicles are allowed (`plugin/allowed.hpp` says how it is written), and the folder `stream` with the map's loose files, which are looked over ahead of the game so that it starts sooner.

## The list

One thing a line, `#` starts a remark. All file numbers have 16 hexadecimal digits.

| line | meaning |
|---|---|
| `m <number>` / `b <number>` / `R <number>` | a placement file / a solid / a file of any other kind that is left out |
| `B <number> <low> <high>` | new heights of a solid |
| `M <number> <low> <high> <low> <high>` | new heights of a placement file: where it is wanted from, what stands there |
| `P <number> <12 numbers>` | a placement file that stands somewhere else now: both boxes, low corner and high corner each |
| `Q <number> <6 numbers>` | the same for a solid: its one box |
| `T <number>` | a changed 3D file that keeps the pictures its pack lists for it |
| `V <number> [<number> ...]` | a changed 3D file with exactly these pictures |
| `U <number>` | a picture every changed 3D file may use |
| `K <west> <south> <east> <north>` | the land of the map: placement files outside of it are never wanted |
| `A <x> <y>` | the next corner of a part of the old land that stays as it was |
| `W <squares>` | the grid of the sea lies so many squares of 512 m farther east |
| `Z <zoom>` | how far the big map zooms out |
| `G <west> <south> <east> <north>` | where the middle of the big map may go |
| `E <west> <south> <width> <height> <metres>` | the part of the world the map's fog lies on, and how far round oneself it lifts (0: as the game has it) |
| `F <place, hex> <number>` | a picture setting of the game that is held at this value |

## Events

VISE's events, with the words of its Luau scripts: `vise.events.emit(name, table)` and `vise.events.on(name, fn)`.

| event | direction | what for |
|---|---|---|
| `atlasvi:bare` | to the plugin | the player stands in the map now: from here on no scene of the old land is started. Without it the plugin finds out by itself, some seconds later |
| `atlasvi:cars` `{list}` | from the plugin | handles of vehicles that do not belong here, 32 hexadecimal digits each; the map's script puts them away |
| `atlasvi:border` `{on, west, south, east, north, zoom}` | to the plugin | another border of the big map, from the next time it is opened; `{on = 0}`: the map's own again |
| `atlasvi:swap` `{folder, lines}` | to the plugin | exchange these files of the running map (`plugin/live_swap.hpp`) |
| `atlasvi:swapped` `{files, left, lists, ms, error}` | from the plugin | the exchange is over; `left`: files something still holds; `error`: empty when all went well |

## The files

`plugin/atlasvi_loader.cpp` is the way in and the part that works while the game starts. `plugin/bare_map.inl` is the part that works while it runs. `plugin/no_missions.hpp` and `plugin/no_missions.inl` are the old land without its missions, and `plugin/mission_names.hpp` is the list they go by: the numbers of the game's programs that are a mission or lead into one, no names. Each `.hpp` beside them is one small thing of its own and says at its top what it is good for.

## Building and testing

Visual Studio 2022 with C++ is needed.

```
build.cmd plugin test
out\plugin_test.exe
```

The first makes `out\AtlasVILoader.asi`, which goes into VISE's `plugins` folder. The second runs the plugin's functions against a made-up game and needs no game.

`include/vise.h` belongs to VISE and is used under its licence, which lies beside it.
