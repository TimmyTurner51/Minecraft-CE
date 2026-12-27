# Minecraft-CE · MCRAY8

A first-person voxel sandbox for TI-84 Plus CE. Generate a world from a six-digit seed, explore on either side of the original spawn, and save three worlds. This preview is for CEmu testing. [MCRAY2](https://github.com/TimmyTurner51/Minecraft-CE/releases/tag/v0.2.0) remains the hardware-tested release.

[Download MCRAY8.8xp](https://github.com/TimmyTurner51/Minecraft-CE/releases/download/v0.8.0-beta.1/MCRAY8.8xp) · [All releases](https://github.com/TimmyTurner51/Minecraft-CE/releases) · [Original MC3D](legacy/MC3D)

Press **ENTER** for the cabin walk or **6** for the valley turn. Each benchmark returns to your position and displays game FPS until the next input. At 100% speed in live CEmu, the cabin measured **9.66 to 9.67 FPS** and the valley measured **11.72 FPS**. Use seed 84 and default display settings to repeat the test. Saved worlds retain the MC4 format.

| MCRAY4 | MCRAY8 |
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
| ENTER | Run the cabin walk and display FPS |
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

The renderer also skips air on rays that hit blocks. The eZ80 code in `refresh.asm` advances the horizontal crossing clocks to a forward depth of three blocks near the ground or six higher up. Each row supplies the vertical displacement and crossing time. Before jumping, the renderer checks a layer mask for the whole box swept between the camera and the candidate endpoint. Occupied boxes, out-of-range offsets and unsafe vertical boundaries fall back to the original traversal. A successful jump resumes at the exact next crossing, preserving ties and texture coordinates.

For six-block jumps a second height check covers the remaining horizontal range. High edits disable this rejection for any row they could affect. The mask and height tables are rebuilt when the camera changes cells or the world changes. Turns reuse the row projection when pitch, elevation and settings permit. The assembly also patches constants in RAM, steps between distant samples by addition and copies repeated scanlines using LDIR. CPU, flash timing and LCD settings stay unchanged.

### Dense terrain

The renderer starts a single keypad scan and reads the completed scan while drawing subsequent rows. This overlaps keypad latency with drawing. View-plane bounds limit horizontal table updates to the magnitudes in view. The ground-level jump at fields of view up to 90 degrees needs only an 11 × 11 region scan. The other configurations retain the larger scan.

During movement, the eZ80 keeps two LCD row pointers in one register bank and texture coordinates, depth and face information in the other. It skips interior ray samples and scanline copies behind the opaque hotbar. The edges retain the samples needed for texture interpolation and distant color sharing. If the hotbar changes size, opacity or position, update the clipping in render.c and resolve.asm together or set opaqueBar to false.

| Linker measurement in bytes | MCRAY7 | MCRAY8 |
| --- | ---: | ---: |
| Padded block buffer | 23,064 | 23,064 |
| Column index | 1,922 | 1,922 |
| Horizontal direction tables | 14,880 | 14,880 |
| Distant height map | 1,024 | 1,024 |
| Region and direction ceilings | 292 | 292 |
| Jump masks, tail heights and pointers | 1,280 | 1,280 |
| 512 live edit records | 3,072 | 3,072 |
| Texture storage including alignment allowance | 6,399 | 5,119 |
| **Static zero-initialized data (BSS)** | **54,120** | **52,862** |
| Heap span before allocations | 6,570 | 7,828 |
| Code and constants in linked image | 32,586 | 33,872 |
| Compressed transfer file | 19,806 | 20,627 |

The first eight rows are selected parts of BSS. Only 19 of the original 24 texture and shade combinations are used. Keeping those 19 pages saves 1,280 bytes while retaining the 16 × 16 tiles. Static data shrank by 1,258 bytes after other changes. The linked image grew by 1,286 bytes, giving a net increase of 28 bytes for image plus BSS. The heap figure is a linker budget before allocations. These figures exclude OS, stack, library and LCD usage. The two-pass height calculation temporarily uses an 870-byte stack array. Run `python tests/check_bounds.py` at the project root to check the direction cache, jump extents and rectangle bounds.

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

The release displayed **9.67 and 9.66 FPS** on two cabin walks at 100% CEmu speed. ENTER averages all 20 cabin poses. The valley turn displayed **11.72 FPS**, up from 10.07 in MCRAY7. The valley readout excludes the first pose to keep the previous steady-turn comparison.

The separate capture build pauses between poses for CEdev's CEmu autotester. The clock covers rendering, hotbar and swap after the active world window is ready. Travel to and from the route, moving the active world window and pre-frame input polling are outside the timer. The first valley frame includes rebuilding the distant grid and ceilings. Compare like runs within each setup.

| Capture test | MCRAY7 | MCRAY8 |
| --- | ---: | ---: |
| [Cabin walk, all 20 frames](tests/timings.csv) | 8.16 FPS | 10.04 FPS |
| [Valley turn, all 20 frames](tests/horizon.csv) | 10.01 FPS | 11.67 FPS |
| Valley turn, frames 2 through 20 | 10.58 FPS | 12.38 FPS |
| First valley frame | 203.64 ms | 180.27 ms |

The cabin capture gained 23% in FPS. Individual frames took 87.52 to 110.93 ms. Palette, LCD pixels and center targets matched MCRAY7 for all 40 standard captures and 20 additional poses varying camera angles, field of view, fractional position and render distance.

The release suite covers 60 checks including seeded views, persistence and altitude. The five timing-sensitive altitude and movement checks were updated for this faster build. The additional `tests/skycheck.c` diagnostic compares 40 frame pairs against full traversal, including placed and removed blocks, cell crossings, high views, multiple resolutions, FOV and distance settings. It also compares three distant grids with direct terrain sampling. Build it in a separate directory with the project headers, assembly sources, options.c, texture.c and worldgen.c. Include render.c via the diagnostic only. The result bytes at `_report` should be `A5 28`.

Two additional CEmu-only diagnostics use isolated CEdev builds. For tests/worldcheck.c include worldgen.c and project headers. For tests/savecheck.c also include inventory.c, texture.c and save.c, and build with -DSAVE_TEST in an empty emulator instance. Each diagnostic replaces main.c and loops for inspection. The 21st byte at _report is 0xA5 on success. Timing words use 32,768 ticks per second. The save diagnostic intentionally corrupts a test copy in its separate T4S1A / T4S1B namespace.

## Build and test

Use CEdev 14.2 and run `make` from the project root. The release program runs with LibLoad, GraphX, KeypadC and FileIOC. To run the reference tests, place the downloaded program in `bin/MCRAY8.8xp`. In PowerShell with cemu-autotester on PATH, run `./tests/Test-MCRAY8.ps1 -Rom <ROM> -Libs <clibs.8xg>`. Results depend on the ROM, timing and release memory layout. The optional MCRAY8.lua meter targets this build. Check its symbol addresses against your linker map before using it with a rebuild.

For new captures, use a separate copy of the source tree. Build with `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DCAPTURE'` in PowerShell. Then run `python capture.py "path to ROM" "path to clibs.8xg"` with the CE autotester on PATH. Add `-DHORIZON` alongside `-DCAPTURE` for the valley turn. This special build waits between frames. The script requests debug memory dumps with deliberately unmatched CRCs and validates the LCD pages, pose count and frame sizes. It writes captures.json with the palette, compressed indexed frames, clock ticks and target records. Keep the normal build for play.
