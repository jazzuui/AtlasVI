# Facts and limits

The details behind the readme, for when somebody asks. Everything here is about game build 1.0.2.1.

How sure we are:

- **Tested**: we saw it in the game.
- **Code**: it is written in the game's or a program's code.
- **Measured**: counted or measured from files.
- **Not tested**: we think so, but nobody has tried it.

## How far things can be from the middle of the world

| What | Limit | How sure |
| --- | --- | --- |
| Things and people placed live, as the editor does it | less than 32,768 m to each side, objects also less than 2,700 m in height. The game refuses anything else | Code |
| The game's own hard end | 32,768 m to each side, 1,700 m down and 2,700 m up. The same box is used in 10 places of the game, so most likely it counts for everything. To the sides we saw it: a player can be put at 32,700 m, but not at 33,000 m | Tested to the sides, height only code |
| The game's normal map limit, closer than that | on Leonida without the mod ViceUnbound the player died far out at sea, about 15 seconds after leaving (seen 4 times, first at 20 km from the middle). With ViceUnbound nothing happened, out to 32 km. AtlasVI's own Open Horizon does the same without that mod: nothing happened out to 32 km in all four directions. On our test world nothing happened either way, because its script keeps the player safe | Tested |
| Sea | there is water out to 32 km from the middle, to all four sides (on Leonida and on our test world, with and without ViceUnbound). Around a map, the sea has a floor only where the map has ground pieces | Tested |
| Standing on foot | 5 minutes at 25 km from the middle, about 20 km outside Leonida: nothing happened | Tested |
| Flying | about 25 km out, no wall | Tested |
| Height for the player | put at 6,000 m by a script: the game took it, and the player fell down from there | Tested |
| In the water at 32 km, to all four sides | 5 seconds at each place, with ViceUnbound: nothing pushed back or killed | Tested |

The live limit is a hard one: no setting changes it. It still leaves room for a map of about 65 x 65 km.

## How far away you see things

