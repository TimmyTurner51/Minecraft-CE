# Minecraft-CE · MCRAY2

A first-person voxel sandbox with textured blocks, a five-slot hotbar and a hand-written eZ80 raycaster for TI-84 Plus CE. The Detail renderer samples the original 16×16 textures while moving, then sharpens to 160×120 when you stop. Tested on a TI-84 Plus CE Python and in CEmu.

![Cabin during movement](tests/motion.png)

[Download MCRAY2.8xp](https://github.com/TimmyTurner51/Minecraft-CE/releases/download/v0.2.0/MCRAY2.8xp) · [All releases](https://github.com/TimmyTurner51/Minecraft-CE/releases) · [Original MC3D](legacy/MC3D)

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
| ENTER | Replay the 20-pose cabin walk |
| VARS | Display settings. Use arrows, then VARS to return |
| CLEAR | Exit the game, or close the settings menu |

Aim at the cabin from spawn and tap X,T,θ,n. A grass block appears above the doorway. Tap DEL to undo. Selection uses the same ray as the center pixel and has an eight-block reach. The five stacks start at 64 each. Removing a matching material restores one up to 64. Stone is scenery and has no hotbar slot.

## Rendering

* While moving, render_core.asm casts 41×31 rays, including the right and lower neighbors. Each hit stores a color, face/material, fractional UV coordinates, a shaded texture pointer and depth. Two rows occupy 656 bytes. The crosshair gets its own exact center ray, independent of interpolated pixels.
* resolve.asm samples the original 16×16 tiles at intermediate UV positions where nearby face and material tags agree. Other samples reuse a hit color. The result is 80×60 with 4×4 LCD pixels per sample. Thin silhouettes can still step and steeply angled surfaces can shimmer. The extra samples improve texture detail inside a face.
* When input stops, the game traces every ray at 80×60 and then at 160×120. New input cancels refinement. The crosshair and hotbar use the full LCD.
* refresh.asm updates only the first boundary distance and fraction for each horizontal direction as you walk. The vertical descriptor is computed once per row. Textures are page aligned so the low byte of a pointer selects a texel.

## Measurements

The 20-pose tour averaged 6.59 FPS (151.73 ms/frame) in the final CEdev CEmu capture build. Applying the same tour harness to the earlier MCRAY renderer gave 7.13 FPS at 40×30 and 2.47 FPS at independently traced 80×60. The final build matched all 20 rendered frames and target records from the Detail experiment. See tests/timings.csv for per-frame data. A target of 255 in every field means no editable hit. Timings use the emulated 32,768 Hz clock around scene rendering, hotbar and swap, after a warm-up. Real gameplay includes input and logic. The emulator's LCD refresh rate differs from game FPS.

The linked BSS occupies 35,915 bytes, down from 43,177 in MCRAY. The linker shows a 24,775-byte heap range. This measures the available address range before allocations. The world remains one bounded 16³ chunk with point collisions and a padded traversal cache. A larger world would need streaming or a moving local cache and explicit seam tests. There are no mobs, persistence or gravity yet.

## Build and test

Use CEdev 14.2 and run `make` from the project root. The release program runs with LibLoad, GraphX and KeypadC. To run the reference tests, place the downloaded program in `bin/MCRAY2.8xp`. In PowerShell with cemu-autotester on PATH, run `./tests/Test-MCRAY2.ps1 -Rom <ROM> -Libs <clibs.8xg>`. Results depend on the ROM, timing and release memory layout. The optional MCRAY2.lua meter targets this build. Check its symbol addresses against your linker map before using it with a rebuild.

For new captures, use a separate copy of the source tree. Build with `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DCAPTURE'` in PowerShell. Then run `python capture.py "path to ROM" "path to clibs.8xg"` with the CE autotester on PATH. This special build waits between frames. The script requests debug memory dumps with deliberately unmatched CRCs and validates the LCD pages, pose count and frame sizes. It writes captures.json with the palette, compressed indexed frames, clock ticks and target records. Keep the normal build for play.



