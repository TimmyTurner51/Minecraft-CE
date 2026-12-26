# MC3D profiling results

## Baseline
CEmu 3.0.2 with the local CE ROM, 100% emulated speed. The original MC3D.8xp SHA-256 is BEDC4EEA57F4AE9D4A7001915482CB07D12CA3965FD95B5D4BD3D3A01897B6DE. Launch with clibs.8xg and MCTILES.8xv. Load MC3D-Baseline.lua after the game finishes starting, at 80×60. It reports to the Lua console after 45 emulated seconds. Use it only for this original binary.

The existing generated assembly was relinked with address labels. The complete 43,131-byte binary matched byte for byte before the appended address table. These labels divide the compiler's large inlined render function into approximate regions. The timer samples the program counter when CEmu dispatches callbacks. This is a statistical time profile. Repeated samples and timer granularity can bias estimates. Hit counters independently count entries, not cycles. The camera was not locked during the visible baseline session.

| Observed code | PC samples | Approximate share |
| --- | ---: | ---: |
| Compiler math and register helpers | 3,977 | 44.9% |
| Face processing, clipping, projection and triangle setup | 1,599 | 18.0% |
| Band setup, edge tests, span setup and advancement | 1,171 | 13.2% |
| Band display and scaling | 880 | 9.9% |
| Coarse pixel path | 773 | 8.7% |
| Assembly transforms | 109 | 1.2% |
| Ordinary C span routine | 24 | 0.3% |
| Assembly span routine | 0 | 0% |
| Other, including setup, picking and libc | 330 | 3.7% |

31 swaps in 45.0165 s, 8,863 samples. Counts include 228,967 entries to __lmulu, 54,947 to __ldivs, 3,061 transform batches, 5,984 coarse paths, 192 C spans and no regular assembly spans. Runtime helpers are shared across the pipeline and cannot all be attributed to one caller. This motivated replacing the geometry path before rewriting the C span routine.

## MCRAY
* An initial fixed 80×60 prototype measured about 2.4 FPS looking at the cabin. A subsequent 3,282-sample pass put roughly 38% in grid stepping, 18% in UV lookup and 16% in per-ray setup. The final assembly uses the alternate register bank to reduce memory traffic during traversal.
* The final fixed 80×60 build at the new spawn switched LCD buffers 34 times over 15 emulated seconds, approximately 2.27 FPS. The active buffer register was sampled every 100 ms. The scene, renderer and content differ from the original. This is not a controlled same-camera speedup.
* In adaptive mode the 12-second right turn advanced 560 degrees at five degrees per movement update, 112 updates or about 9.3/s. Sampled yaw was 12, 92, 207, 302, 17, 97 and 212 degrees before release. The turn uses 40×30. Updates and completed swaps can differ by an in-flight frame. Live Lua readings vary with camera direction and input.
* The final idle pass renders 160×120 once and waits. The optional full 320×240 setting prioritizes still detail. The three sample images in tests come from actual emulator VRAM and the associated LCD palette.

## Next optimization
At higher resolutions, increase traversal throughput or amortize ray setup across nearby samples. Keep the present path as a correctness reference. Compare the same input replay and display mode and check both face orientation and block-edit targeting after changes.