| What | How far | How sure |
| --- | --- | --- |
| New things you placed with the editor | up to 900 m. We chose that number | Code |
| Things that are part of a map | each object has its own distance, set by the game | Code |
| Ground and trees that are part of a map | from kilometers away, because they have simpler far versions | Tested |
| The fine ground that follows your brush | about 800 m while AtlasVI is open (we raise it, the game's own is about 165 m), still 60 pictures a second on an RTX 4090, with brushes from 5 to 400 m | Tested |
| The view itself | the game stops at 10 km. A script can set it further: we use 40 km | Tested |

Placed things are solid, also with the editor closed: of 300 different ones, 193 stopped a ray from the outside, and most of the others were plants, wires and railings (**Tested**). Roads are solid too. Both are shown by the editor's plugin for now and are not a part of the built map.

## How many things at once

- The editor shows the **1,500** things that are nearest to you. You can place more: all are saved, and they appear as you get closer.
- The doors, lamps, porches and rooms of a whole house count too, but what you placed yourself always comes first. Most houses have about 15 of them, the biggest furnished one more than 480, so its rooms fill up as you walk toward it.
- 1,500 is our own limit. With 1,500 things at once, 1,200 different ones among them, the game made 51 to 60 pictures a second on an RTX 4090. In a town of 35 furnished houses side by side it was 58 to 60 (**Tested**).
- Without our changes the game stops at about 380 to 400 things. It sets aside a fixed number of places for each kind of object, and it stops when one of these stores is full. The editor makes 26 of the stores bigger before the game sets them up, and it stops adding things before one is full. The biggest ones get 75 MB of memory of their own, because the block the game keeps for its stores is nearly full (**Tested**).
- Every different piece of ground and every different thing you have seen keeps a few of these places until you close the game. There is room for about 40,000 different ones (**Measured**). A flight over the whole open sea uses about 12,000 (**Tested**). If it ever gets tight, a line on the screen asks you to close the game and start it again.
- A finished map can hold far more, because the game loads and unloads its parts as you move.

## Map sizes

A map can have another size and shape than Leonida. We built a test world to try it, and it works in the game. For comparison, this is how big Leonida is:

| What | Leonida |
| --- | --- |
| Built ground, with sea floor near the coast | about 183 km² |
| Whole area, open sea included | 14.9 x 19.3 km to play in |
| Border line on the big map | 16.4 x 18.4 km |
| How far the big map can be moved | 17.4 x 23.0 km |
| Big map zoomed all the way out | 10.7 km across |

In the editor, **Settings > Map border** sets how far the big map can be moved, from 8 to 40 km. It changes at once and is saved with your map. The border line drawn on the map does not follow it yet. If you zoom out very far, the drawn map can end and leave a dark strip.

A new map is up to **16.4 x 12.3 km** with real ground (**Tested**). You choose the size on the launcher's **New map** page. Bigger maps come in a later version.

## Room on the disk

Estimates, based on our test world:

| What | Room |
| --- | --- |
| The ground for all your maps, made once | about 5 GB |
| The Library, filled once: whole houses, small pictures and names | about 530 MB |
| A new map, still empty | almost nothing, it shares its files with the ground |
| A big finished map | about 40 GB: 14.5 GB for the world, 23 GB for the ground pictures, the rest for extras |
| Files unpacked from the game to build with | about 90 GB |
| Everything made along the way for one big map | about 100 GB |

Keep about 250 GB free before you build a big one. Drawing and saving in the editor takes hardly any room.

## The game's limit for files

The game has room for 65,536 loose files at once and stops when a map brings more (**Tested**). AtlasVI cannot raise that. A very big map comes closer to the limit, takes longer to load and needs more room.

## Loading

The launcher reads all files of a map once before the game opens. With more than 50,000 files that took 16 to 21 seconds (**Measured**).

A big map can take 5 minutes or more to load. A new map took about 2 and a half minutes, from pressing Open to standing on it (**Measured** on one PC). [The first start, step by step](FIRST-START.md) has the other times.

## Roads

- A road snaps to another one within 8 to 40 m, depending on how far away you look from. Hold Alt to turn that off.
- Roads can be drawn, picked, taken away and joined in the game (**Tested**); the rest of this list is tested by the editor's own checks only.
- Your roads are real while you build: asphalt, white and yellow lines, bridges with walls, pillars and shadow, also with the editor closed (**Tested**).
- 78 pieces of road can be there at once, about 140 m each: around 11 km. Ten more draw the blueprint while you plan a road. The nearest ones to you are used, the rest is drawn by the editor until you come closer. With 14 km of bridges there were still 60 pictures a second on an RTX 4090 (**Tested**).
- Over the sea a road lies 2.5 m above the water, and from the beach it climbs to that (**Tested**). Its bridge begins on the beach, where the road leaves the sand, and the coast stays as it is. Pick Bridge to put it higher.
- You can stand and drive on them, on bridges too (**Tested**). Each piece of road has an unseen, solid twin for that, made out of your own game together with the Library. Without the Library a road is only a picture.
- A road becomes a tunnel where more than 8 m of land lie over its whole width. It is 7 m high inside, and a slider makes it up to 12 m; the hill has to be 1 m higher than that. A tunnel only gets as high, and gets sidewalks only, as its hill allows: neither ever cuts a hill open (**Code**). The tallest trucks of the game are about 4.4 m, its biggest dump truck 5.6 m (**Measured**). A round tunnel is lower at its sides: 6.2 m over the outer edge of a road with one lane each way, 5 m with four (**Code**). We drove one of the game's big trucks through a round one and pushed it against both walls: the walls hold, and the game's camera stays inside (**Tested**).
- Where two roads lie close beside each other the land follows the lower one, and when that one goes, the other gets its land back. A program of ours built 3,600 made-up maps with about 30,000 random steps, roads and brushes: the land beside the roads stayed where it was, except where roads lay on top of each other.
- A hill you build over a road stays as long as you leave that road alone, also when you change another road that meets it. Change the road itself and it becomes a tunnel where enough land lies over it (**Tested**), or else the land is cut open. A bridge comes up and goes over the hill (**Code**).
- Where tunnels meet inside of a hill there is one round room. We drove a truck through one and looked at a bend of two different roads (**Tested**). A program of ours looked around in 360 made-up ones, in 4.3 million directions: 119 of those looks found a bit of light, so a tiny gap is possible (**Code**).
- A bend tighter than half the road's own width leaves small gaps at its inner edge.
- Roads that cross become a junction when their heights are less than 4 m apart. Otherwise one is a bridge over the other.
- Where two roads of different widths meet end to end, the wider one narrows over 10 to 60 m, but never over more than 45 % of its own length.
- Upgrade leaves no short bits: if less than 8 m of a road would be left over, it changes too.

## Paint

- Four kinds of ground: golden sand, mossy sand, fresh grass and jungle leaves. One number a meter, soft edges, Undo works (**Tested**).
- **Save** builds your land without closing the game: one hill took about 8 seconds on our test world and could be walked on at once; Undo and Save took it away again (**Tested**).
- A new map with a sea floor of its own: 16.4 x 12.3 km can be raised out of the sea. Tried in the middle and near two corners (**Tested**).
- Only the fine ground close to you takes the paint. Seen from far away, the ground keeps its old color until the map is built.

## Getting to a custom map

- **Now:** AtlasVI's launcher opens a map directly.
- **From the port you play with:** the plugin AtlasVI Travel asks at the start where you want to go: on with your story in Leonida, or to one of your maps (**Tested**). You choose which maps it shows.
- **Planned, not built yet:** other ways to get there.

## Ports

| Port | What we know | How sure |
| --- | --- | --- |
| VODKA 0.8.1 with VISE 0.9.7 | AtlasVI was made with it | Tested |
| VODKA 0.8.1 with VISE 1.2.1 | the change from Vodka Continued to it in AtlasVI's settings, a map opened again, the pages Player and Settings, a bridge over the sea, Save and Build, standing on the beach | Tested |
| VODKA 0.8.1 with VISE 1.2.0 | a first start with the download from here: a new map, an island, a road, Save and Build, solid ground, the pages Terrain, Roads, Library, Theme, Player and Settings; AtlasVI Travel into the story and onto the new map | Tested |
| Vodka Continued 1.1.3 with VISE 1.2.2 | a map opened again, a new hill, Save and Build, the pages Terrain, Paint and Roads | Tested |
| Vodka Continued 1.1.3 with VISE 1.2.1 | a first start with the download from here, every page of the editor, a new island, a road, Save and Build, a truck through tunnels, and AtlasVI Travel onto a map | Tested |
| Vodka Continued 1.1.3 with VISE 1.2.0 | the change from 1.1.2 to it, a map opened again, roads, bridges and tunnels, walking and standing on them, Save and Build | Tested |
| Vodka Continued 1.1.2 with VISE 1.2.0 | the change from VODKA to it in AtlasVI's settings, a map opened again, a new hill, Save and Build, solid ground, AtlasVI Travel, a called car, the big map | Tested |
| Vodka Continued 1.1.2 with VISE 0.9.7 | the editor, every tool, roads, whole houses, Save and Build worked in one long test, at about 60 pictures a second on an RTX 4090. AtlasVI's launcher starts it, and AtlasVI Travel works in it too | Tested |
| Suspect 2.4.0 with VISE 0.9.7, without the launcher: we copied AtlasVI's files into it ourselves | the editor, every tool, roads, whole houses and Save worked in one long test, at 60 pictures a second on an RTX 4090. AtlasVI's launcher cannot start it yet | Tested |
| coroq 1.5.1 with VISE 0.9.7, without the launcher as well | the editor, every tool, roads, whole houses and Save worked in one long test, at 60 pictures a second on an RTX 4090. In this port AtlasVI comes too late to make more room in the game, so fewer things show at once: 381 of the 1,374 in our test town. AtlasVI's launcher cannot start it yet | Tested |
| Any other port | we have not tried it, and the launcher only starts Vodka Continued and VODKA | Not tested |

**VISE:** AtlasVI takes its copy of VISE from your port at the first start and keeps it. If you put a newer one in your port later, AtlasVI goes on with the one it has (**Tested**). Since 1.14.0 it takes a newer one along by itself, once we have tried that version.

## Which save you need

- **Best is a save from after the prologue**, from where you can walk around freely. One from the prologue or from before the story has begun works too, but we don't recommend it: it looks messy.
- What the story wants to go on with there (a film, a mission) is ended on your map, only in the copy, and you stand at the starting spot (**Tested** with a story that had not begun yet, and with saves from its first minutes, from where you first walk around freely, from halfway and from after the end).
- The game has to be started once in your port before that. Its first questions and its legal terms are for you, in your own game. AtlasVI never answers them. As long as they are open, the launcher says that there is no save yet (**Tested**).
- With a save from the very beginning the game keeps its big map shut, as it does without AtlasVI. The one in the corner is there (**Tested**).

## Saving

- Save and leaving the editor both save your plan and build what you changed (**Tested**).
- "Close the game" asks first. After "Quit without saving" the plan of the last Save is back, and what was left out lies in the folder `left out` (**Tested**).
- In between, your plan saves itself about a minute after a change.
- AtlasVI plays on a copy of your save, and the copy is removed when the game closes.
- Your other mods stay out of the game while AtlasVI runs.

## The ground for new maps

**What it is:** a world with nothing but open sea, sky and light, and with real ground under the sea that you can raise into islands. Every new map starts on it. It cannot be opened by itself, so it always stays empty.

**Why it is not in here:** it is made of changed copies of the game's files, and no game files are shared. So everybody makes their own, on their own PC, from their own copy of the game. Please do not share or upload yours either.

**How it is made:** press **Make my Empty Canvas** in the launcher once. **New map** shows up after that. The tools ask no questions, only read your game and never change it. The launcher shows how far they are and can stop them.

| What we know | How sure |
| --- | --- |
| About 8,400 files, about 5 GB | Measured |
| It takes 26 to 40 seconds | Measured on one PC |
| Raising an island on it, building it with a road, and finding both again after a new start | Tested |
| It has to lie on the same drive as your maps, because they share its files | Code |
| Leonida's 10,985 sound areas, like its far traffic, and its far police sirens are switched off on it, and the sea sounds as before. Some other old sound may be left | Tested |

**What you need besides the game:** [OpenRage](https://github.com/openragee/openrage), a free program that takes the needed files out of your game, and Python 3.10 or newer. OpenRage gets its place in the launcher's settings.
