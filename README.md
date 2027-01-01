![AtlasVI: build your own islands, right in the game](pictures/banner.jpg)

**Fluxer server:** [midnightswan.dev/fluxer](https://midnightswan.dev/fluxer). You find me there as `jazzuu#3473`

**What's new:** [Changelog](CHANGELOG.md)

# AtlasVI

An island editor inside GTA VI (Xbox build 1.0.2.1, played on PC through a port, such as Vodka Continued, VODKA, Suspect or coroq). You fly over your map and shape the ground, draw roads and place things, and you see it in the game right away.

> [!NOTE]
> **No controller support.** You build and play with keyboard and mouse. Controller support might come later.
>
> **[The AtlasVI wiki](https://midnightswan.dev/atlasvi/)** explains every tool and setting, with pictures and a search.
>
> **Questions, ideas or a map to show?** Come to [Midnight Swan](https://midnightswan.dev/fluxer) on Fluxer. It is for every mod I make, not just AtlasVI.

> [!IMPORTANT]
> **AtlasVI is not perfect, and there may be quite a few bugs.** It is a hobby project that is still growing. Things can look wrong, stop working or crash the game. Save often, and keep a copy of any map you care about.
>
> Found a bug? Please open an issue and say what you did, what happened and which port and graphics card you use. The notes of each game are in the folder `door\logs`. They can contain your Windows user name, so look through them before you post them.

**No game files are shared in any of my mods.** You need a legal copy of the game's files.

![A wide bay with a sandy beach and grassy hills, seen from above](pictures/bay.jpg)

## Which ports it was tested on

A port is the program that runs the game on your PC. We tested AtlasVI with these:

| Port | With VISE | How it went | Can AtlasVI's launcher start it? |
| --- | --- | --- | --- |
| [Vodka Continued 1.1.3 and 1.1.2](https://git.gtahub.st/ClemEsBot1/vodka-continued/releases) | 1.2.2, 1.2.1 and 1.2.0 (1.1.2: 1.2.0 and 0.9.7) | Works: every tool, roads, whole houses, Save and Build, and AtlasVI Travel | Yes |
| VODKA 0.8.1 | 1.2.1, 1.2.0 and 0.9.7 | Works, AtlasVI was made with it | Yes |
| Suspect 2.4.0 | 0.9.7 | Works: every tool, roads, whole houses and Save. We copied AtlasVI's files into the port ourselves and started it without the launcher | Not yet |
| coroq 1.5.1 | 0.9.7 | Works: every tool, roads, whole houses and Save, but fewer things show at once. We copied AtlasVI's files into the port ourselves and started it without the launcher | Not yet |
| Any other port | - | We have not tried it | No |

All of them with game build 1.0.2.1, on one PC with an NVIDIA RTX 4090. The long tests of every tool were made with VISE 0.9.7; with 1.2.0, 1.2.1 and 1.2.2 we tried the most important things again. We have not tried an AMD card yet.

## What it does

| Page | What you can do there |
| --- | --- |
| **Terrain** | Raise, lower, smooth, flatten, slope and roughen the land, grow a new island out of the sea, or put down a whole mountain with one click: sharp peak, long ridge, broad mountain or volcano, sized in every direction. Land can be up to 4,500 m high. Steep sides turn into rock by themselves; you choose how steep, and which rock. Hold Alt and click to take a height, then flatten other places to it. |
| **Paint** | Paint golden sand, mossy sand, fresh grass, jungle leaves or one of six kinds of rock on the ground, with more or less variation, or take your paint away again. |
| **Plants** | Paint trees, bushes and flowers with a brush: 15 are ready, and you can put together your own. **Grow forests** fills everything you painted with jungle leaves with trees. A map takes up to 1,000,000 plants. |
| **Water** | Fill a hollow with water or dig a lake, also high up in the hills, and swim and dive in it. Paint the color of the waves, from turquoise to rose, waves of your own and calm water, all with a brush. An overlay shows where you painted. |
| **Roads** | Draw paths, streets, highways, one-way roads and ramps in seven surfaces (asphalt, worn asphalt, concrete, brick, cobblestone, gravel and dirt), straight, as a bend or as a long curve, on the ground, as bridges or through hills as tunnels, with roundabouts, turning circles and sidewalks. Two roads that meet run into each other in a smooth curve, more of them become a crossing. Raise or lower a picked road and the land comes along. Lowered into a hill it becomes a tunnel, square or round, 7 to 12 m high, with sidewalks if you want them. Bridges stand on square, rounded or round pillars, and you choose how big they are and how far apart. Pick roads with the hand tool, bend them, raise them, upgrade them or a part of them, or take them away. Every tool remembers its own settings. |
| **Library** | Place about 18,000 things from the game in 13 groups, one by one or in a row along a road. 118 of them are whole houses, 25 with furnished rooms to walk into, and 209 are big buildings such as skyscrapers, hospitals and churches. Three stone footbridges and 23 rock arches to drive through are our own. Each thing has a real photo and a name you can search for. The **Catalog** shows every building of the game, about 10,000 more: tick the ones you like, press **Get**, and AtlasVI takes them out of your own copy of the game. Pick several things at once and move, turn or raise them. |
| **Theme** | Pick the light and colors of your map, from Tropical to Winter Wonderland, or mix your own. |
| **Player** | Your character: who you are, noclip, invincible, invisible, run speed, no police, nobody notices you and more. |
| **Settings** | Size and colors of the menus (Lagoon, Sunset or Neon night), where the menus stand and how see-through they are, kilometers or miles, camera sensitivity, time of day, map border, fog on the big map, phone popups, idle view and keybinds. Click the left edge of a setting, or press the mouse wheel on it, to put it under **Favorites**, where you can drag them into your own order. |

The houses and names come out of the game, so they are not in the download. The launcher makes them on your own PC, out of your own copy: that is the button **Fill the Library**. The photos are ours, taken in the game, and come with the download: that is why it is about 290 MB.

We have not looked at each of the Library's 18,000 things yet, so some may look odd when they stand alone.

| | |
| --- | --- |
| ![A sandy beach with small waves and a grassy hill](pictures/beach.jpg) | ![An island in the shape of a horseshoe with a pink spot in its lagoon](pictures/lagoon.jpg) |
| ![A highway goes into a cliff at dusk. The lamps of its tunnel light the road](pictures/tunnel.jpg) | ![A road by the sea runs through an arch of rock](pictures/arch.jpg) |

![The editor on a volcano island: a highway goes into a lit tunnel, the road tools are at the bottom](pictures/editor.jpg)

These pictures show our own test maps in the game. The maps themselves are not in here.

### The launcher

AtlasVI has a launcher of its own. You make your maps there and open them:

- **Maps** shows all your maps, each with a picture drawn from its own land. Pick one and press **Open**. Right-click a map to sort the list, show its folder or delete it (it goes to the Recycle Bin).
- **New map** asks for a name and how big your map should be. Start with the open sea or with an island: eight kinds, from Tropical to Fjords, made anew for you each time. It can be 1 to 16 km long. You see it on a little map first, **Roll again** shows another one, and two arrows bring back the ones before. Every island has a few rock arches of its own.
- **Settings** has the places of the game, your port, its saves, your maps and OpenRage. The launcher finds the first three by itself when it can. You can also pick the colors (Lagoon, Sunset or Neon night) and kilometers or miles there. Both count for the editor in the game too, and the logo and the icon of the launcher change with the colors. For the icon the launcher swaps its own file for the same one with other icon pictures in it; the old file lies in the folder `door` until the next start.
- **Keybinds** has the editor's keys. Click one and press the new one.

![Four pages of the launcher. Maps: a list of maps, a picture of the chosen island and the button Open. New map: a volcano island seen from above, eight kinds of islands to choose from, its size and a name. Settings: the places of the game, the port, its saves, the maps folder and OpenRage. Keybinds: every key of the editor with a button to change it](pictures/launcher.jpg)

The maps and folders in the picture are made up, they are only examples.

### Installing it

You need:

- your own legal copy of the game, build 1.0.2.1
- a port with the game running in it: [Vodka Continued 1.1.3](https://git.gtahub.st/ClemEsBot1/vodka-continued/releases), VODKA 0.8.1, Suspect 2.4.0 or coroq 1.5.1. Get Vodka Continued only from that page: its makers warn of a fake website that uses its name and spreads malware. Vodka Continued and VODKA are the easy way, because AtlasVI's launcher can start them. It can't start Suspect and coroq yet: there you have to copy AtlasVI's files into the port yourself. A launcher that starts them too comes later.
- a save in that port. Start the game with it once, answer its first questions and play until the prologue is over and you can walk around freely. **We don't recommend a save from the prologue:** it works, but it looks messy.
- [VISE 1.2.2](https://github.com/letilav0/VISE/releases/tag/v1.2.2) in that port. Older ones (1.2.1, 1.2.0, 0.9.7) work too, but Windows Defender can take a file of them away. Other versions of the port or of VISE may work, but we haven't tried them.
- [Python](https://www.python.org) 3.10 or newer. It runs the tools that make the open sea, fill the Library and build your land.
- [OpenRage](https://github.com/openragee/openrage), unpacked anywhere. The launcher uses it to take what it needs out of your own game.
- a drive with the NTFS file system and about 10 GB of free room (about 7 GB of it stays in use), more for big maps

Then:

1. Download the newest release and unpack it into a folder of its own, for example `D:\AtlasVI`. Not into the folder of the game or of your port.
2. Start `AtlasVI Launcher.exe` and look at **Settings**: it has to know where the game, your port, its saves and OpenRage are.
3. Press **Make my Empty Canvas**. That is the open sea every new map starts with, made out of your own game. You only need it once.
4. Press **Fill the Library**. That makes the whole houses, the small pictures, the names and what makes your roads solid, also out of your own game. AtlasVI works without it too, but then those things stay empty and roads are only pictures.
5. Press **New map** and give your map a name, then press **Open** and start building. The first start also makes AtlasVI's own copy of your port, about 600 MB, without your other mods. If you change to another port later, choose its folder in **Settings**, and AtlasVI takes a copy of that one.

Steps 3 and 4 took 3 to 5 minutes together on our PC. [The first start, step by step](FIRST-START.md) shows how long each part took, and on what kind of PC.

Your game, your port and your saves are only read. AtlasVI plays with a copy of your save.

### Opening a map

Pick a map in the launcher and press Open. The game sometimes stops at a dark screen with "Account Picker" in the corner. AtlasVI passes it by itself; if it does not, click on the game and press Enter.

> [!NOTE]
> **Loading a map can take several minutes, so give it time.** A big map can take 5 minutes or more. The game has not frozen, even if nothing seems to happen for a while.

Once you stand on your map, press B to open AtlasVI, and B again to go back to the game. B does nothing while the game is still bringing you to your map.

Good to know:

- **AtlasVI needs keyboard and mouse.** There is no controller support, but it might come later.
- **Save makes your land real.** It saves your plan and builds what you changed, without closing the game. A new hill took about 8 seconds on our test world. Then you can walk on it.
- **Leaving the editor saves too**, and builds in the same way.
- **Frame generation is off while you build**, because it makes the menus blink. F10 turns it on again for that one game. Your own setting stays as it is, and AtlasVI Travel uses it.
- **Nobody chases you while you build.** There are no wanted stars as long as the editor is open.
- **The game's own map follows after a restart.** New land and roads show up on it the next time you open your map. After a very big build, close and open your map once too, so everything shows.
- **Close the game asks first** if you have changed something: Save and quit, Quit without saving, or Cancel. Without saving, you get back the plan of your last Save, and what you left out is kept in the folder `left out` beside your plan until the next time you quit that way.
- Your plan also saves itself about a minute after a change, and Ctrl+Z undoes a step. The last ten saves are kept in the folder `saves` beside your plan.
- **Things and roads are solid.** You can walk through a house, stand on its porch and drive over your bridges; plants, wires and a few other things let you through. The solid part of the roads is made together with the Library: before you press **Fill the Library** (or **Update the Library** after an older version), a road is only a picture.
- **Your own save is safe.** AtlasVI plays on a copy of it, and the copy is removed when the game closes. Nothing you do on the map goes into your story.
- **Your other mods stay out** of the game while you use AtlasVI. They are back the next time you start the game the usual way.

### AtlasVI Travel

A small extra plugin for people who only want to play on a finished map. It goes into the port you play with, not into AtlasVI. When you start your port, it asks **"Where do you want to go?"**:

- **Leonida** goes on with your story, with your own save.
- **A map** closes the port and opens that map without the editor. You play with a copy of your save, so your story stays as it is.
- **Another map** opens your maps folder, so you can pick a map somebody gave you. It stays in the list after that.

![AtlasVI Travel asks where you want to go: Leonida, two maps or another map](pictures/travel.jpg)

To install it, put `AtlasVITravel.asi` into the folder `plugins` of your port. Start the port once, then write the folder of AtlasVI behind `atlasvi=` in `AtlasVITravel.ini`, which lies beside the plugin. In the same file, `start_in=Leonida` or `start_in=` with the name of a map stops the question, and a `0` behind the name of a map takes it off the screen.

This is the first version. A better one comes later.

### Keys

| Key | What it does |
| --- | --- |
| B | Open and close AtlasVI |
| W A S D, Q, E | Fly (Shift: faster) |
| Right mouse button | Look around |
| Left mouse button | Use the tool |
| Mouse wheel | Brush size; in the Library: push the thing away or pull it closer |
| Q, E with a thing in your hand | Turn it |
| R, F (or Page Up, Page Down) | Raise or lower a road or a thing. On a road that goes over a hill, F makes a tunnel |
| Alt + F | Push a thing into the ground, the land stays as it is |
| Left, Right | In the Library: one back, next one |
| Up, Down, Enter | Go through an open list and take what is marked |
| 1 to 7, or click it | Choose a tool |
| Shift + 1 to 6, Ctrl + 1 to 6 | Kind of road, surface |
| Alt + drag with Remove | Wipe away every road and thing the mouse touches |
| Tab | Next page |
| Esc | Let go, then a menu: go on, save and leave the editor, or close the game |
| Ctrl+Z, Ctrl+Shift+Z | Undo, redo |
| Ctrl+S | Save and build |
| Ctrl+F | On the page Roads: put the picked road on the ground |
| O | Noclip: Space goes up, Ctrl goes down |
| H | Hide or show the cars you called |

The button **Hints** at the top shows the keys for the page you are on. You can change most of them under **Settings > Keybinds**, in the launcher too: a keybind can be one, two or three buttons, for example Ctrl + Alt + C, and Backspace clears it. More things can have a key there, such as going straight to a page; they have none at first.

## What is in here

| Folder | What it holds |
| --- | --- |
| `source\plugin` | The editor, a VISE plugin in C++ |
| `source\travel` | AtlasVI Travel, a small VISE plugin in C++; its screen is in the launcher |
| `source\launcher` | The launcher's window in C#, and the scripts that draw its pictures |
| `source\tests` | The editor's tests, which run without the game |
| `source\tools` | Two scripts that make the Library's lists |
| `source\loader` | AtlasVI Loader, the VISE plugin that starts the game on a map, in C++ |
| `source\clear-air` | ClearAir, a small VISE plugin in C++ that keeps the smoke, flies and little scenes of the old map away from yours |
| `source\builder` | The builder in Python and C++: it turns your plan into real ground, sea and map |
| `Building Kit\Canvas tools` | The tools that make the open sea and its ground out of your own game |
| `Building Kit\Library tools` | The tools that make the houses, small pictures and names of the Library out of your own game |
| `door\atlas.ps1` | The script that puts a map in place and starts the game |
| `Building Kit\Assets` | The Library's lists: only numbers and sizes of things that are in the game |

The game, finished maps, models and saves are not in here, and neither is anything the tools make out of your game. Please never share those files.

## Building it

You need Windows 10 or later and Visual Studio 2022 with the C++ tools.

```text
source\build.cmd                    makes source\out\IslandSculptor.asi and AtlasVITravel.asi
source\loader\build.cmd plugin      makes source\loader\out\AtlasVILoader.asi
source\clear-air\build.cmd          makes source\clear-air\out\ClearAir.asi
source\builder\fast\build.cmd       makes source\builder\fast\fast.dll
source\launcher\build.cmd           makes "AtlasVI Launcher.exe"
source\tests\test.cmd <folder>      runs the editor's tests and writes into that folder
```

The plugin only works with game build 1.0.2.1. We tested it in Vodka Continued 1.1.3 and 1.1.2, VODKA 0.8.1, Suspect 2.4.0 and coroq 1.5.1. The table under [Which ports it was tested on](#which-ports-it-was-tested-on) says with which VISE.

## A map

A map is a folder with a `map.ini`. Paths without a drive letter count from that folder.

```ini
name=New Island
; the world's files
world=world
; Luau scripts that belong to the map
scripts=scripts
; how deep the sea is where there is no land; heights=<file> for a map with land
floor=-60
x0=-6144
y0=-5120
width=16384
height=12288
tiles=tiles.bin
; where the editor saves your plan
edits=work
```

The editor saves a plan (`plan.json`, `terrain.bin` and `paint.bin`) in the `edits` folder. If you want to read or write one with a tool of your own: [what a saved plan looks like](FORMAT.md). The launcher never opens anything inside `Building Kit`, so the ground there stays as it is: every new map gets its own copy.

### Map sizes

A map does not have to be as big as Leonida, or have the same shape. We built a test world with another size and shape, and it works in the game. For comparison, this is how big Leonida is:

| What | Leonida |
| --- | --- |
| Built ground, with sea floor near the coast | about 183 km² |
| Whole area, open sea included | 14.9 x 19.3 km to play in |
| Border line on the big map | 16.4 x 18.4 km |
| How far the big map can be moved | 17.4 x 23.0 km |
| Big map zoomed all the way out | 10.7 km across |

You can make a map that is wider than Leonida, with more sea around it.

**How far we have tested:** we stood about 20 km outside Leonida for 5 minutes and flew about 25 km out, and never met a wall. AtlasVI's own Open Horizon, which is in the editor and in AtlasVI Travel, lifts the game's normal map limit, like the mod [ViceUnbound](https://github.com/paulohenriquekavasouza/viceunbound) does: with either of them we went about 32 km out in every direction. By its code, the game has a hard end about 32.7 km from the middle, to each side.

More details, and how sure we are of each number: [Facts and limits](FACTS.md).

> [!WARNING]
> **A new map can be up to 24.6 x 24.6 km.** The usual size is 16.4 x 12.3 km. The first map that is bigger needs about 3 GB on your disk, once: the ground for all your big maps. The bigger a map is, the longer it takes to load and the more room it needs. A map can have 59,000 files for now, AtlasVI tells you before it gets too big. Make copies of your work.

### Disk space

> [!IMPORTANT]
> **Building needs a lot of room.** The ground needs about 5 GB, and every piece you build comes on top. A world as big and detailed as our test world, with many steps outside of AtlasVI, took about 230 GB.

These sizes are estimates, based on our test world. Yours can be smaller or bigger:

| What | Estimated room |
| --- | --- |
| The ground for all your maps, made once | about 5 GB |
| The Library, filled once: whole houses, big buildings, pictures and names | about 2.2 GB (and up to 4.6 GB for a moment while it is made) |
| A new map, still empty | almost nothing, it shares its files with the ground |
| A big finished map | about 40 GB (more than half of it ground pictures) |
| Files unpacked from the game to build a big world by hand | about 90 GB |
| Everything made along the way for it | about 100 GB |

Small maps need much less. Drawing and saving a plan in AtlasVI takes hardly any room: it is the building that fills the disk.

## What's coming

Ideas we want to work on next, without dates and in no fixed order:

- a **Finished** check mark: only a map you have marked as finished can be reached from the game you normally play
- a launcher that starts more ports, Suspect and coroq first
- template maps, for everyone who doesn't want to start from scratch
- colors of your own for the menus
- bigger maps
- choosing the weather and how time runs
- changing to any other map without a new start of the game
- seasons
- maybe controller support

## Adding to the Library

See [HOW TO ADD.txt](Building%20Kit/Assets/HOW%20TO%20ADD.txt).

## Credits

AtlasVI stands on the work of others. Thank you!

| Project | By | What it does for AtlasVI |
| --- | --- | --- |
| [ViceUnbound](https://github.com/paulohenriquekavasouza/viceunbound) (MIT) | paulohenriquekavasouza | The original that lifts the game's map limit and height limit. AtlasVI has its own version of this built in, called Open Horizon, and we found the right places in the game thanks to ViceUnbound, so you don't need to install it. If you like the idea, you can support its author on their page. |
| [VISE](https://github.com/letilav0/VISE) | letilav0 and contributors | Loads AtlasVI into the game: its plugins, scripts, menus and the files of a map. |
| VODKA | skuza and contributors | Makes the game run on PC. |
| [Vodka Continued](https://git.gtahub.st/ClemEsBot1/vodka-continued) | ClemEsBot1 and contributors | Carries VODKA on. |

## License

AtlasVI is under the [GNU General Public License v3](LICENSE). `source\include\vise.h` belongs to VISE and has [its own license](source/include/VISE-LICENSE.txt), and `source\plugin\limits.inl` builds on [ViceUnbound](source/include/VICEUNBOUND-LICENSE.txt) (MIT).

Made with the help of Claude, an AI by Anthropic. AtlasVI is a fan project and has nothing to do with Rockstar Games or Take-Two Interactive.
