# Minecraft-CE · MCRAY7

A first-person voxel sandbox for TI-84 Plus CE. Generate a world from a six-digit seed, explore on either side of the original spawn, and save three worlds. This preview is for CEmu testing. [MCRAY2](https://github.com/TimmyTurner51/Minecraft-CE/releases/tag/v0.2.0) remains the hardware-tested release.

[Download MCRAY7.8xp](https://github.com/TimmyTurner51/Minecraft-CE/releases/download/v0.7.0-beta.1/MCRAY7.8xp) · [All releases](https://github.com/TimmyTurner51/Minecraft-CE/releases) · [Original MC3D](legacy/MC3D)

MCRAY7 reached **10.07 FPS** on the valley turn in live CEmu at 100% speed. Performance varies with the view. Press **6** to try the valley benchmark. It returns to your position and shows the average FPS for the last 19 frames until the next input. Seed 84 with default display settings matches the test route. Saved worlds retain the MC4 format.

| MCRAY4 | MCRAY7 |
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

MCRAY7 also skips air on rays that hit blocks. The eZ80 code in `refresh.asm` advances the horizontal crossing clocks to a forward depth of three blocks near the ground or six higher up. Each row supplies the vertical displacement and crossing time. Before jumping, the renderer checks a layer mask for the whole box swept between the camera and the candidate endpoint. Occupied boxes, out-of-range offsets and unsafe vertical boundaries fall back to the original traversal. A successful jump resumes at the exact next crossing, preserving ties and texture coordinates.

For six-block jumps a second height check covers the remaining horizontal range. High edits disable this rejection for any row they could affect. The mask and height tables are rebuilt when the camera changes cells or the world changes. Turns reuse the row projection when pitch, elevation and settings permit. The assembly also patches constants in RAM, steps between distant samples by addition and copies repeated scanlines using LDIR. CPU, flash timing and LCD settings stay unchanged.

| Linker measurement in bytes | MCRAY6 | MCRAY7 |
| --- | ---: | ---: |
| Padded block buffer | 23,064 | 23,064 |
| Column index | 1,922 | 1,922 |
| Horizontal direction tables | 11,160 | 14,880 |
| Distant height map | 1,024 | 1,024 |
| Region and direction ceilings | 292 | 292 |
| Jump masks, tail heights and pointers | 0 | 1,280 |
| 512 live edit records | 3,072 | 3,072 |
| **Static zero-initialized data (BSS)** | **50,216** | **54,120** |
| Heap span before allocations | 10,474 | 6,570 |
| Code and constants in linked image | 30,213 | 32,586 |
| Compressed transfer file | 18,497 | 19,806 |

The first seven rows are selected parts of BSS. Reusing the reciprocal table and indexing a quarter-wave sine table offset some of the new memory cost. Combined linked image and BSS grew by 6,277 bytes. The heap figure is the linker span before allocations. These figures exclude OS, stack, library and LCD usage. The two-pass height calculation temporarily uses an 870-byte stack array. Run `python tests/check_bounds.py` at the project root to verify direction and rectangle bounds.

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

The live release measured **10.07 FPS** using **6** at 100% CEmu speed. The previous live release measured 6.48 FPS. The in-game readout excludes travel to the overlook, the first frame, input polling before each render and the return trip. This is a turn in place. Walking across a block boundary also requires terrain updates.

The separate capture build uses 20 poses per route in CEdev's CEmu autotester. Timings include rendering, hotbar and swap after the active world window is ready. The first valley frame includes rebuilding the distant grid and ceilings. Compare results within each test setup. The palette, LCD pixels and center targets matched MCRAY6 and the no-jump control on all 40 frames.

| Motion test | MCRAY6 | MCRAY7 without jumps | MCRAY7 |
| --- | ---: | ---: | ---: |
| [Cabin walk, all 20 frames](tests/timings.csv) | 6.99 FPS | 7.47 FPS | 8.16 FPS |
| [Valley turn, all 20 frames](tests/horizon.csv) | 6.56 FPS | 7.46 FPS | 10.01 FPS |
| Valley turn, frames 2 through 20 | 6.76 FPS | 7.80 FPS | 10.58 FPS |
| First valley frame | 238.22 ms | 245.67 ms | 203.64 ms |

To reproduce the control, insert `layerMask=255;` immediately before `emptyRow=rowFloor<=minCap` in render.c in a separate capture build. This keeps the MCRAY6 whole-ray rejection and all new setup work, while disabling both the partial jump and its follow-up height check. Enabling those two changes increased steady valley FPS by 35.7%. In a separate counter build, 6,837 of 7,444 textured hits followed a successful jump. Of 14,813 total jumps, 4,004 went straight to the distant landscape after the second height check. Counter instrumentation is excluded from the timings.

The release suite covers 60 checks including seeded views, persistence and altitude. The five timing-sensitive altitude and movement checks were updated for this faster build. The additional `tests/skycheck.c` diagnostic compares 40 frame pairs against full traversal, including placed and removed blocks, cell crossings, high views, multiple resolutions, FOV and distance settings. It also compares three distant grids with direct terrain sampling. Build it in a separate directory with the project headers, assembly sources, options.c, texture.c and worldgen.c. Include render.c via the diagnostic only. The result bytes at `_report` should be `A5 28`.

Two additional CEmu-only diagnostics use isolated CEdev builds. For tests/worldcheck.c include worldgen.c and project headers. For tests/savecheck.c also include inventory.c, texture.c and save.c, and build with -DSAVE_TEST in an empty emulator instance. Each diagnostic replaces main.c and loops for inspection. The 21st byte at _report is 0xA5 on success. Timing words use 32,768 ticks per second. The save diagnostic intentionally corrupts a test copy in its separate T4S1A / T4S1B namespace.

## Build and test

Use CEdev 14.2 and run `make` from the project root. The release program runs with LibLoad, GraphX, KeypadC and FileIOC. To run the reference tests, place the downloaded program in `bin/MCRAY7.8xp`. In PowerShell with cemu-autotester on PATH, run `./tests/Test-MCRAY7.ps1 -Rom <ROM> -Libs <clibs.8xg>`. Results depend on the ROM, timing and release memory layout. The optional MCRAY7.lua meter targets this build. Check its symbol addresses against your linker map before using it with a rebuild.

For new captures, use a separate copy of the source tree. Build with `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DCAPTURE'` in PowerShell. Then run `python capture.py "path to ROM" "path to clibs.8xg"` with the CE autotester on PATH. Add `-DHORIZON` alongside `-DCAPTURE` for the valley turn. This special build waits between frames. The script requests debug memory dumps with deliberately unmatched CRCs and validates the LCD pages, pose count and frame sizes. It writes captures.json with the palette, compressed indexed frames, clock ticks and target records. Keep the normal build for play.
