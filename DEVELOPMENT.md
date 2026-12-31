# MCCE development notes

[Overview](README.md) · [Player guide](PLAYING.md) · [Build and test](#build-and-test) · [Original MC3D](legacy/MC3D)

A first-person voxel sandbox for TI-84 Plus CE. Generate a world from a six-digit seed, explore on either side of the original spawn, and save three worlds. This preview is for CEmu testing. [MCRAY2](https://github.com/TimmyTurner51/Minecraft-CE/releases/tag/v0.2.0) remains the hardware-tested release.

## Title and overlays

The title renders seed 84 with its own camera and draws the MCCE letters from bit masks. The two LCD pages hold the scene and menus. The game uses 56,657 bytes of zero-initialized data, including three bytes for the crosshair intersection distance. The linker leaves a 4,033-byte heap span before allocations. This excludes runtime stack and library usage. The linked image is 79,362 bytes. The transfer file is 46,645 bytes. Saves are unchanged.

### Moving views

| Fixed scenes on seed 84 in CEmu | FPS | Mob drawing per frame |
| --- | ---: | ---: |
| Empty route | 9.47 | 0.01 ms |
| Three pigs | 10.61 | 33.95 ms |
| Cow, sheep and hen | 11.04 | 30.30 ms |
| Zombie, spider and sheep | 9.04 | 48.14 ms |
| Descent looking down 79 degrees | 11.24 | 12.88 ms |

Run `python tests/profile_motion.py "path to ROM" "path to clibs.8xg"` with CEdev and cemu-autotester on PATH. The script builds an isolated copy, warms the scene, then times 16 frames per route and 24 for the descent. It checks for three projected mobs on each populated horizontal frame. Bodies can overlap. The 32,768 Hz clock covers three simulation ticks, terrain, models, the hotbar, health and swap. It excludes player physics. The night route previously averaged 7.42 FPS. Terrain fell from 72.18 to 52.18 ms and mob drawing from 52.68 to 48.14 ms. The slowest night frame took about 134 ms. Close encounters can still dip below 9 FPS.

Moving terrain uses 40 x 30 ray cells reconstructed at 80 x 60. Two projected mobs, a herd span of at least 56 pixels or a downward pitch of 40 degrees selects 32 x 24 cells reconstructed at 64 x 48. With three projected mobs outside menus the renderer uses 32 x 16 cells reconstructed at 64 x 32. This reduces vertical detail in distant terrain. For about two blocks of forward depth, the assembly resolver checks four adjacent hits for matching face keys and similar depth. It samples the 16 x 16 tile on a finer 4 x 4 grid in those cells without casting extra rays. Silhouettes retain coarse sampling. Stationary refinement reaches 160 x 120.

### Models and simulation

The CE renderer uses original 8 x 8 indexed face art. The eZ80 vertex routine reuses 72 bytes of temporary terrain storage for the box transform. Thin textured spans use a midpoint sample. Pig proportions follow the PSP project's model measurements in sixteenths of a block. The torso is 16 long, 8 high and 10 wide. The head is an 8-unit cube, the snout is 4 wide, 3 high and 1 deep, and opposite pairs of legs rotate around hips 5 units fore and aft and 3 units to either side. Three extra fractional bits in model space, rounded vertex projection, scanline centre sampling and fractional UV steps reduce wobble. The eZ80 rasterizer clips horizontal spans with a 47-sample guard band.

The renderer sorts mobs from far to near using an 8 x 8 terrain depth grid. Both moving and stationary mobs use 2 x 2 LCD pixels per sample. At rest the hidden page holds clean terrain on even scanlines. The game draws into the odd lines and publishes completed pairs around the HUD, including during terrain refinement. The Lua swap meter excludes these updates. Texture interpolation is affine. At close range, clipping, overlaps, distortion and partial LCD updates remain possible.

Three slots are recycled as the player leaves the active area. Spawn attempts use the seeded random stream, terrain height, player position and camera bearing. Walking checks a footprint in the live voxel window and allows a one-block step. Hostiles steer in eight directions and can get stuck. Enemy contact checks cover at six points. A player swing clips the camera ray against the animated model boxes and walks the intervening voxel boundaries up to the nearest surface. The benchmark routes do not swing. Health, time and mob state reset on load. The sun uses the CE clock directly. Each cycle lasts 120 seconds, including eight seconds each for dusk and dawn. The marker below the hearts advances every two seconds. Paused menus freeze the simulation. Live menus allow movement without contact damage.

Run `python tests/check_wildlife.py "path to ROM" "path to clibs.8xg"` after building to check spawning, night attacks, travel and respawn in the regular game. The test uses symbol dumps from the matching linker map. Run `python tests/check_day.py "path to ROM" "path to clibs.8xg"` to compare elapsed time at rest, in motion and in paused and live menus.

### Live menus

Live updates redraw the top 36 pixels and both 8-pixel margins. The top uses six rows of 41 rays and the sides use two rays per remaining row. The panel hides complete parts and partial spans. Paused menus keep the world and the herd still.

In the earlier wildlife preview with three slots, the live backpack averaged 73.34 ms per completed redraw (13.64 FPS) while walking at the default angle and 81.47 ms (12.27 FPS) looking down. The panel covers part or all of the mobs. A separate downward run caught 12 of 12 navigation taps with a mean 15.55 ms from detection to swap and a peak of 26.37 ms. Times exclude the initial keypad scan and physical LCD latency.

To capture an orbit around a single walking pig, run `python tests/orbit.py` in a disposable source copy before building the capture program below. The script edits the copy's camera and pig setup. For the standalone texture test, use the same makefile and icon with only `src/quad.asm` and `tests/quadcheck.c` copied to `src/main.c`. The two bytes at `_report` should be `A5 05` after the checks for texture orientation, wide spans, cropping, terrain occlusion, panel edges, the hotbar and clean idle scanlines.

Build `tests/resolvecheck.c` as main.c with only resolve.asm and GraphX to test the 10 x 15 terrain patches. The expected report is `A5 05` for both guard rows and all four sample bands.

### Earlier title preview measurements

| Background | Mean completed redraw | Mean arrow detection to swap | Taps detected |
| --- | ---: | ---: | ---: |
| Paused | No redraw | 12.51 ms | 12/12 |
| Live, visible margins | 110.34 ms | 12.58 ms | 12/12 |
| Live, whole moving view | 140.99 ms | 12.86 ms | 12/12 |

The test holds MODE and then APPS at the cabin while tapping Right six times and Left six times, 45 ms per press. Paused keeps the same pose. The whole-view comparison uses normal moving detail and restores the panel afterward. The times exclude the wait for the first key scan and physical display latency. Interrupted draws are excluded from redraw time. A second run walking without cursor input averaged 112.07 ms per frame (about 8.9 FPS). This test has no mobs.

To reproduce the comparison, use a separate working copy for each build. Run `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DMENU_PROFILE'` and then `python tests/profile_menus.py "path to ROM" "path to clibs.8xg"`. Add `-DFULL_REDRAW` inside the CFLAGS value for the comparison. The script reads debug dumps from intentionally mismatched checksums, then checks the tap count and positions. Pass `--walk-only` after the file paths for the continuous walk. Both profiling flags are off for play.

The M4S3 save format uses the high bit of the stack count byte for an additional item ID bit. Keep both save AppVars before downgrading. [Release checklist](RELEASING.md)

## Selection and mining

The center ray picks the target before drawing the frame. The eZ80 sampler checks the hit cell address and uses three aligned texture pages for that block. The gold outline and eight stages of branching cracks follow its visible faces. Coarse views can skip thin details. The meter below the crosshair shows mining progress.

## Movement and collision

Movement uses fixed-point coordinates with 256 units per block. A simulation tick is 1/32 second. The game runs up to eight ticks per frame and drops excess time after long stalls. Paused menus stop physics and daylight. Live menus and standing still let the sun advance. Airborne motion continues without holding a key. Walking targets 2.5 blocks per second and sprinting targets 4. Sneaking slows movement to 1 block per second and stops a grounded step that would remove all support. It leaves the body height unchanged.

The player is about 0.60 blocks wide and 1.80 tall. The eye is 1.60 blocks above the feet. Jump height is about 1.41 blocks. Motion resolves along each axis independently so walls allow sliding. Feet, head and shoulders collide in both movement modes. Block placement checks the whole player volume. There is no fall damage.

A saved position that intersects a solid block is adjusted upward to make room for the body. MC4 stores position and orientation. On load, a supported player stands and a suspended player hovers. Velocity and the flight toggle are not stored separately.

## Terrain and RAM budget

The horizontal address space is 65,536 × 65,536 blocks. Height is 128, including underground layers. Only 29 × 29 × 22 cells near the camera are active. Padded guard cells stop the assembly ray traversal safely. Nearby mobs reuse this window.

The generator blends seeded hill elevations and places groves, stone outcrops and deep hollows. A column index remembers ground and top heights. On altitude changes, `slide.asm` moves overlapping layers in place. Two spare bits in the ground byte flag custom terrain and buried foliage. Ordinary slices come from a material table. Slices that may intersect caves or decorations call the generator. The game reapplies edits after the slide.

A 32 × 32 grid samples the generated surface every four blocks. Moving across a grid line replaces one strip. When a ray misses the voxel window, the renderer samples terrain at forward depths of 12, 18, 24, 30 and 36 blocks at the default field of view. Wide angles use fewer distances to keep lookups inside the grid. The last few blocks of the detailed region keep their 16 × 16 tiles through three haze bands. During motion, adjacent misses can share a color. Each near ray still traverses the voxel grid independently.

Distant terrain omits trees, caves, buildings and player edits outside the active area. Coarse steps, abrupt transitions and clipped canopies can still appear. At high altitude the view fades to haze. The distant grid is visual only. Picking and collisions use the nearby voxel window.

### Empty-space skipping

On a block crossing or an edit, `skyline.asm` reads the existing column tops into 36 regions. The camera column belongs to both directions on each axis. The game includes placed blocks and keeps the generated ceiling after a removal. A stale high ceiling can cost time but cannot hide a lower block.

The renderer builds a 16 × 16 table of maximum heights over the horizontal rectangles each ray can reach. Per row it computes the lowest possible cell using the same fixed-point crossing times as traversal. Rows below every ceiling go straight to traversal. Rows above every ceiling go straight to the distant landscape. In between, an eZ80 lookup checks each ray and skips only if its lowest cell is strictly above the relevant ceiling. The editing ray always does full traversal.

The renderer also skips air on rays that hit blocks. The eZ80 code in `refresh.asm` advances the horizontal crossing clocks to a forward depth of three blocks near the ground or six higher up. Each row supplies the vertical displacement and crossing time. Before jumping, the renderer checks a layer mask for the whole box swept between the camera and the candidate endpoint. Occupied boxes, out-of-range offsets and unsafe vertical boundaries fall back to the original traversal. A successful jump resumes at the exact next crossing, preserving ties and texture coordinates.

For six-block jumps a second height check covers the remaining horizontal range. High edits disable this rejection for any row they could affect. The mask and height tables are rebuilt when the camera changes cells or the world changes. Turns reuse the row projection when pitch, elevation and settings permit. The assembly also patches constants in RAM, steps between distant samples by addition and copies repeated scanlines using LDIR. CPU, flash timing and LCD settings stay unchanged.

### Dense terrain

The renderer starts a single keypad scan and reads the completed scan while drawing subsequent rows. This overlaps keypad latency with drawing. View-plane bounds limit horizontal table updates to the magnitudes in view. The ground-level jump at fields of view up to 90 degrees needs only an 11 × 11 region scan. The other configurations retain the larger scan.

During movement, the eZ80 keeps two LCD row pointers in one register bank and texture coordinates, depth and face information in the other. It skips interior ray samples and scanline copies behind the opaque hotbar. The edges retain the samples needed for texture interpolation and distant color sharing. If the hotbar changes size, opacity or position, update the clipping in render.c and resolve.asm together or set opaqueBar to false.

| Linker measurement in bytes | MCCE 0.9 | MCCE 0.10.0-dev.1 |
| --- | ---: | ---: |
| Padded block buffer | 23,064 | 23,064 |
| Column index | 1,922 | 1,922 |
| Horizontal direction tables | 14,880 | 14,880 |
| Distant height map | 1,024 | 1,024 |
| Region and direction ceilings | 292 | 292 |
| Jump masks, tail heights and pointers | 1,280 | 1,280 |
| 512 live edit records | 3,072 | 3,072 |
| Texture storage including alignment allowance | 5,119 | 5,887 |
| **Static zero-initialized data (BSS)** | **52,873** | **53,709** |
| Heap span before allocations | 7,817 | 6,981 |
| Code and constants in linked image | 36,387 | 40,297 |
| Compressed transfer file | 22,346 | 24,704 |

The first eight rows are selected parts of BSS. The inventory and mining update added 836 bytes of static state and 3,910 bytes to the linked image. The heap figure is a linker budget before allocations. These figures exclude OS, stack, library and LCD usage. The two-pass height calculation temporarily uses an 870-byte stack array. Run `python tests/check_bounds.py` at the project root to check the direction cache, jump extents and rectangle bounds.

## Compact snapshots

Each slot alternates between two AppVars, named MC4S1A and MC4S1B through MC4S3A and MC4S3B. Keep both if exporting a slot. The game picks the newest valid copy using a sequence number, version and checksum. It writes to the other copy, verifies it and archives it if space is available without garbage collection. An unarchived copy can be lost on a RAM reset. Check the save message.

The 35-byte header stores the format, seed, position, orientation, stack counts, selected slot, edit count, generation and checksum. The first changed cell costs six bytes. Later nearby cells cost two bytes when each signed coordinate delta fits −8 through 7. Distant cells cost six. Restoring the original block releases its edit slot. Up to 512 differences can be stored. Unvisited areas and regenerated terrain consume no save space. Encoding uses the inactive LCD buffer, with no permanent compression buffer. Decoding runs on load.

The original slot layout with an empty pack still uses M4S1. Custom hotbars or occupied backpack slots use M4S2. This adds five bytes for hotbar IDs plus two per occupied backpack slot, up to 59 bytes. Both formats use the same checksum and recovery logic. Older releases do not read M4S2 and may show an earlier snapshot.

| One snapshot without extra inventory | Payload | Save | Load |
| --- | ---: | ---: | ---: |
| Untouched | 35 B | | |
| One edit | 41 B | | |
| 512 edits in neighboring rows | 1,063 B | 91 ms | 83 ms |
| 512 scattered edits | 3,107 B | 233 ms | 161 ms |

Payload sizes exclude AppVar overhead. Three slots with both generations full can use 18,996 payload bytes with inventory. Times are MCRAY4 CEmu readings for the first and second snapshots in a slot, before rebuilding terrain. The interrupted-write test truncated the newest copy and recovered the previous one. The six-byte records in RAM allow direct editing during play.

## Benchmarks and tests

Press **ENTER** for the cabin benchmark or **6** for the valley benchmark. Each returns to your position and displays the result until the next input. Use seed 84 with default display settings. The cabin readout counts all 20 poses and the valley readout excludes its first pose.

The separate capture build pauses between poses for CEdev's CEmu autotester. The clock covers rendering, hotbar and swap after the active world window is ready. The scripted cameras bypass player physics. Their times measure the renderer and do not include the cost of moving the player or updating the world window. All 40 center picks and the palette match 0.9. Valley frames are identical. Cabin frames now show the target outline.

| Capture test | MCCE 0.9 | MCCE 0.10.0-dev.1 |
| --- | ---: | ---: |
| [Cabin walk, all 20 frames](tests/timings.csv) | 10.04 FPS | 9.88 FPS |
| [Valley turn, all 20 frames](tests/horizon.csv) | 11.67 FPS | 11.63 FPS |
| Valley turn, frames 2 through 20 | 12.38 FPS | 12.34 FPS |

The 283 development checks include 39 for the mob overlay and count switch, 81 for startup, live movement, pausing and loading from the title, 31 for other menu screens, 22 for crafting and tools, and 110 for seeds, persistence, altitude, movement and mining. The mining sequence checks release and aim cancellation, a single drop during a long hold, moving a stack, hotbar assignment and a 48-byte save across program launches. The movement test reads the player's height and the ground and flight flags through a jump, landing, sustained toggle, climb, hover, descent and fall.

For the 35 standalone collision checks, use a separate CEdev project with the same makefile, icon, headers, physics.c, slide.asm and worldgen.c. Copy tests/physicscheck.c to src/main.c. After launch, the two bytes at `_report` should be `A5 23`. A failure reports the first failed check index. The test uses the generated cabin and checks door clearance, wall sliding, jumping onto a ledge, sneaking, digging out support, full-body occupancy and map limits.

The additional `tests/skycheck.c` diagnostic compares the visible terrain in 48 frame pairs against full traversal, including placed and removed blocks, cell crossings, high views, multiple resolutions, FOV and distance settings. It also compares three distant grids with direct terrain sampling. Build it in a separate directory with the project headers, assembly sources, options.c, texture.c, ui.c, pigs.c and worldgen.c. Set `-DPIG_COUNT=0` for this terrain-only comparison. Include render.c via the diagnostic only. Rename the copied render.c to render.inc and update its include in the diagnostic to keep make from compiling it twice. The result bytes at `_report` should be `A5 30`.

Two additional CEmu-only diagnostics use isolated CEdev builds. For tests/worldcheck.c include worldgen.c, slide.asm and project headers. For tests/savecheck.c also include inventory.c, texture.c, ui.c and save.c, and build with -DSAVE_TEST in an empty emulator instance. Each diagnostic replaces main.c and loops for inspection. The 21st byte at _report is 0xA5 on success. Timing words use 32,768 ticks per second. The save diagnostic intentionally corrupts a test copy in its separate T4S1A / T4S1B namespace.

## Build and test

Use CEdev 14.2 and run `make` from the project root. The release program runs with LibLoad, GraphX, KeypadC and FileIOC. To run the development tests, place the matching development program in `bin/MCCE.8xp`. In PowerShell with cemu-autotester on PATH, run `./tests/Test-MCCE.ps1 -Rom <ROM> -Libs <clibs.8xg>`. Results depend on the ROM, timing and release memory layout. The optional MCCE.lua meter targets this build. Check its symbol addresses against your linker map before using it with a rebuild.

For new captures, use a separate copy of the source tree. Build with `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DCAPTURE'` in PowerShell. Then run `python capture.py "path to ROM" "path to clibs.8xg"` with the CE autotester on PATH. Add `-DHORIZON` alongside `-DCAPTURE` for the valley turn. This special build waits between frames. The script requests debug memory dumps with deliberately unmatched CRCs and validates the LCD pages, pose count and frame sizes. It writes captures.json with the palette, compressed indexed frames, clock ticks and target records. Keep the normal build for play.
