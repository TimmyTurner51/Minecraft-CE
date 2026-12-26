# Minecraft-CE · MCRAY4

A first-person voxel sandbox for TI-84 Plus CE. Generate a world from a six-digit seed, explore on either side of the original spawn, and save three worlds. This preview is for CEmu testing. [MCRAY2](https://github.com/TimmyTurner51/Minecraft-CE/releases/tag/v0.2.0) remains the hardware-tested release.

[Download MCRAY4.8xp](https://github.com/TimmyTurner51/Minecraft-CE/releases/download/v0.4.0-beta.1/MCRAY4.8xp) · [All releases](https://github.com/TimmyTurner51/Minecraft-CE/releases) · [Original MC3D](legacy/MC3D)

| Seed 84 | Seed 789012 |
| --- | --- |
| ![A grass valley](tests/seed84.png) | ![A wooded ridge](tests/seed789012.png) |

These are CEmu captures at X 77, Z −104. The camera height follows the ground. The starting cabin and trail are shared landmarks. Press **8** for the overlook, **9** for home, and **0** to toggle coordinates.

## Play in CEmu

Use your own CE ROM and CE libraries with LibLoad, GraphX, KeypadC and FileIOC. Keep the same emulator state between sessions. Starting with a fresh ROM omits the previous calculator's AppVars. Use a separate emulator profile for experiments.

**PRGM** opens Worlds. Select one of three slots with left or right. **1** saves, **2** loads and **3** starts a new world. Enter a number from 0 to 999999, then press ENTER and confirm. DEL erases a digit. CLEAR cancels. A new game starts on seed 84. Loading and starting a new seed replace unsaved changes. Exiting does not autosave.

| Worlds menu | First save |
| --- | --- |
| ![Choose a slot](tests/menu.png) | ![Archived checkpoint](tests/saved.png) |

| Key | Action |
| --- | --- |
| Arrows | Look around |
| MODE / APPS | Fly forward or backward |
| ALPHA / STAT | Strafe left or right |
| 2nd / MATH | Rise or descend |
| Y=, WINDOW, ZOOM, TRACE, GRAPH | Select grass, soil, log, leaves or planks |
| X,T,θ,n / DEL | Place or remove a targeted block |
| ENTER | Replay the cabin tour |
| VARS | FOV, distance and sky tone |
| CLEAR | Exit |

## Terrain and RAM budget

The horizontal address space is 65,536 × 65,536 blocks. Height is 128, including underground layers. Only 29 × 29 × 22 cells near the camera are active. Padded guard cells stop the assembly ray traversal safely. The camera flies with point collisions. The short view distance can leave sky below you at high altitude. There are no mobs or gravity yet.

The generator blends seeded hill elevations on a grid and places groves, stone outcrops and deep hollows. The starting meadow and trail ease into the seeded landscape. A column index remembers ground and top heights. When altitude changes, the renderer retains overlapping layers and fills incoming air or stone directly where possible.

| Linker measurement in bytes | MCRAY3 | MCRAY4 |
| --- | ---: | ---: |
| Padded block buffer | 23,328 | 23,064 |
| Column index | 0 | 1,922 |
| Horizontal direction tables | 16,384 | 12,288 |
| 512 live edit records | 3,072 | 3,072 |
| **All static zero-initialized data (BSS)** | **52,399** | **50,018** |
| Linker heap span before allocations | 8,291 | 10,672 |
| Linked program image including code and constants | 16,316 | 24,500 |
| Compressed transfer file | 10,476 | 15,117 |

The first four rows are included in BSS. The linked program plus BSS grew by 5,803 bytes. These figures exclude OS, stack, library and LCD usage. The heap span is a linker budget, not measured free system RAM. The 10,672 bytes are potential space for future systems. For example, 32 simulated entities at a hypothetical 32 bytes each would need 1,024 bytes before AI, rendering and assets.

## Compact snapshots

Each slot alternates between two AppVars, named MC4S1A and MC4S1B through MC4S3A and MC4S3B. Keep both if exporting a slot. The game picks the newest valid copy using a sequence number, version and checksum. It writes to the other copy, verifies it and archives it if space is available without garbage collection. An unarchived copy can be lost on a RAM reset. Check the save message.

The 35-byte header stores the format, seed, position, orientation, stack counts, selected slot, edit count, generation and checksum. The first changed cell costs six bytes. Later nearby cells cost two bytes when each signed coordinate delta fits −8 through 7. Distant cells cost six. Restoring the original block releases its edit slot. Up to 512 differences can be stored. Unvisited areas and regenerated terrain consume no save space. Encoding uses the inactive LCD buffer, with no permanent compression buffer. Decoding runs on load.

| One snapshot | Payload | Save | Load |
| --- | ---: | ---: | ---: |
| Untouched | 35 B | | |
| One edit | 41 B | | |
| 512 edits in neighboring rows | 1,063 B | 91 ms | 83 ms |
| 512 scattered edits | 3,107 B | 233 ms | 161 ms |

Payload sizes exclude AppVar overhead. Three slots with both generations full can use 18,642 payload bytes. Times are CEmu readings for the first and second snapshots in a slot, before rebuilding terrain. The interrupted-write test truncated the newest copy and recovered the previous one. The six-byte records in RAM allow direct editing during play.

## Benchmarks and tests

In CEmu the 20-pose cabin tour averaged 6.53 FPS, compared with 6.64 FPS in MCRAY3. See [frame times](tests/timings.csv). A terrain-only diagnostic at X 77, Y 42, Z −104 measured 491 ms for a cold patch, 21–23 ms for horizontal updates, 38 ms for a diagonal step and 71 ms for the tested vertical shift. A full rebuild previously took 889 ms. These costs depend on terrain and edit count. Both renderers use an exact center ray for selecting faces and resample 16×16 tiles between matching hits while moving.

The automated tests cover 56 release checks. Two additional CEmu-only diagnostics use isolated CEdev builds. For tests/worldcheck.c include worldgen.c and project headers. For tests/savecheck.c also include inventory.c, texture.c and save.c, and build with -DSAVE_TEST in an empty emulator instance. Each diagnostic replaces main.c and loops for inspection. The 21st byte at _report is 0xA5 on success. Timing words use 32,768 ticks per second. The save diagnostic intentionally corrupts a test copy in its separate T4S1A / T4S1B namespace.

## Build and test

Use CEdev 14.2 and run `make` from the project root. The release program runs with LibLoad, GraphX, KeypadC and FileIOC. To run the reference tests, place the downloaded program in `bin/MCRAY4.8xp`. In PowerShell with cemu-autotester on PATH, run `./tests/Test-MCRAY4.ps1 -Rom <ROM> -Libs <clibs.8xg>`. Results depend on the ROM, timing and release memory layout. The optional MCRAY4.lua meter targets this build. Check its symbol addresses against your linker map before using it with a rebuild.

For new captures, use a separate copy of the source tree. Build with `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DCAPTURE'` in PowerShell. Then run `python capture.py "path to ROM" "path to clibs.8xg"` with the CE autotester on PATH. This special build waits between frames. The script requests debug memory dumps with deliberately unmatched CRCs and validates the LCD pages, pose count and frame sizes. It writes captures.json with the palette, compressed indexed frames, clock ticks and target records. Keep the normal build for play.
