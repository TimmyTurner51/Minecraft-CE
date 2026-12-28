# MCCE development notes

[Overview](README.md) · [Player guide](PLAYING.md) · [Build and test](#build-and-test) · [Original MC3D](legacy/MC3D)

A first-person voxel sandbox for TI-84 Plus CE. Generate a world from a six-digit seed, explore on either side of the original spawn, and save three worlds. This preview is for CEmu testing. [MCRAY2](https://github.com/TimmyTurner51/Minecraft-CE/releases/tag/v0.2.0) remains the hardware-tested release.

## Title and overlays

The title renders seed 84 with its own camera and draws the MCCE letters from bit masks. The two LCD pages hold the scene and menus. The motion preview uses 56,399 bytes of zero-initialized data, a 4,291-byte linker heap span, a 63,857-byte linked image and a 37,737-byte transfer file. Compared with the previous pig preview, that is 3 extra bytes of static zero-initialized data, 1,353 extra bytes of linked code and data, and 748 extra transfer bytes. The linker span does not measure runtime stack use. Saves are unchanged.

### Moving views

| Seed 84 in CEmu | Previous pig build | Motion preview |
| --- | ---: | ---: |
| Herd in view, 16 frames | 7.62 FPS | 10.27 FPS |
| Same route without pigs | 10.06 FPS | 9.95 FPS |
| Cabin walk, 20 frames with pigs | 7.14 FPS | 9.19 FPS |
| Cabin walk without pigs | 9.69 FPS | 9.59 FPS |
| Descent looking down 79 degrees, 24 frames | 6.31 FPS | 10.75 FPS |
| Slowest descent frame | 615 ms | 150 ms |

Run `python tests/profile_motion.py "path to ROM" "path to clibs.8xg"` from the project root with CEdev and cemu-autotester on PATH. It builds an instrumented copy in a temporary directory. Each route warms the terrain and hotbar before timing. The script measures three herd ticks, world streaming, rendering, hotbar and swap at 32,768 ticks per second. The camera follows a fixed path without player physics. The herd test requires three projected pigs on every frame. The pigs can overlap. The separate cabin capture below includes close passes and turns away from the herd.

Moving terrain normally uses 40 x 30 cells reconstructed at 80 x 60. Two or more projected pigs, a projected herd span of at least 56 pixels, or a downward pitch of 40 degrees or more selects 32 x 24 cells reconstructed at 64 x 48. The sprites and center ray keep their own sampling. Terrain behind the opaque hotbar is skipped. Stationary refinement still reaches 160 x 120. The existing 40 x 30 depth buffer serves both moving grids.

Trimming transparent margins and speeding up the eZ80 sprite loop reduced herd drawing from 24.43 to 20.27 ms per frame. With the original 80 x 60 path forced, the optimized herd test averaged 7.87 FPS. Most of the improvement comes from reducing terrain work. In the descent test, world updates dropped from 37.88 to 5.88 ms per frame on average. Crossing a layer boundary can still cause a hitch.

### Cabin herd

The pig proportions and diagonal gait follow the owner's PSP project. The CE has its own artwork. Run `python tests/bake_pigs.py` to regenerate `src/pig_art.h` with no external assets. Five views with mirrored sides cover eight directions. Three lower-body poses animate the stride. Common scanlines share storage.

The meadow uses one flat walkable layer. Each pig checks the floor and obstacles under its footprint and turns away from other pigs. The herd stays near the cabin and respawns when starting or loading. Pigs are visual for now. Player collision, attacks, breeding and saving individual pigs are outside this preview.

The renderer retains one byte of terrain depth per 8 x 8 region. During movement, only rows overlapping projected pigs need depth samples. The eZ80 blitter draws far to near in 2 x 2 samples and clips to the visible menu edges. At rest, the hidden LCD page holds the sharp background. A single scanline buffer composites the moving herd directly to the display. The coarse depth grid can clip feet or leave small gaps at block edges. The camera-facing poses are most convincing near ground level.

#### Earlier pig preview measurements

| Pigs | Cabin walk | Live backpack walk | Cursor mean / max |
| ---: | ---: | ---: | ---: |
| 0 | 9.69 FPS | 8.94 FPS | 12.49 / 12.51 ms |
| 1 | 8.67 FPS | 8.82 FPS | 12.50 / 12.51 ms |
| 3 | 7.14 FPS | 8.42 FPS | 12.71 / 15.08 ms |

CEmu tests use the same 20 cabin poses with three herd ticks per pose. The Live column is the reciprocal of mean completed redraw time while walking forward and back without arrow taps. Most pigs are behind the panel at the default pitch. A separate downward view with three pigs took 127.58 ms per completed redraw (7.84 FPS). The arrow trial registered 12 of 12 short taps, averaging 13.56 ms and peaking at 22.77 ms from detection to swap in that view. These timings exclude the first keypad scan and physical display latency. Paused keeps all three pig records fixed. The Lua swap meter excludes stationary herd animation because the terrain page stays put.

Use the capture and menu profiling instructions below with `-DPIG_COUNT=0`, `-DPIG_COUNT=1` or `-DPIG_COUNT=3`. For the downward view, append `--look-down` to the menu test command. The held key can give different pitch angles at different frame rates. The earlier menu and terrain tables below are historical.

Paused menus reuse the last view. Live menus update physics and redraw a 36-pixel strip along the top plus 8 pixels on each side. At scale four that leaves 924 visible samples. An input edge interrupts a background pass before the page swap. The backpack copies the last complete page for cursor moves, then updates the two affected slots and the item name when needed.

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

Movement uses fixed-point coordinates with 256 units per block. A simulation tick is 1/32 second. The game runs up to eight ticks per frame and drops excess time after long stalls. Menus and idle periods pause the clock. Airborne motion continues without holding a key. Walking targets 2.5 blocks per second and sprinting targets 4. Sneaking slows movement to 1 block per second and stops a grounded step that would remove all support. It leaves the body height unchanged.

The player is about 0.60 blocks wide and 1.80 tall. The eye is 1.60 blocks above the feet. Jump height is about 1.41 blocks. Motion resolves along each axis independently so walls allow sliding. Feet, head and shoulders collide in both movement modes. Block placement checks the whole player volume. There is no fall damage.

A saved position that intersects a solid block is adjusted upward to make room for the body. MC4 stores position and orientation. On load, a supported player stands and a suspended player hovers. Velocity and the flight toggle are not stored separately.

## Terrain and RAM budget

The horizontal address space is 65,536 × 65,536 blocks. Height is 128, including underground layers. Only 29 × 29 × 22 cells near the camera are active. Padded guard cells stop the assembly ray traversal safely. Mobs are not implemented yet.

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

The 283 development checks include 39 for the pig overlay and count switch, 81 for startup, live movement, pausing and loading from the title, 31 for other menu screens, 22 for crafting and tools, and 110 for seeds, persistence, altitude, movement and mining. The mining sequence checks release and aim cancellation, a single drop during a long hold, moving a stack, hotbar assignment and a 48-byte save across program launches. The movement test reads the player's height and the ground and flight flags through a jump, landing, sustained toggle, climb, hover, descent and fall.

For the 35 standalone collision checks, use a separate CEdev project with the same makefile, icon, headers, physics.c, slide.asm and worldgen.c. Copy tests/physicscheck.c to src/main.c. After launch, the two bytes at `_report` should be `A5 23`. A failure reports the first failed check index. The test uses the generated cabin and checks door clearance, wall sliding, jumping onto a ledge, sneaking, digging out support, full-body occupancy and map limits.

The additional `tests/skycheck.c` diagnostic compares the visible terrain in 48 frame pairs against full traversal, including placed and removed blocks, cell crossings, high views, multiple resolutions, FOV and distance settings. It also compares three distant grids with direct terrain sampling. Build it in a separate directory with the project headers, assembly sources, options.c, texture.c, ui.c, pigs.c and worldgen.c. Set `-DPIG_COUNT=0` for this terrain-only comparison. Include render.c via the diagnostic only. Rename the copied render.c to render.inc and update its include in the diagnostic to keep make from compiling it twice. The result bytes at `_report` should be `A5 30`.

Two additional CEmu-only diagnostics use isolated CEdev builds. For tests/worldcheck.c include worldgen.c, slide.asm and project headers. For tests/savecheck.c also include inventory.c, texture.c, ui.c and save.c, and build with -DSAVE_TEST in an empty emulator instance. Each diagnostic replaces main.c and loops for inspection. The 21st byte at _report is 0xA5 on success. Timing words use 32,768 ticks per second. The save diagnostic intentionally corrupts a test copy in its separate T4S1A / T4S1B namespace.

## Build and test

Use CEdev 14.2 and run `make` from the project root. The release program runs with LibLoad, GraphX, KeypadC and FileIOC. To run the development tests, place the matching development program in `bin/MCCE.8xp`. In PowerShell with cemu-autotester on PATH, run `./tests/Test-MCCE.ps1 -Rom <ROM> -Libs <clibs.8xg>`. Results depend on the ROM, timing and release memory layout. The optional MCCE.lua meter targets this build. Check its symbol addresses against your linker map before using it with a rebuild.

For new captures, use a separate copy of the source tree. Build with `make -B -j4 'CFLAGS=-Wall -Wextra -Oz -DCAPTURE'` in PowerShell. Then run `python capture.py "path to ROM" "path to clibs.8xg"` with the CE autotester on PATH. Add `-DHORIZON` alongside `-DCAPTURE` for the valley turn. This special build waits between frames. The script requests debug memory dumps with deliberately unmatched CRCs and validates the LCD pages, pose count and frame sizes. It writes captures.json with the palette, compressed indexed frames, clock ticks and target records. Keep the normal build for play.
