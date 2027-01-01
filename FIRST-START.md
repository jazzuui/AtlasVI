# The first start, step by step

We set AtlasVI up from the download, in a new and empty folder, and wrote down how long each step took. So you know what to expect, and what is normal.

**The PC we used:** Intel Core i9-13900K, NVIDIA GeForce RTX 4090, 32 GB of RAM, an NVMe SSD (Samsung 980 PRO), Windows 10. Yours may be faster or slower. We have not tried a hard disk, but expect every step to take much longer there.

| Step | How long | What you get |
| --- | --- | --- |
| Unpack the download | 2 seconds | about 300 MB |
| **Make my Empty Canvas** (once) | 42 and 87 seconds in our two tries | 9,508 files, about 5 GB |
| **Fill the Library** (once) | about 3 minutes | 118 whole houses, 210 big buildings, 27,522 small pictures and the names, about 2.2 GB |
| **New map** | 1 second, 6 with an island | your map; it shares its files with the ground, so it takes almost no room |
| **Open**, the very first time | 1 to 2 minutes | AtlasVI's own copy of your port, about 600 MB, and you stand on your map |
| **Open**, from then on | about a minute | you stand on your map |

## 1. Before you start

Get these ready. The [readme](README.md#installing-it) says where they come from.

- your own legal copy of the game, build 1.0.2.1
- your port, Vodka Continued 1.1.3 or VODKA 0.8.1, with VISE 1.2.2
- a save. Start the game with your port once, answer its first questions, read its legal terms and play until the prologue is over and you can walk around freely. We don't recommend a save from the prologue: it works, but it looks messy. Without a save the launcher tells you so and starts nothing
- Python 3.10 or newer. A plain one is enough, it needs no extra packages
- OpenRage, unpacked anywhere
- about 10 GB of free room on a drive with the NTFS file system

> **Don't feel like playing the first hours?** Start the game with your port once yourself, answer its first questions and read its legal terms. Then you can take a ready-made save: the [AmericasLauncher](https://github.com/isaac-btw/AmericasLauncher) has a library of them on its page **Save**, and the same files are [on its GitHub page](https://github.com/isaac-btw/AmericasLauncher/tree/main/saves). We tried two of them, one from chapter 1 and one with the whole story finished, and AtlasVI works with both. They are not made by us and not part of AtlasVI. If you already have a save of your own, make a copy of it first.

## 2. Unpack

Unpack `AtlasVI.zip` into a folder of its own, for example `D:\AtlasVI`. Not into the folder of the game or of your port, and not into `Program Files`: AtlasVI writes into its own folder.

## 3. Settings

Start `AtlasVI Launcher.exe` and open **Settings** at the bottom left. It finds the game, the port and its saves by itself when it can. Where it says "Not chosen yet", or something is wrong, press **Change** and show it the right place. OpenRage is always yours to choose: pick the folder you unpacked it into.

![The page Settings before anything is chosen, with a button Change on every line](pictures/launcher-settings-new.png)

This is how it looks when everything is there. The folders in this picture are only examples, yours will be different:

![The page Settings with every place filled in](pictures/launcher-settings.png)

## 4. Make my Empty Canvas

This is the open sea every new map starts with. The launcher takes what it needs out of your game, and shows which part it is working on. Your game is only read. You can stop it at any time and start again later.

![The launcher after the first start: Make my Empty Canvas and Fill the Library are at the bottom left](pictures/launcher-first.jpg)

## 5. Fill the Library

This makes the whole houses, the big buildings, the small pictures and the names, also out of your own game. A window tells you how much room it takes and asks first. For a moment it needs about 4.6 GB of free room. The longest part is the pictures, more than 15,000 of them.

You can also do this later. AtlasVI works without it, but whole houses, pictures and names stay empty until then.

## 6. New map

Choose what your map starts with: one of eight kinds of islands, or the open sea. Press **Roll again** until you see one you like. Pick a name, or take the one it suggests. Then press **Make this map**.

![The page New map: a volcano island seen from above, nine small pictures to choose what the map starts with, its size, a name and the button Make this map](pictures/launcher-new-map.jpg)

## 7. Open

Choose your map and press **Open**. The first time, AtlasVI makes its own copy of your port, without your other mods. Then the game starts, and the launcher shows how far it is.

![The launcher while a map is loading, with a bar and how long it still takes](pictures/launcher-loading.jpg)

What you will see, and what is normal:

- a dark screen with "Account Picker" in the corner. AtlasVI passes it by itself. If nothing happens for a minute, click on the game and press Enter
- a black screen for a while: the game is loading
- "Relocating character to spawn...", with your character somewhere at sea. Wait until it is gone
- then you stand on your island, or in the water if you chose the open sea. Press **B**

If your port has never made its shaders on this PC, it does that first. That can take many minutes, once.

## 8. Your first hill

1. Press **1** for the tool **Raise**, and hold the left mouse button on your land. If you chose the open sea, press **7** for the tool **New island** first, and click on the water.
2. Press **Save** at the top right. A few seconds later your hill is real ground.
3. Press **B** to leave the editor, and go for a walk.

Save often, and keep a copy of a map you care about.
