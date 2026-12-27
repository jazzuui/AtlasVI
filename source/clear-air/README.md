# ClearAir

A plugin for [VISE](https://github.com/letilav0/VISE) that keeps leftovers of the old land away from a map made with AtlasVI, and lets the player's own cars come there.

It changes nothing on the disk and nothing in the save. It knows one build of the game, 1.0.2.1; with any other it says in VISE's log what it can't do.

## What it does on a map of your own

- The pink smoke of story places and the flies of the swamps don't show, and neither does the litter that blows about in the old areas.
- The save's parked cars aren't made while the map loads. Their places in the old land are open sea here, so they would sink, and the game would say "destroyed".
- A car called with the phone comes to flat, dry ground beside the player. No road is needed, any place on the map is allowed, and the free calls don't run out.
- Far out at sea it says why no car can come.
- Called cars are on the in-game map: the latest one blue, the earlier one grey. The game lets each character have one car out, so there are two at most.

In an ordinary game it does nothing.

## When it is on

`ATLASVI_LOADER_BARE_MAP` in the surroundings the game was started in is `1` or `2`, the same word AtlasVI Loader listens to. AtlasVI's launcher sets it. `ATLASVI_BORROWED=1` (the editor) starts with the delivery rider out of sight.

## Events

VISE's events, with the words of its Luau scripts: `vise.events.emit(name, table)` and `vise.events.on(name, fn)`.

| event | direction | what for |
|---|---|---|
| `clearair:set` `{on}` | to the plugin | on or off while the game runs; only heard when it did not start on a map of one's own |
| `clearair:list` | to the plugin | asks for the list of called cars |
| `clearair:cars` `{cars}` | from the plugin | the list, also after every change: `id`, `name`, `hidden`, `x`, `y`, `z` |
| `clearair:hide` `{id, hidden}` | to the plugin | takes one car (id 0: all) out of the way, or brings it back |
| `clearair:scooter` `{on}` | to the plugin | is the rider who delivers a car seen |
| `clearair:scooter?` | from the plugin | asks what that setting is |
| `atlasvi:say` `{text, seconds}` | from the plugin | a short message for the player; AtlasVI shows it |

## Good to know

- A called car that is left about 2.5 km behind is put away by the game and set down again when the player comes back. Its mark stays on the map all the time. The map's own script has to leave it alone: it hears from `clearair:cars` where the cars stand.

## Building and testing

Visual Studio 2022 with C++ is needed. `build.cmd` makes `out\ClearAir.asi` and two tests that need no game: `out\clear_air_test.exe` and `out\own_car_test.exe`.

All hooks are set through `plugin\hook.hpp`: when VISE says that one could not be written just now (a thread of the game was ending in that moment), it is tried again, 20 times at most, 10 ms apart. A line in the log says so.

`include\vise.h` is VISE's own header (MIT License, see `include\VISE-LICENSE.txt`).
