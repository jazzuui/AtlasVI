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
| `old_sounds` | `ATLASVI_LOADER_OLD_SOUNDS` | With `bare_map` the old land's own sounds stay away: its sound areas (far traffic, motors, voices, machines, the music of bars and clubs, each at its old place; all 11,351 of the game's own list since 1.2.1, before that 366 were missed) are switched off with the game's own switch, and the far police sirens too. The sea, the weather and everything that is on the map itself (cars, weapons, things placed later) sound as always. Since 1.2.2 the 588 shore lines of the old land are not loaded either: water along its old coasts, rivers and pools, which was heard on dry land. `on` keeps the old land's sounds. |
| `pools` | `ATLASVI_LOADER_POOLS` | a folder with ground pictures in the map's own colours; optional |
| `more` | `ATLASVI_LOADER_MORE` | the map's second folder of loose files, for a map with more files than the game's reader of loose files holds (see "Big maps"). Not given: the folder beside the map's folder that is called like it with `.more` at its end (`mymap.more` beside `mymap`), if there is one |
| `more_room` | `ATLASVI_LOADER_MORE_ROOM` | `off`: the game's stores for files keep the size the game gives them (see "Big maps") |
| `places` | `ATLASVI_LOADER_PLACES` | a file to write every placement file with its two boxes into; for looking things up, optional |

```ini
list = ..\mods\mymap\heights.txt
bare_map = 1
```

A path in the ini file may begin at the plugin's own folder, as here.

Beside the list may lie `vehicles.txt`, the places where vehicles are allowed (`plugin/allowed.hpp` says how it is written), and the folder `stream` with the map's loose files, which are looked over ahead of the game so that it starts sooner.

## Big maps

The game has two limits on how many files a map can bring, and the Loader lifts both while the game starts. Nothing is changed on the disk.

**Places for files.** The game keeps a store for each kind of file, with a fixed number of places. The store for sets of 3D pieces (`.zdd`: all ground of a map) has 52,700, and the game's own files take 33,170 of them, so a map could bring 19,530 new ground files and no more. A file that finds no place is simply not there in the game, which shows as a hole in the land. The store for sets of pictures (`.ztd`) has 9,000 places with 8,025 free, the one for heights of the land (`.zhdat`) 1,500, of which a map of the usual size takes 1,476. With a list, the Loader asks for more places in four stores. Each gets as many more as the map's two folders hold files of its kind, and room for what building adds while the game runs: 60,000 for `.zdd`, 20,000 for `.ztd`, 3,000 each for `.zhdat` and `.ztyp`; at most 524,288, 60,000, 20,000 and 10,000 more. A place costs 8 bytes of the game's memory for stores: a map of the usual size takes 0.8 MB, a map with a full second folder 5 MB. The game has that to spare (it also starts with a `.zdd` store of 4.15 million places, nearly the most a store can count). Solids (`.zbn`), single 3D pieces (`.zdr`) and placement files (`.zmap`) have room for 90,000 and more new files as the game makes them. A file that takes the place of one of the game's own needs no new place. `more_room = off` leaves the stores as they are.

**Sets of loose files.** The game's reader of loose files holds 65,535 files. Its own loose files (about 5,700) and everything in the map's folder `stream` share them; in practice a map's `stream` should stay under 59,000 files, where AtlasVI's builder stops. What goes beyond that lies in the map's second folder, and the Loader signs those files in through further sets of loose files beside the game's own, 65,000 to a set. A map may bring 524,288 loose files in all, both folders together: the number VISE's own setting for its folder ends at. Files beyond that are left out and the log says how many. (The game itself gives up near 1.4 million loose files, when its memory is used up.)

Rules for the second folder:

- Only `.zdd`, `.ztd`, `.zbn` and `.zdr` files; anything else in it is left out and counted in the log. Placement files, lists of kinds and plain files (`.zmap`, `.ztyp`, `.zhdat`, `.zmt`) belong into `stream`.
- Only new files. A file that takes the place of one of the game's own belongs into `stream`, where VISE exchanges it while the packs are opened. From the second folder such a file is still exchanged when the game has not loaded its own yet, and counted as "too late" when it has.
- No sub-folders.
- It never lies inside the map's folder. VISE reads everything in there but `stream` as files that stand in for the game's own, and stops reading at 65,536 files, so the map's real ones could be left out.

The files are signed in when the game's scripts begin to run, some thousand files a second (what takes the time is Windows looking each file over when it is opened for the first time), with most of every tick while the player sees no world (loading picture, black picture), and a little of every tick otherwise. Helpers open each file shortly before the game does, as for `stream`. The map's start script keeps its black picture up until all files are in (events `atlasvi:more` and `atlasvi:covered`, below).

Changed 3D files of the second folder get their pictures like those in `stream` (`T`, `V` and `U` lines of the list).

How the two limits work and how they are lifted: `plugin/more_files.inl` says it in detail.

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
| `atlasvi:more` `{left, all}` | from the plugin | the files of the map's second folder are being signed in: so many are left, of so many. Twice a second, and once with `left = 0` at the end |
| `atlasvi:covered` `{on}` | to the plugin | the map's script has put its black picture up (`on = true`) or taken it away. While it is up, signing in takes most of every tick |

## The files

`plugin/atlasvi_loader.cpp` is the way in and the part that works while the game starts. `plugin/bare_map.inl` is the part that works while it runs. `plugin/more_files.inl` is the room for big maps: more places in the game's stores and further sets of loose files. `plugin/no_missions.hpp` and `plugin/no_missions.inl` are the old land without its missions, and `plugin/mission_names.hpp` is the list they go by: the numbers of the game's programs that are a mission or lead into one, no names. Each `.hpp` beside them is one small thing of its own and says at its top what it is good for.

## Building and testing

Visual Studio 2022 with C++ is needed.

```
build.cmd plugin test
out\plugin_test.exe
```

The first makes `out\AtlasVILoader.asi`, which goes into VISE's `plugins` folder. The second runs the plugin's functions against a made-up game and needs no game.

`include/vise.h` belongs to VISE and is used under its licence, which lies beside it.
