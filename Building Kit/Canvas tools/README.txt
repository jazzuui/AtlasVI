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
  It also makes the ground's four pictures in fresher colours (grass, leaves, sand, sand with moss), out of your own copy of the game, and the blank pieces for roads.
  For the pictures it writes two small files into the folder game of AtlasVI: Windows says each of them is almost 2 GB big, but it takes only 0.1 MB.
  Please don't copy them to another place, there they would really get that big.

A better look for a ground you have already
  python better_ground.py "<a new folder>" "<paths.ini>"
  Grounds made before AtlasVI 1.15 have coarser grass and paler colours. This makes the new look in a few seconds: two files for the ground and the four pictures.
  AtlasVI does it by itself: "Update the Library" gives it to the ground for new maps, and a right click on a map, "Better ground", to that map. Your land stays as it is.

A clean canvas
  Add --clean to either line. An Empty Canvas lets the game bring the old land's things along and keeps them out of sight;
  on a clean one they do not come into being at all: no script of the old land ever starts, its places have no icons,
  and the big map's lists of its shops and houses are empty. It needs AtlasVI Loader 1.1.0 or newer.
  Best used with a save with the story finished (100 %).

The sizes
  A new canvas is as big as the game's own land. If you want another size, change the numbers in sizes.txt before you make one;
  the file says what each number means. In a finished canvas the same sizes stand in world\heights.txt.

It takes less than a minute. If something is missing it says so, and leaves nothing half-finished behind.
Playing the canvas also needs VODKA, VISE and two plugins of AtlasVI, AtlasVI Loader and ClearAir; those are not made here.
The game lets you die after about 15 seconds far out at sea. AtlasVI lifts that limit itself. If you play the canvas without AtlasVI,
use the mod ViceUnbound for it.
Credit: the original of this idea is ViceUnbound by paulohenriquekavasouza (MIT licence).
