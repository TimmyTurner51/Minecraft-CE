# Minecraft-CE · MCRAY6

A first-person voxel sandbox for TI-84 Plus CE. Generate a world from a six-digit seed, explore on either side of the original spawn, and save three worlds. This preview is for CEmu testing. [MCRAY2](https://github.com/TimmyTurner51/Minecraft-CE/releases/tag/v0.2.0) remains the hardware-tested release.

[Download MCRAY6.8xp](https://github.com/TimmyTurner51/Minecraft-CE/releases/download/v0.6.0-beta.1/MCRAY6.8xp) · [All releases](https://github.com/TimmyTurner51/Minecraft-CE/releases) · [Original MC3D](legacy/MC3D)

Press **6** to try the valley benchmark. It returns to your position and shows the average FPS for the last 19 frames until the next input. Seed 84 with default display settings matches the test route. Saved worlds retain the MC4 format.

| MCRAY4 | MCRAY6 |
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
| 6 | Run the valley turn and display FPS |
| ENTER | Replay the cabin tour |
| VARS | FOV, distance and sky tone |
| CLEAR | Exit |

## Terrain and RAM budget

The horizontal address space is 65,536 × 65,536 blocks. Height is 128, including underground layers. Only 29 × 29 × 22 cells near the camera are active. Padded guard cells stop the assembly ray traversal safely. The camera flies with point collisions. There are no mobs or gravity yet.

The generator blends seeded hill elevations and places groves, stone outcrops and deep hollows. A column index remembers ground and top heights. Altitude changes retain overlapping layers where possible.

A 32 × 32 grid samples the generated surface every four blocks. Moving across a grid line replaces one strip. When a ray misses the voxel window, the renderer samples terrain at forward depths of 12, 18, 24, 30 and 36 blocks at the default field of view. Wide angles use fewer distances to keep lookups inside the grid. The last few blocks of the detailed region keep their 16 × 16 tiles through three haze bands. During motion, adjacent misses can share a color. Each near ray still traverses the voxel grid independently.

Distant terrain omits trees, caves, buildings and player edits outside the active area. Coarse steps, abrupt transitions and clipped canopies can still appear. At high altitude the view fades to haze. Picking, collision, edits and the MC4 save format are unchanged.

### Empty-space skipping

On a block crossing or an edit, `skyline.asm` reads the existing column tops into 36 regions. The camera column belongs to both directions on each axis. The game includes placed blocks and keeps the generated ceiling after a removal. A stale high ceiling can cost time but cannot hide a lower block.

The renderer builds a 16 × 16 table of maximum heights over the horizontal rectangles each ray can reach. Per row it computes the lowest possible cell using the same fixed-point crossing times as traversal. Rows below every ceiling go straight to traversal. Rows above every ceiling go straight to the distant landscape. In between, an eZ80 lookup checks each ray and skips only if its lowest cell is strictly above the relevant ceiling. The editing ray always does full traversal.

To reduce RAM reads, the assembly patches row constants into the RAM-resident loop once per row. A vertical crossing also reuses the previous horizontal comparison. Distant grid rebuilds share four height samples per patch outside the spawn area. CPU, flash timing and LCD settings stay unchanged.

| Linker measurement in bytes | MCRAY5 | MCRAY6 |
| --- | ---: | ---: |
| Padded block buffer | 23,064 | 23,064 |
| Column index | 1,922 | 1,922 |
| Horizontal direction tables | 11,160 | 11,160 |
| Distant height map | 1,024 | 1,024 |
| Region and direction ceilings | 0 | 292 |
| 512 live edit records | 3,072 | 3,072 |
| **Static zero-initialized data (BSS)** | **49,934** | **50,216** |
| Heap span before allocations | 10,756 | 10,474 |
| Code and constants in linked image | 26,889 | 30,213 |
| Compressed transfer file | 16,601 | 18,497 |

The first six rows are included in BSS. Combined image and BSS grew by 3,606 bytes. These figures exclude OS, stack, library and LCD usage. The linker heap budget describes potential space before allocations. Run `python tests/check_bounds.py` at the project root to verify the direction-table, terrain and rectangle limits.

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

Each capture uses 20 camera positions in CEdev's CEmu autotester. The clock covers rendering, hotbar and swap after the nearby world window is ready. The first valley pose includes rebuilding the distant grid and preparing the ceilings. Steady results omit that first frame. The palette, LCD pixels and center targets matched MCRAY5 across all 40 frames.

| Motion test | MCRAY5 | MCRAY6 |
| --- | ---: | ---: |
| [Cabin walk, all 20 frames](tests/timings.csv) | 6.89 FPS | 6.99 FPS |
| [Valley turn, all 20 frames](tests/horizon.csv) | 4.82 FPS | 6.56 FPS |
| Valley turn, frames 2 through 20 | 5.14 FPS | 6.76 FPS |
| First valley frame | 455.57 ms | 238.22 ms |

A control build of MCRAY6 with the same terrain and assembly optimizations forced full traversal by setting minCap to 255 at the end of ceiling(). It averaged 5.49 FPS on frames 2 through 20. Skipping increased steady FPS by 23.2% in that comparison. The images and targets matched.

The interactive release measured 6.48 FPS in the live CEmu profile using **6**. The release and capture builds run under different conditions. Compare like runs on the same seed. The in-game readout excludes the trip to the overlook, the first frame, input polling and the return trip.

The release suite covers 60 checks including seeded viewpoints, persistence and altitude. Timed movement covers more distance in this build. The additional `tests/skycheck.c` diagnostic compares 26 pairs of frames with skipping enabled and disabled, including high-altitude placement and removal, wide and narrow views, and cell crossings. It compares three distant grids with direct terrain sampling as well. Build it in a separate directory with the project headers, assembly sources, options.c, texture.c and worldgen.c. Include render.c via the diagnostic only. The result bytes at `_report` should be `A5 1A`.

Two additional CEmu-only diagnostics use isolated CEdev builds. For tests/worldcheck.c include worldgen.c and project headers. For tests/savecheck.c also include inventory.c, texture.c and save.c, and build with -DSAVE_TEST in an empty emulator instance. Each diagnostic replaces main.c and loops for inspection. The 21st byte at _report is 0xA5 on success. Timing words use 32,768 ticks per second. The save diagnostic intentionally corrupts a test copy in its separate T4S1A / T4S1B namespace.

## Build and test

Use CEdev 14.2 and run `make` from the project root. The release program runs with LibLoad, GraphX, KeypadC and FileIOC. To run the reference tests, place the downloaded program in `bin/MCRAY6.8xp`. In PowerShell with cemu-autotester on PATH, run `./tests/Test-MCRAY6.ps1 -Rom <ROM> -Libs <clibs.8xg>`. Results depend on the ROM, timing and release memory layout. The optional MCRAY6.lua meter targets this build. Check its symbol addresses against your linker map before using it with a rebuild.

For new captures, use a separate copy of the source tree. Build with `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DCAPTURE'` in PowerShell. Then run `python capture.py "path to ROM" "path to clibs.8xg"` with the CE autotester on PATH. Add `-DHORIZON` alongside `-DCAPTURE` for the valley turn. This special build waits between frames. The script requests debug memory dumps with deliberately unmatched CRCs and validates the LCD pages, pose count and frame sizes. It writes captures.json with the palette, compressed indexed frames, clock ticks and target records. Keep the normal build for play.
