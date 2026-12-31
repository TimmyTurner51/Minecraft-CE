# Playing MCCE

[Back to the overview](README.md)

## Play in CEmu

Use your own CE ROM and CE libraries with LibLoad, GraphX, KeypadC and FileIOC. Keep the same emulator state between sessions. Starting with a fresh ROM omits the previous calculator's AppVars. Use a separate emulator profile for experiments.

## Getting started

![Title screen](tests/title.png)

Use **Up / Down** and **ENTER** or press the number beside a button.

1. **New world** accepts a seed from 0 to 999999. **DEL** erases a digit. Leave it blank for seed 84 and press **ENTER**.
2. **Load world** shows three slots. Choose one with the arrows or **1–3**, then press **ENTER** to play.
3. **Settings** adjusts the view and menu behavior for this session.
4. **Quit** exits to the calculator. **CLEAR** backs out of a submenu or quits at the title.

**Save before leaving.** In the game, press **PRGM** and select a slot with Left or Right. **1** saves, **2** loads, **3** starts a new world and **4** returns to the title. Confirm with **ENTER** or cancel with **CLEAR**. There is no autosave. **CLEAR** during gameplay exits to the calculator.

| Worlds menu | First save |
| --- | --- |
| ![Choose a slot](tests/menu.png) | ![Archived checkpoint](tests/saved.png) |

| Key | Action |
| --- | --- |
| Arrows | Look around |
| MODE / APPS | Move forward or backward |
| ALPHA / STAT | Strafe left or right |
| 2nd | Jump on foot or rise in flight |
| 3 / 4 | Switch day and night / hold to attack |
| 5 | Toggle flight |
| MATH | Descend in flight |
| Hold + / − | Sprint / sneak with ledge protection on foot |
| 7 / 8 | High / low overlook in flight |
| 9 / 0 | Home on foot / toggle coordinates |
| Y=, WINDOW, ZOOM, TRACE, GRAPH | Select hotbar slots 1 through 5 |
| X,T,θ,n / hold DEL | Place / mine the outlined block |
| 1 | Backpack |
| 2 | Hand crafting or use the targeted crafting table |
| 6 | Run the valley turn and display FPS |
| ENTER | Run the cabin walk and display FPS |
| VARS | Settings |
| PRGM | Save, load, start a world or return to the title |
| CLEAR | Close a menu or quit during play |

## Wildlife and combat

![Wildlife away from home](tests/roam.png) ![Night encounter](tests/attack.png)

Explore on foot or press **8** to fly to the overlook. Pigs, sheep, cows and hens spawn on open ground as you explore. The mix depends on the seed and area. Cows graze and hens peck at the ground when they stop. Walk up close and the animals turn away. They can step over low obstacles. Nearby blocks keep more texture detail while you turn. The view sharpens further when you stop.

A full day and night takes two minutes on the calculator clock. The marker below your hearts shows your progress. Paused menus freeze time. Live menus let it run. With three mobs on screen, the scenery gets a little softer while you move. Press **3** in play to skip ahead. Zombies and spiders pursue you at night. Aim the crosshair at a mob within 2.5 blocks and hold **4**. Look down for spiders and chickens. The first mob you hit flashes red. A block in the way stops the swing. Animals and spiders take two hits, zombies take three. Surviving animals turn away. Solid cover and flight protect you. Enemies can return after a short delay.

At zero hearts you return home in daylight with your items and builds. Loading a save also starts a fresh day with full health and a new group of mobs. Time, health and individual creatures stay out of the save file.

To adjust the population, press **VARS** and then **3** to cycle between three mobs, none and one. With one slot, expect a pig or cow during the day and a zombie at night. The limit applies across the current world. **CLEAR** returns to play.

## Menu backgrounds

Open **Settings** from the title or press **VARS** in the game. Choose a row with **Up / Down** and adjust it with **Left / Right**. **Up** from the first row jumps to **Menu background**. Press **ENTER** to switch modes. **CLEAR** goes back.

| Paused (default) | Live (experimental) |
| --- | --- |
| ![Settings over the frozen world](tests/display.png) | ![Live setting selected](tests/live.png) |
| The world waits while you browse. | The view keeps updating. In the backpack, walk with MODE / APPS or strafe with ALPHA / STAT. |

In Live mode the arrows still control the menu. Movement keys only work in the backpack. Gravity continues in menus except at a crafting table, where you stay in reach. Close the menu to look around, jump, build or mine. The title always uses a still view of the cabin.

To see a pig cross the top of the Live backpack, point down toward the path until the herd is near the top of the screen. Then press **1**.

![Pigs above the open Live backpack](tests/herd.png)

| New world | Load world |
| --- | --- |
| ![Entering a seed](tests/new-world.png) | ![Choosing a saved world](tests/load.png) |

## Mining and inventory

![Choosing a stack in the backpack](tests/backpack.png)

Aim at a block within eight blocks of the camera. Hold **DEL** until it breaks. Release early or aim away to cancel. Release and press again for the next block. Leaves break fastest, stone takes the longest. The drop fills an existing stack or goes into the first empty slot, checking the hotbar before the backpack. A full inventory leaves the block intact.

