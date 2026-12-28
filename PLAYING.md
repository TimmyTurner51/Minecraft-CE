# Playing MCCE

[Back to the overview](README.md)

## Play in CEmu

Use your own CE ROM and CE libraries with LibLoad, GraphX, KeypadC and FileIOC. Keep the same emulator state between sessions. Starting with a fresh ROM omits the previous calculator's AppVars. Use a separate emulator profile for experiments.

**PRGM** opens Worlds. Select one of three slots with left or right. **1** saves, **2** loads and **3** starts a new world. Enter a number from 0 to 999999, then press ENTER and confirm. DEL erases a digit. CLEAR cancels. A new game starts on seed 84. Loading and starting a new seed replace unsaved changes. Exiting does not autosave.

| Worlds menu | First save |
| --- | --- |
| ![Choose a slot](tests/menu.png) | ![Archived checkpoint](tests/saved.png) |

| Key | Action |
| --- | --- |
| Arrows | Look around |
| MODE / APPS | Move forward or backward |
| ALPHA / STAT | Strafe left or right |
| 2nd | Jump on foot or rise in flight |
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
| VARS | FOV, distance and sky tone |
| CLEAR | Exit |

## Display and worlds

Press **VARS** to adjust the view. Use **Up** and **Down** to select a slider, then **Left** and **Right** to change it. **CLEAR** returns to the game. In **PRGM**, press **3** for the new world screen. You can try the same seed again to get the same terrain.

| Display | New world |
| --- | --- |
| ![View settings](tests/display.png) | ![Entering a seed](tests/new-world.png) |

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
