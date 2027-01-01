Library tools: fill AtlasVI's Library out of your own game
=========================================================

The lists of the Library hold only numbers and sizes. What can't be shared, these three tools make on your PC, out of your own copy of the game:

  make_houses.py    118 whole houses, 25 of them with rooms to walk into, and 210 big buildings (skyscrapers, public buildings, shops, piers), for the folder Building Kit\House pieces
  make_pictures.py  a small picture and a name for everything in the Library, for the folder Building Kit\Assets
  make_plants.py    three empty lists that the page Plants fills with your trees, for the folder Building Kit\Plant lists

The game is only read, never changed. No file of the game is in here, and none may be shared: keep what the tools make to yourself.

AtlasVI's launcher does all of it with one button, "Fill the Library". It is there until the Library is full, and again when a new version of AtlasVI has more things.

You need
  - your own copy of the game, version 1.0.2.1
  - Python 3.10 or newer (python.org)
  - OpenRage (github.com/openragee/openrage), unpacked anywhere
  - the file fast.dll in source\builder\fast, which is in every download of AtlasVI
  - 5 GB of free room while they work; about 2.2 GB of it stays

By hand, with a paths.ini as in Canvas tools\README.txt:
  python make_houses.py "<a new folder>" "<paths.ini>"
  python make_pictures.py "<a new folder>" "<paths.ini>"
  python make_plants.py "<a new folder>" "<paths.ini>"

What the other files are
  houses.plan  which pieces of the game a house or a big building is put together from: numbers, and the names of the packs these pieces are in
  packs.txt    the packs of the game with the things of the Library
  photo.py     reads the game's models and pictures; source\builder\fast\photo.cpp draws them
  catalog.plan the same for every building of the catalog
  get_buildings.py  takes the buildings you picked in the catalog out of your own game
  solids.py    makes the walls and floors of the houses solid

The small pictures show a thing as it lies in its file, and the game gives many things their color later. So a colored wall can be white here. So nearly everything has a real photo instead, taken in the game for AtlasVI: Assets\photos.pic, only in the download.
