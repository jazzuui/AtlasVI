Canvas tools: make your own Empty Canvas
========================================

An Empty Canvas is open sea and nothing else: the place where a new map begins. These tools make one on your PC, out of your own copy of the game.
The game is only read, never changed. No file of the game is in here, and none may be shared: keep the canvas you make to yourself.

You need
  - your own copy of the game, version 1.0.2.1
  - Python 3.10 or newer (python.org)
  - OpenRage (github.com/openragee/openrage), unpacked anywhere
  - about 1.5 GB of free room; 660 MB of it stays

Tell the tools where things are, in the file paths.ini:
  [game]
  path=<the full path of game_scarlett_master.exe>
  [openrage]
  folder=<the folder with openrage-cli.exe in it>

Then
  python make_canvas.py "<a new folder>" "<paths.ini>"

The ground for AtlasVI
  python make_ground.py "<a new folder>" "<paths.ini>"
  makes open sea with a sea bed under it, 16.4 x 12.3 km, that AtlasVI raises into land you can walk on. AtlasVI starts this by itself.
  It takes about half a minute and 5 GB, and the folder must lie on the same drive as your maps: every new map shares its files and costs almost no room.
  It needs the folder source\builder of AtlasVI.
  It also makes the green leaves for the ground and the blank pieces for roads. For the leaves it writes one small file into the folder game of AtlasVI: Windows
  says that file is 1.9 GB big, but it takes only 0.1 MB. Please don't copy it to another place, there it would really get that big.

The sizes
  A new canvas is as big as the game's own land. If you want another size, change the numbers in sizes.txt before you make one;
  the file says what each number means. In a finished canvas the same sizes stand in world\heights.txt.

It takes less than a minute. If something is missing it says so, and leaves nothing half-finished behind.
Playing the canvas also needs VODKA, VISE and two plugins of AtlasVI, AtlasVI Loader and ClearAir; those are not made here.
The game lets you die after about 15 seconds far out at sea. AtlasVI lifts that limit itself. If you play the canvas without AtlasVI,
use the mod ViceUnbound for it.
Credit: the original of this idea is ViceUnbound by paulohenriquekavasouza (MIT licence).
