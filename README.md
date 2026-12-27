# Minecraft-CE · MCRAY5

A first-person voxel sandbox for TI-84 Plus CE. Generate a world from a six-digit seed, explore on either side of the original spawn, and save three worlds. This preview is for CEmu testing. [MCRAY2](https://github.com/TimmyTurner51/Minecraft-CE/releases/tag/v0.2.0) remains the hardware-tested release.

[Download MCRAY5.8xp](https://github.com/TimmyTurner51/Minecraft-CE/releases/download/v0.5.0-beta.1/MCRAY5.8xp) · [All releases](https://github.com/TimmyTurner51/Minecraft-CE/releases) · [Original MC3D](legacy/MC3D)

| MCRAY4 | MCRAY5 |
| --- | --- |
| ![High overlook before](tests/ridge-v4.png) | ![High overlook with hills](tests/ridge.png) |
| ![Valley before](tests/turn-v4.png) | ![Valley with hills](tests/turn.png) |

Press **7** for the high overlook. The comparison shows seed 84 at X 77.5, Y 50.5, Z −103.5 facing 25° and 80°. The MCRAY4 comparison build adds the same shortcut. The lower overlook is shown below.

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

The horizontal address space is 65,536 × 65,536 blocks. Height is 128, including underground layers. Only 29 × 29 × 22 cells near the camera are active. Padded guard cells stop the assembly ray traversal safely. The camera flies with point collisions. There are no mobs or gravity yet.

The generator blends seeded hill elevations and places groves, stone outcrops and deep hollows. A column index remembers ground and top heights. Altitude changes retain overlapping layers where possible.

A 32 × 32 grid samples the generated surface every four blocks. Moving across a grid line replaces one strip. When a ray misses the voxel window, the renderer samples terrain at forward depths of 12, 18, 24, 30 and 36 blocks at the default field of view. Wide angles use fewer distances to keep lookups inside the grid. The last few blocks of the detailed region keep their 16 × 16 tiles through three haze bands. During motion, adjacent misses can share a color. Each near ray still traverses the voxel grid independently.

Distant terrain omits trees, caves, buildings and player edits outside the active area. Coarse steps, abrupt transitions and clipped canopies can still appear. At high altitude the view fades to haze. Picking, collision, edits and the MC4 save format are unchanged.

| Linker measurement in bytes | MCRAY4 | MCRAY5 |
| --- | ---: | ---: |
| Padded block buffer | 23,064 | 23,064 |
| Column index | 1,922 | 1,922 |
| Horizontal direction tables | 12,288 | 11,160 |
| Distant height map | 0 | 1,024 |
| 512 live edit records | 3,072 | 3,072 |
| **Static zero-initialized data (BSS)** | **50,018** | **49,934** |
| Heap span before allocations | 10,672 | 10,756 |
| Code and constants in linked image | 24,500 | 26,889 |
| Compressed transfer file | 15,117 | 16,601 |

The first five rows are included in BSS. Combined image and BSS grew by 2,305 bytes. These figures exclude OS, stack, library and LCD usage. The linker heap budget describes potential space before allocations. Run `python tests/check_bounds.py` at the project root to verify the direction-table and terrain limits for all supported fields of view.

## Compact snapshots

Each slot alternates between two AppVars, named MC4S1A and MC4S1B through MC4S3A and MC4S3B. Keep both if exporting a slot. The game picks the newest valid copy using a sequence number, version and checksum. It writes to the other copy, verifies it and archives it if space is available without garbage collection. An unarchived copy can be lost on a RAM reset. Check the save message.

The 35-byte header stores the format, seed, position, orientation, stack counts, selected slot, edit count, generation and checksum. The first changed cell costs six bytes. Later nearby cells cost two bytes when each signed coordinate delta fits −8 through 7. Distant cells cost six. Restoring the original block releases its edit slot. Up to 512 differences can be stored. Unvisited areas and regenerated terrain consume no save space. Encoding uses the inactive LCD buffer, with no permanent compression buffer. Decoding runs on load.

| One snapshot | Payload | Save | Load |
| --- | ---: | ---: | ---: |
| Untouched | 35 B | | |
| One edit | 41 B | | |
| 512 edits in neighboring rows | 1,063 B | 91 ms | 83 ms |
| 512 scattered edits | 3,107 B | 233 ms | 161 ms |

Payload sizes exclude AppVar overhead. Three slots with both generations full can use 18,642 payload bytes. Times are MCRAY4 CEmu readings for the first and second snapshots in a slot, before rebuilding terrain. The interrupted-write test truncated the newest copy and recovered the previous one. The six-byte records in RAM allow direct editing during play.

## Benchmarks and tests

Each test uses 20 camera positions in CEdev's CEmu autotester. The clock covers rendering, hotbar and swap after the world window is ready. Terrain generation and input processing are outside the timed loop. The center ray picked the same targets in both builds.

| Motion test | MCRAY4 | MCRAY5 |
| --- | ---: | ---: |
| [Cabin walk](tests/timings.csv) | 6.53 FPS | 6.89 FPS |
| [Open valley turn](tests/horizon.csv) | 5.23 FPS | 4.82 FPS |

Open views spend more time on distant samples. The assembly renderer keeps texture coordinates in registers and sets the Y-step instruction once per row in the RAM-resident program.

The release suite covers 60 checks including seeded viewpoints, persistence and altitude. Two additional CEmu-only diagnostics use isolated CEdev builds. For tests/worldcheck.c include worldgen.c and project headers. For tests/savecheck.c also include inventory.c, texture.c and save.c, and build with -DSAVE_TEST in an empty emulator instance. Each diagnostic replaces main.c and loops for inspection. The 21st byte at _report is 0xA5 on success. Timing words use 32,768 ticks per second. The save diagnostic intentionally corrupts a test copy in its separate T4S1A / T4S1B namespace.

## Build and test

Use CEdev 14.2 and run `make` from the project root. The release program runs with LibLoad, GraphX, KeypadC and FileIOC. To run the reference tests, place the downloaded program in `bin/MCRAY5.8xp`. In PowerShell with cemu-autotester on PATH, run `./tests/Test-MCRAY5.ps1 -Rom <ROM> -Libs <clibs.8xg>`. Results depend on the ROM, timing and release memory layout. The optional MCRAY5.lua meter targets this build. Check its symbol addresses against your linker map before using it with a rebuild.

For new captures, use a separate copy of the source tree. Build with `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DCAPTURE'` in PowerShell. Then run `python capture.py "path to ROM" "path to clibs.8xg"` with the CE autotester on PATH. Add `-DHORIZON` alongside `-DCAPTURE` for the valley turn. This special build waits between frames. The script requests debug memory dumps with deliberately unmatched CRCs and validates the LCD pages, pose count and frame sizes. It writes captures.json with the palette, compressed indexed frames, clock ticks and target records. Keep the normal build for play.
