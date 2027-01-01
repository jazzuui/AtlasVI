# What a saved plan looks like

For everybody who wants to read or write AtlasVI's plans with a tool of their own. This is version 1 and it can still change.

A plan is a folder with three files: `plan.json`, `terrain.bin` and `paint.bin`. With houses on the land there is `own.bin` too, with roads `dug.bin`, with plants `plants.bin`, with rock painted by hand `rock.bin`, and with painted rock arches `skins.bin`. It holds only your own work, no game files. Everything is in meters: x to the east, y to the north, z up.

Rules for every reader: pass over words you don't know, and take a missing word as "not set".

## plan.json

A made-up island, shortened:

```json
{
  "format": "island-edit",
  "version": 1,
  "stand": 2,
  "saved": "2026-12-26T12:00:00+00:00",
  "base": {"name": "Coconut Bay", "grid": "flat", "crc32": "0", "window": [-6144, -1024, 10240, 8192]},
  "terrain": {"file": "terrain.bin", "fields": [[10, 20], [11, 20]]},
  "paint": {"file": "paint.bin", "kinds": ["golden sand", "mossy sand", "fresh grass", "jungle leaves"], "fields": [[10, 20]]},
  "plants": {"file": "plants.bin", "kinds": ["0123456789ABCDEF"]},
  "rock": {"steep": 42, "kind": "brown", "kinds": ["grey", "brown", "sandstone", "slate", "massive", "craggy"], "file": "rock.bin", "fields": [[10, 20]]},
  "roads": {
    "removed": [],
    "nodes": [
      {"id": 1, "at": [650, 1300, 6.0], "kind": "end"},
      {"id": 2, "at": [740, 1300, 6.5], "kind": "end"}
    ],
    "ways": [
      {"id": 1, "name": "", "style": "Street", "replaces": [], "from": 1, "to": 2, "oneway": false, "traffic": true, "sits": "ground",
       "points": [
         {"at": [650, 1300, 6.0], "in": [0, 0, 0], "out": [30, 0, 0]},
         {"at": [740, 1300, 6.5], "in": [-30, 0, 0], "out": [0, 0, 0]}
       ],
       "parts": [{"until": 1.0, "kind": "ground", "lanes": [1, 1], "lane": 3.4, "mid": 0, "shoulder": 1.2, "surface": "asphalt"}]}
    ]
  },
  "mouths": [],
  "things": [{"model": "0x0123456789ABCDEF", "at": [700, 1320, 6.2], "heading": 90, "up": 0, "free": 0, "group": "Beach"}],
  "theme": null,
  "sea": {"calm_coast": false, "zones": [{"kind": "colour", "at": [500, 900], "radius": 200, "soft": 0.5, "strength": 1.0, "colour": [232, 118, 160]}]},
  "map": {"map_fog": true, "border": true, "border_km": 24, "scooter": true},
  "islands": []
}
```

### base

The land the plan was made on. `window` is x from, y from, x to and y to. `crc32` is the checksum of the land's height file, or 0 for a flat sea floor. A plan belongs to this land only.

### rock

`steep` is the slope in degrees from which the land turns into rock by itself, from 20 to 75, and `kind` says into which rock. Without `steep`, only rock painted by hand shows. Without `rock`, the map has none.

### plants

`kinds` holds the numbers of the plants in the game, 16 digits each. The plants themselves are in `plants.bin`.

### roads

- `kind` of a node: `end`, `join`, `junction` or `roundabout`. A roundabout also has `radius` (middle of the ring lane) and `lanes`.
- A way goes `from` one node `to` another. Its `points` include both ends. Curves are cubic Béziers, and `in` and `out` are relative to `at`.
- z is the surface of the road.
- `sits` is `ground`, `bridge` or `tunnel`: what the person chose under **Ground**, **Bridge** and **Tunnel**. Without it, the road is an older one.
- `"remembered": true`: all that the road did to the land is in `dug.bin`. Without it nobody knows how the land lay before the road.
- `"straight": true` at a point: the road is straight from there to the next one.
- `"cut": 12` at the first or the last point of a road: another road crossed it there and cut it in two. Both halves have the same number, below zero if the road had a point there before. Delete the other road, and the halves become one road again.
- `"tunnel": "round"`: its tunnels have a round ceiling. Without it they are square. `"tunnel_walk": true`: they have sidewalks. `"tunnel_height"`: how high they are inside, from 7 to 12, in half meters. Without it they are 7 m high. `"tunnel_lights"`: `none`, `white` or `walls`. Without it the lamps give a warm light.
- `"pillars"`: what its bridges stand on, `"rounded"` (a wall with round ends) or `"columns"`. Without it they are square. `"pillar_size"`: from 0.5 to 2.5, without it 1. `"pillar_spacing"`: how many meters from one pillar to the next, from 10 to 100, without it 28.
- `parts`: `until` is the share of the way's length where the part ends, so the last one is always 1.0. `kind` is `ground`, `bridge` or `tunnel`. `lanes` counts the lanes there and back. `lane` is the width of one lane, `mid` the strip between the two directions, 0 for none.
- `"sidewalks"` and `"sidewalk_width"`: on which side a sidewalk lies, and how many meters wide it is.
- `surface`: `asphalt`, `worn asphalt`, `concrete`, `gravel`, `dirt`, `brick`, `cobblestone` or `mossy cobblestone`.
- `removed` and `replaces` name roads that were in the land before, by their number.
- Where exactly two roads of different widths meet, the wider one narrows toward the end. That is not written in the plan.

