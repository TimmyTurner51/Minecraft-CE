# Minecraft-CE · MCRAY3

A first-person voxel sandbox for the TI-84 Plus CE. Fly beyond the cabin, follow a trail through the hills, and build with textured blocks. The renderer uses C and eZ80 assembly.

**World preview** · Tested in CEmu. For the hardware-tested single-chunk version, download [MCRAY2](https://github.com/TimmyTurner51/Minecraft-CE/releases/tag/v0.2.0).

| The cabin at spawn | Beyond the old boundary |
| --- | --- |
| ![Spawn at the cabin](tests/spawn.png) | ![Trail at X 3 and Z −18](tests/gate.png) |

[Download MCRAY3.8xp](https://github.com/TimmyTurner51/Minecraft-CE/releases/download/v0.3.0-beta.1/MCRAY3.8xp) · [All releases](https://github.com/TimmyTurner51/Minecraft-CE/releases) · [Original MC3D](legacy/MC3D)

## Play

Use a TI-84 Plus CE set up for native programs, with LibLoad, GraphX and KeypadC installed. Transfer the .8xp with TI Connect CE and open it in your native program launcher. Back up your calculator before trying experimental builds. The textures are built in. World changes reset on exit. For CEmu use your own calculator ROM and CE libraries.

**First trip** — Press **0** to see coordinates. Hold **APPS** from the starting view to back down the trail, passing the gates at Z −8, −24 and −40. Use **MODE** to follow it back or tap **9** to return to the cabin.

| Key | Action |
| --- | --- |
| Arrows | Look around |
| MODE / APPS | Fly forward / back |
| ALPHA / STAT | Strafe left / right |
| 2nd / MATH | Rise / descend |
| Y=, WINDOW, ZOOM, TRACE, GRAPH | Grass, soil, log, leaves, planks |
| X,T,θ,n / DEL | Place / remove the targeted block, once per press |
| 0 / 9 | Toggle coordinates / return to spawn |
| ENTER | Replay the 20-pose cabin walk |
| VARS | Display settings. Use arrows, then VARS to return |
| CLEAR | Exit the game, or close the settings menu |

Aim at the cabin from spawn and tap X,T,θ,n. A grass block appears above the doorway. Tap DEL to undo. Selection uses the same ray as the center pixel and has an eight-block reach. The five stacks start at 64 each. Removing a matching material restores one up to 64. Stone is scenery and has no hotbar slot.

## World and limits

* X and Z run from −32,768 to 32,767. The world is 16 blocks high. The camera can fly and collides with solid cells. There is no gravity, mob simulation or player body yet.
* The game keeps a 34×34 patch of columns around the camera. Every column has 16 blocks. A one-cell guard on each side brings the traversal buffer to 23,328 bytes. Moving across a block boundary shifts the overlapping data and generates only incoming columns. A long jump rebuilds the patch.
* Each session can hold 512 changed blocks. Returning a cell to its generated material frees a slot. Changes survive travel and reset when the program exits. **9** checks the spawn column for a clear space. If it is completely filled, you stay where you are.
* The draw distance is shorter than the editable world. Distant terrain and thin edges can pop into view. Changing FOV and distance affects performance.

## Rendering

* While moving, render_core.asm casts 41×31 rays, including the right and lower neighbors. Each hit stores a color, face/material, fractional UV coordinates, a shaded texture pointer and depth. Two rows occupy 656 bytes. The crosshair gets its own exact center ray, independent of interpolated pixels.
* resolve.asm samples the original 16×16 tiles at intermediate UV positions where nearby face and material tags agree. Other samples reuse a hit color. The result is 80×60 with 4×4 LCD pixels per sample. Thin silhouettes can still step and steeply angled surfaces can shimmer. The extra samples improve texture detail inside a face.
* When input stops, the game traces every ray at 80×60 and then at 160×120. New input cancels refinement. The crosshair and hotbar use the full LCD.
* refresh.asm updates only the first boundary distance and fraction for each horizontal direction as you walk. The vertical descriptor is computed once per row. Textures are page aligned so the low byte of a pointer selects a texel.

## Test results

The cabin tour averaged **6.64 FPS** in the CEdev CEmu autotester. The same 20 poses on MCRAY2 averaged 6.59 FPS. Both runs agreed on the center ray’s editable block and face at every pose. The timer covers the scene, hotbar and swap after warm-up. See [per-frame readings](tests/timings.csv). The emulated clock runs at 32,768 ticks per second. Input, terrain and travel direction affect live speed.

The release checks cover 57 samples across block editing, a walk across Z = 0 and back, and a longer trip to X −1, Z −41. The edited world buffer matched on return and the original buffer matched after undo. [worldcheck.c](tests/worldcheck.c) also compares incremental and fully regenerated terrain at diagonal crossings and world limits, then fills and reuses the edit slots. To run this separate diagnostic, build it with worldgen.c and the project headers in an isolated CEdev project. The symbol `_result` becomes 0xA5 on success. It loops for debugger inspection, so use it only in an emulator.

## Build and test

Use CEdev 14.2 and run `make` from the project root. The release program runs with LibLoad, GraphX and KeypadC. To run the reference tests, place the downloaded program in `bin/MCRAY3.8xp`. In PowerShell with cemu-autotester on PATH, run `./tests/Test-MCRAY3.ps1 -Rom <ROM> -Libs <clibs.8xg>`. Results depend on the ROM, timing and release memory layout. The optional MCRAY3.lua meter targets this build. Check its symbol addresses against your linker map before using it with a rebuild.

For new captures, use a separate copy of the source tree. Build with `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DCAPTURE'` in PowerShell. Then run `python capture.py "path to ROM" "path to clibs.8xg"` with the CE autotester on PATH. This special build waits between frames. The script requests debug memory dumps with deliberately unmatched CRCs and validates the LCD pages, pose count and frame sizes. It writes captures.json with the palette, compressed indexed frames, clock ticks and target records. Keep the normal build for play.