Press **1** to open the 27-slot backpack and five-slot hotbar. Use arrows to move the gold cursor. **ENTER** marks a stack in green, then **ENTER** on a destination moves, merges or swaps it. Blocks and sticks stack to 64. Each tool takes one slot. Press **Y=** through **GRAPH** to transfer directly to a hotbar slot and select it. **1** or **CLEAR** returns to play. Use **X,T,θ,n** to place a block.

## Crafting preview

This branch is a development backup. Build from source to try crafting. For public builds, see the [release checklist](RELEASING.md).

![Sampled CEmu frames of crafting and using a wooden axe](tests/crafting.gif)

1. Press **2** for hand crafting. Use the arrows to browse recipes. The diagram shows the ingredients. The numbers on the right show how many you hold. The game takes ingredients from your backpack and hotbar automatically.
2. With the table recipe selected, press **GRAPH** to craft it and put it in slot five. Press **right**, then **ENTER** to make four sticks. Close with **2** or **CLEAR**.
3. Press **X,T,θ,n** to place the table. Aim at it and press **2** when the prompt appears. This opens all nine recipes. Press **ENTER** to craft into inventory or **Y=** through **GRAPH** to craft and equip. You can mine the table and carry it with you.
4. Select a tool and hold **DEL**. Wood tools do twice the work per tick and stone tools do three times the work on matching blocks. Other combinations use hand speed. Tools occupy one slot each and have no durability cost yet.

| Result | Ingredients | Use |
| --- | --- | --- |
| 4 planks | 1 log | Hand or table |
| 4 sticks | 2 planks | Hand or table |
| Crafting table | 4 planks | Hand or table |
| Pick | 3 planks or stone + 2 sticks | Stone |
| Axe | 3 planks or stone + 2 sticks | Logs, planks and tables |
| Shovel | 1 plank or stone + 2 sticks | Grass and dirt |

**Save compatibility**. Saves with tables, sticks or tools use M4S3. Keep both AppVars when backing up. Older builds can only see older snapshots. M4S3 uses one bit from the count byte for an extra item ID bit, so occupied backpack slots still cost two bytes each.

## Exploring the world

Start on foot. Press **2nd** to jump, or **5** to toggle flight. When the gold **FLY** indicator is on, **2nd** rises and **MATH** descends. Toggle flight off in midair to fall. Press **9** to return home on foot.

![Jump, rise in flight and land near the cabin in CEmu](tests/movement.gif)

The movement preview combines three CEmu runs from 0.9. To try the one-block jump, walk toward the grass step on the left of the cabin path and press **2nd** as you approach. The two-block doorway is passable. The windows are too short.

| MCRAY4 | Current terrain |
| --- | --- |
| ![High overlook before](tests/ridge-v4.png) | ![High overlook with hills](tests/ridge.png) |
| ![Valley before](tests/turn-v4.png) | ![Valley with hills](tests/turn.png) |

Press **7** for the high overlook. The comparison shows seed 84 at X 77.5, Y 50.5, Z −103.5 facing 25° and 80°. The MCRAY4 comparison build adds the same shortcut. The lower overlook is shown below.

| Seed 84 | Seed 789012 |
| --- | --- |
| ![A grass valley](tests/seed84.png) | ![A wooded ridge](tests/seed789012.png) |

These are CEmu captures at X 77, Z −104. The camera height follows the ground. The starting cabin and trail are shared landmarks. Press **8** for the overlook, **9** for home, and **0** to toggle coordinates.

## Use your own block textures

This optional PC tool builds a personal copy of MCCE. The standard calculator download already includes original artwork. The tool works offline and leaves the source files and the pack untouched.

1. Download and extract the [0.11 source ZIP](https://github.com/TimmyTurner51/Minecraft-CE/archive/refs/tags/v0.11.0-dev.1.zip). Use the folder containing `blockpack.py` and `makefile`.
2. Install Python 3.10 or newer, [CEdev 14.2](https://github.com/CE-Programming/toolchain/releases) and Pillow. Make sure `make` and `cedev-config` are on your PATH.
3. Open a terminal in that folder. Replace the example path below with a local resource pack ZIP or folder you have permission to use.

```sh
python -m pip install "Pillow>=9.1"
python blockpack.py "path/to/pack.zip"
```

The output is `MCCE-custom.8xp` in your home folder. Use `--output "path/to/another.8xp"` to choose a new file outside the source tree. The tool refuses to overwrite a file. **The calculator still sees MCCE.** Back up your program and saves before transferring the custom build. Send the standard MCCE.8xp again to restore the original graphics.

Use modern Java resource packs with PNG files under `assets/minecraft/textures/block/`, or select the block directory itself. Supported faces include grass, dirt, oak logs, leaves, planks, stone and the crafting table. Missing faces keep their original look. Extract packs with an extra enclosing folder first, then select the folder containing `assets`.

The CE reduces tiles to 16 by 16 pixels and matches colors to its own palette. Animated strips use the first frame. Transparent pixels show the built-in tile. Mob skins, custom models and shaders are outside this tool's scope. Keep custom builds for personal use unless you have permission to distribute the artwork.
