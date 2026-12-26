# Minecraft-CE · MCRAY

A first-person voxel sandbox for the TI-84 Plus CE. This first raycasting build includes a cabin, editable terrain, eight 16×16 textures and a five-slot hotbar.

![Cabin and trees at spawn](tests/spawn.png)

[Download MCRAY.8xp](https://github.com/TimmyTurner51/Minecraft-CE/releases/download/v0.1.0/MCRAY.8xp) · [All releases](https://github.com/TimmyTurner51/Minecraft-CE/releases) · [Original MC3D](legacy/MC3D)

## Play

Use a TI-84 Plus CE set up for native programs, with LibLoad, GraphX and KeypadC installed. Transfer the .8xp with TI Connect CE and open it in your native program launcher. Back up your calculator before trying experimental builds. The textures are built in. World changes reset on exit. For CEmu use your own calculator ROM and CE libraries.

| Key | Action |
| --- | --- |
| Arrows | Look around |
| MODE / APPS | Fly forward / back |
| ALPHA / STAT | Strafe left / right |
| 2nd / MATH | Rise / descend |
| Y=, WINDOW, ZOOM, TRACE, GRAPH | Grass, soil, log, leaves, planks |
| X,T,θ,n / DEL | Place / remove the targeted block, once per press |
| VARS | Display settings. Use arrows, then VARS to return |
| CLEAR | Exit the game, or close the settings menu |

Aim at the cabin from spawn and tap X,T,θ,n. A grass block appears above the doorway. Tap DEL to undo. Selection uses the same ray as the center pixel and has an eight-block reach. The five stacks start at 64 each. Removing a matching material restores one up to 64. Stone is scenery and has no hotbar slot.

## Display modes
Adaptive draws at 40×30 during movement. Change Motion to 64×48 or 80×60 to trade speed for detail. After movement, the preview resolves to 80×60 and then 160×120. This last pass is interruptible. The program stops redrawing unchanged views. Fixed modes draw continuously, from 40×30 up to 320×240. At native resolution a frame can take several seconds. CLEAR is polled during rendering. For measurements use fixed mode or hold a motion key for several seconds. The emulator's own FPS label tracks the LCD.

## Implementation
The visible world is 16×16×16. Flight is bounded, with point collisions. Each step tests the camera cell. There is no gravity, avatar body, or world streaming. The generated scene replaces the previous random layout for repeatable comparisons. Lighting uses three fixed face levels and a sky gradient. The old day/night cycle and non-cube mesh definitions are outside this experimental build.

* src/render.c builds three per-axis tables for first crossings, strides and fractional coordinates. A padded copy of the world has an outer sentinel layer and is refreshed after edits. The camera generates fixed-point ray directions per scanline.
* src/render_core.asm steps to the nearest grid plane, stops at the first solid block and computes texture coordinates using eZ80 MLT. The main register bank tracks distances. The alternate bank holds the cell address and strides. This code assumes CEdev ADL and the keypad scan's disabled interrupts.
* src/texture.c generates original indexed 16×16 grass, grass-edge, soil, bark, end grain, leaf, planks and stone patterns at startup. Faces use separate directional brightness levels. No texture AppVar is needed.
* src/main.c polls the keypad between groups of rows and retains short presses. The hotbar and crosshair stay at LCD resolution.

## Build and test

Use CEdev 14.2 and run `make`. To test the release in PowerShell, put the release file in `bin/MCRAY.8xp` and run `./tests/Test-MCRAY.ps1 -Rom <ROM> -Libs <clibs.8xg>` with cemu-autotester on PATH. Reference checks depend on the ROM, timing and release memory layout. MCRAY.lua is an optional CEmu 3 meter for this binary. See [profiling notes](profile/Results.md).