### mouths

Where the land opens for a tunnel, one line for each end: `[x, y, nx, ny, half, z]`. `x` and `y` are the middle of the opening on the ground of the road, `nx` and `ny` point into the hill, `half` is half its width and `z` the height of the road there. A program that builds the land leaves out the steep step at this place, `half` meters to each side.

### things

`model` is the number of a thing in the game. `at` is its zero point. For nearly everything that is the ground it stands on: posts, trunks and foundations reach below it. A plan with `"stand": 2` is written that way. Without that word, the editor takes a plan for an older one, in which things stood on their lowest point, and lets those down into the ground.

 Angles are in degrees. `heading` counts counterclockwise from above, 0 is north. `up` is the height above the land. `free` is 1 for a thing that does not follow the land, for example on a bridge.

### theme

`null` is the map's own look. Otherwise:

`{"name": "Misty forest", "look": [8 numbers], "leaves": [r, g, b], "ground": [r, g, b], "weather": "MISTY"}`

`look` holds, in this order: cold to warm, green to pink, strength of colors, contrast, brightness, haze far away, tint of the leaves, tint of the ground.

### sea

`calm_coast` makes the water calm along the coast. A zone is a circle: `calm`, `colour` or `waves`. The brushes write one for each dab, so there can be many, and a later one counts more than one before it. `beach` in a zone of waves is `own`, `none`, `small`, `normal` or `big`. `soft` is how much of it fades out toward its edge, from 0 to 1.

`lakes` is the water above the sea. `at` is a place in the lake, `level` the height of its water in meters, and `water` the boxes it is made of, each `[x from, y from, x to, y to]`. They reach a little into the shore. `over`, beside `sea`, has the boxes of the lakes that lie over a tunnel: there the water counts only 6 m deep, so the tunnel stays dry.

### map

`map_fog` and `border` belong to the big map, and `border_km` is how far it can be moved. `scooter` is the delivery of cars.

## terrain.bin

For each entry in `terrain.fields`, in the same order, 64 x 64 numbers (float32, little endian): the meters to **add** to the land. The southernmost row comes first.

Field `[i, j]` covers x from 64 i to 64 i + 63 and y from 64 j to 64 j + 63, one number per meter. Every meter belongs to exactly one field.

## own.bin

The land fits itself to the houses on it. `terrain.bin` holds the land as you see it, with the level ground under the houses. `own.bin` holds the same kind of numbers for the fields in `own.fields`, but as you shaped them, so the hill comes back when a house goes. `own.mark` is a checksum of the file. A plan without it is fine too.

## dug.bin

What roads did to the land, in meters, for the fields in `dug.fields`: below 0 where they dug, above 0 where they filled up. It is part of `terrain.bin` already. Take it away, and you have the land as it would be without any road. That is how a strip closes when a road goes, moves or is led through a hill. `dug.mark` is a checksum of the file. A plan without it is fine too: then the editor guesses how the land was.

## paint.bin

For each entry in `paint.fields`, in the same order, 64 x 64 points of 4 bytes. The first three bytes say how the game's own ground pictures are mixed there, and the fourth how strongly the paint covers the ground, from 0 (as it was) to 255. The fields are placed like those in `terrain.bin`.

## plants.bin

20 bytes for each plant: x, y and z (three float32), which one of `plants.kinds` it is (2 bytes), how it is turned (1 byte, 256 are a full turn), its size (1 byte, 100 is the size it has in the game) and its shade (4 bytes: red, green, blue and 255; white is the shade it has in the game).

## rock.bin

Only when rock was painted by hand. For each entry in `rock.fields`, in the same order, 64 x 64 points of 2 bytes. The first one holds two numbers. Its lower 4 bits say which rock was painted: 0 is nothing, 1 and up is a place in `rock.kinds`, and 15 is no rock here, however steep it is. Its upper 4 bits say which rock the place has by itself, in the same way, and 0 is the kind of the whole map. The second byte says how much was painted, from 0 to 255.

## skins.bin

Rock arches that were painted. `SKN1`, how many there are (4 bytes), then for each: its number, how many points it has (4 bytes each), the arch (8 bytes) and 4 bytes for every point: two kinds of rock and how much grass.
