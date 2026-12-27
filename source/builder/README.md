# The builder

Turns what the editor draws into real ground, sea and map. AtlasVI starts it with the Build button, and while the ground is made (Building Kit\Canvas tools\make_ground.py).
Needs Python 3.10 or newer, no other packages.

| File | What it does |
|---|---|
| `live_build.py <plan> <world> <out>` | the Build button: strokes become ground, solid ground, sea and map, and go into the world |
| `map_swap.py <world> <world to come> <out>` | another map while the game runs |
| `ground.py` | once: the flat sea bed of 16.4 x 12.3 km, out of the game's own lists |
| `moulds.py` | once: the moulds of a ground piece, out of four files of the game |
| `pieces.py` | one piece of ground, one file of them |
| `coast.py` | shallows, depth, calm water, beach waves |
| `mapart.py` | new land on the corner map and the big map |
| `sea\sea_live.py <world> <out>` | shows calm, coloured and rough places in the sea while the game runs, without a build |
| `roads.py` | once: 88 blank pieces that the editor bends into roads |
| `place.py` | puts built files into a world and takes them back |
| `formats.py` | the game's file forms |
| `fast\` | the quick part in C++ (`build.cmd` makes `fast.dll`) |

What is made out of the player's own game stays on their PC: the moulds lie in the world's folder `ground`, the originals of changed files in `before-edits`, the built plan in `built`.
