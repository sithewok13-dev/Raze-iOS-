# Memory QA: leaks, growth, crashes (all five games)

Branch `team/memory`. Linux rig only (see CLAUDE.md, "Testing without a
Mac"): OpenGL ES 3.2 on Mesa llvmpipe under Xvfb, 2000x921, `-nosound`
unless said. Numbers are the rig's, not the phone's: the phone's Metal /
Vulkan memory, iOS's limits and jetsam are NOT measured here.

## Tools (on this branch)

- `ios_mem [label]` (console; `ios/IOSMem.cpp`): one line: the process's
  memory (phone: phys_footprint, its peak, os_proc_available_memory;
  rig: RSS, its peak), the C heap in use, `m_alloc` (GC::AllocBytes:
  every M_Malloc'd byte plus the ZScript objects, NOT only garbage),
  textures known, hardware textures alive, buffers alive, the GPU side
  (Vulkan: VMA bytes, allocations, blocks, texture bytes; GLES: texture
  and buffer bytes), sounds loaded.
- The same line goes to raze-log.txt at every level start and with the
  5 s frame lines on the phone.
- `ios_memflush`: drops every hardware texture now. `ios_memwarning`: as
  iOS's memory warning (acted on at the next frame).
- `ios_texbudget` (MB, default 256, 0 = none): see "Textures pile up".
- Rig setup notes: raze.ini needs `gl_es=true`, `vid_preferbackend=2`
  (else the GLES backend runs on a desktop core context with thousands of
  GL errors); use `stdbuf -oL` (the rig's `quit` is `_exit`: buffered
  stdout is lost, LSan doesn't run; `cmd quit` exits properly);
  source/CMakeLists.txt adds `-fomit-frame-pointer` after
  CMAKE_CXX_FLAGS, so the ASan build is configured with an empty
  CMAKE_BUILD_TYPE and `-O1 -g -fno-omit-frame-pointer` in the flags.
  GRAPHICS DETAIL is the touch layer's, re-applied every frame: on the rig
  use `gfxpick 1 <0-3>`, not the cvars (and put it back: it is kept).

## Duke Nukem 3D (World Tour data)

| Test | Result |
|---|---|
| Start under ASan | **Bug, fixed** (5f9d2fd): heap use-after-free read+write in `S_WorldTourMappingsForOldSounds` at every World Tour start (upstream). |
| E1L1/E1L2 x22 laps, one process (rel) | Flat after lap 4: RSS 528.7 / 528.9 MB, heap 550.9 / 551.0 MB, 717 hardware textures each lap. m_alloc +15 KB per lap (noise). |
| E1L1/E1L2 x6 laps (ASan + LSan) | No ASan error after the fix. LSan at exit: 10.3 MB, all one-offs (GLES buffers and shaders not freed at shutdown, dbus, asmjit); none scales with the laps. UBSan: 209 reports, benign kinds (RNG int overflow, asmjit JIT not used on iOS, VM alignment). |
| Whole game walk E1L1..E5L8, one process, ORIGINAL detail | Textures pile up: 508 -> 3967 hardware textures, GLES texture bytes 17 -> 215 MB, RSS 494 -> 934 MB. Nothing freed between levels (upstream: Raze's precache never frees). |
| Whole game walk at DETAIL 4X / 6X (`gfxpick 1 2/3`), no budget | 4X: 253 MB of textures at E1L1, 1.13 GB by E2L11 (RSS 1.69 GB). 6X: 571 MB at E1L1, 1.45 GB by E1L8, 2.23 GB by E2L6 (RSS 2.8 GB). Over half a 6 GB phone's limit within an episode. |
| Same with the texture budget (c3b9f94, 256 MB) | **Fixed**: 4X 120-275 MB through E1; 6X 160-600 MB per level (each level's own set) through E2L6; every drop leaves 0 textures (before the layer fix 37 at 1X, 87 / 69 MB at 6X: the brightmaps, which FlushAll misses). |
| Drops and memory warnings under ASan | Mid-level, in 5 frames round a `map` (the wipe), in the menu, twice in 10 s (the second skipped as designed), round a save and a load: no ASan error, no new leak. |
| Save/load, one process (rel) | 20 loads of one save, 10 save+load pairs, 20 loads across a level change (E1L1 <-> E1L2 saves): flat (heap 538.1 -> 538.6 MB, RSS +1.5 MB over all 50: allocator noise). |
| LSan, 1 lap vs 5 laps (ASan, frame pointers) | Identical: 10,325,251 bytes in 872 allocations both: no leak per load. All shutdown leftovers: the renderer's light/bone/viewpoint buffers (10 MB) not deleted at exit, ZScript parser strings, search paths, shaders, dbus, asmjit. |
| Vulkan backend (lavapipe on the rig), E1L1/E1L2 x6 | Flat from lap 4: VMA 196.5 MB in 745 allocations (blocks 218.7 MB), textures 21.0 MB. Of the VMA bytes ~175 MB are fixed buffers (the 2M-vertex buffer, stream buffers). |
| Whole game walk at 6X with the budget, E1L1..E2L6 | Peak RSS 1.28 GB (rig, Linux, Mesa), textures 150-600 MB per level, flushed at 13 of 17 level loads, each to 0. |
| Save picture (OpenGL ES) | **Bug, fixed** (5808c1c): every save logged `glReadPixels(GL_RGB)` GL_INVALID_OPERATION and its picture was noise (OpenGL ES only promises RGBA). After: no error, the picture is the scene. Same in all five games (Blood 12/12 saves, Redneck 12, PowerSlave 11). Console screenshot still black on GLES (before and after; not used by the app). |
| Sound on (OpenAL null device), E1L1..E2L3 and back | All 707 sounds loaded at start: heap ~100 MB above -nosound, the same at every level after (no growth). On the phone that's a fixed cost; not measured there. |
| CAMERA x10 rounds (photo, selfie, burst, freeze on/off, cinema: 160 pictures) | Flat: heap 542.5-542.7 MB, RSS 494-507. While a freeze is on the OpenGL ES buffer count goes 11 -> 1931 (its poses); all freed when it ends. |
| HUD looks x10 (all six, sizes), weapon wheel opened, CHEAT on/off x10 | Flat: heap 541.3-541.6 MB. (The overlay's pictures are made on the UIKit side, not in the rig.) |
| Deaths x15 (health 0, USE to restart) and `restartmap` x10 | Flat: heap 538.3-539.2 MB. |
| E5L3 load | **Bug, fixed** (4d713a1): CreateVertexMap's inverse map built inside its vertex loop: 176 MB arena for E5L3, kept for the run (upstream). After: RSS 684 -> 521 MB after E5L3, peak 709 -> 535, load 0.77 -> 0.53 s; same map (hashed). |

## Blood

| Test | Result |
|---|---|
| E1M1/E1M2 x20 laps, one process (rel) | Flat from lap 3: RSS 593.6-593.7 MB, heap 605.5-606.6 MB, 1988 hardware textures; buffers swing 59/63 (voxel models), not climbing. |
| Whole game walk e1m1..e6m9 (43 levels), ORIGINAL | RSS 525 -> 743 MB, textures 33 -> 153 MB (piling up, under the 256 MB budget, so no drop), buffers 154 -> 171 MB (voxel models, levelling off). No error. |
| Save/load, one process | 20 loads of one save: heap 573.4 -> 574.5 MB. 10 save+load pairs: +0.14 MB a pair (heap 576.7 -> 578.0; each new save name: the save list's entries, bounded by the saves made). 20 loads across E1M1/E1M2 saves: flat (601.4-602.3). |

## Proposals (not done)

- OpenGL ES fallback: 4 vertex-buffer pipelines when gl_pipeline_depth is
  0 (gles_framebuffer.cpp): 142 MB of buffers at start; 1 would save
  ~100 MB, only on the fallback renderer. Upstream design, untested.

## Redneck Rampage

| Test | Result |
|---|---|
| E1L1/E1L2 x20 laps | Flat from lap 8: RSS 586.4-586.8 MB, heap 599.8-600.0, 700 hardware textures. |
| Whole game walk E1L1..E3L7 (21 levels) | RSS 499 -> 740 MB peak; textures 49 -> 258 MB, then the budget dropped them at E2L7 (to 50 MB) and they built up again to 145 MB. |
| Save/load | 20 loads: heap 552.3 -> 555.0; 10 pairs: 555.2 -> 556.0; 20 cross-level loads: flat (606.9-607.5). |
| Engine heap | 108 MB m_alloc vs Duke's 61: the ART files read whole into memory at start (77 MB, heaptrack: `AddArtFile`), fixed for the run. Engine design, not a leak. |

## Shadow Warrior

| Test | Result |
|---|---|
| $bullet/$dozer x20 laps | Flat from lap 4: RSS 639.2-640.5 MB, heap 654-655, 3047 hardware textures. |
| Whole game walk (28 maps incl. the DM maps) | RSS 586 -> 812 MB, textures 69 -> 220 MB. `$shotgun.map` is defined but not in the data: "map file not found", the load throws, back to the menu, and the heap rose 85-117 MB (each try ~25-30 MB). heaptrack: inside Mesa's driver under DrawIndexed (rig noise, see below). The LEVEL picker skips levels without their file, so the phone doesn't offer it. |
| Save/load (with the app's CHEAT on: god mode kept across loads) | 20 loads: flat (628.9-629.4); 10 save+load pairs: +0.1 MB a pair (629.5 -> 630.4); 20 cross-level loads: flat (654.1-659.3). (First tries without it: the player dies in $bullet within ~6 s, each load turns `god` off, so saves were refused and loads failed; not a save bug.) |

## PowerSlave

| Test | Result |
|---|---|
| lev1/lev2 x20 laps | Flat from lap 8: RSS 533.0-533.1 MB, heap 547.7-548.2, 375 hardware textures. |
| Whole game walk lev0..lev32 | RSS 469 -> 540 MB peak, textures 12 -> 33 MB. The smallest of the five. |
| Save/load | 20 loads, 10 pairs: flat (517.3-518.7). Cross-level: one jump of +157 MB at the first load of lev2's save (heap 522 -> 680), then flat for all 19 loads after (670-688). Not traced (the heaptrack retry didn't run its script); suspect Mesa as in SW. |

## ASan + UBSan + LSan, every game (5 laps each)

| Game | Result |
|---|---|
| Duke | See above. |
| Blood | First run stopped at the start: UBSan (fatal in this build) on `BitArray::Zero()` of an empty array in `ClearAutomap` (a 0-byte memset, harmless); guarded (f1a67f0). Then 5 laps E1M1/E1M2: no ASan error. LSan 10,334,934 bytes in 871. |
| Redneck | 5 laps E1L1/E1L2: no ASan error. LSan 10,337,542 in 875. |
| Shadow Warrior | 5 laps $bullet/$dozer: no ASan error. LSan 10,335,586 in 872. |
| PowerSlave | 5 laps lev1/lev2: no ASan error. LSan 10,334,282 in 870. |

All four LSan sets are Duke's shutdown leftovers (the light, bone and
viewpoint buffers, search paths...): nothing game-specific, and Duke's
total doesn't change from 1 lap to 5.

## Biggest levels (new textures each brings, 1X, from the walks)

Duke E5L1 16 MB, E5L2 12.5, E5L6 11.9; Blood e1m2 13.4, e6m1 11.8;
Redneck E1L3 36.5, E1L2 35.4, E3L1 27.5; Shadow Warrior $tank 24.1,
$dozer 16; PowerSlave ~3.5 at most. At DETAIL 4X x16, 6X x36: a single
Redneck level can bring ~1.3 GB at 6X, which the budget's drop before
each precache keeps to that level's own set. Peak in one session at 1X
(everything piled up, rig RSS incl. Mesa): Duke 934 MB (before the
vertex-map fix), Blood 743, Redneck 740, SW 812 (944 with the Mesa
noise), PowerSlave 540: all under a 1.5 GB budget (half of ~3 GB, a
6 GB phone's app limit, an assumption). Duke 6X with the budget: 1.28
GB.

**Redneck at DETAIL 6X: big find, capped** (1392669): one
level's textures 1.8-2.4 GB, RSS 2.3-3.3 GB with the budget's drop (it
dropped the old set, then the precache made the whole new one); 4X ~830
MB a level, RSS 1.4 GB. Now the precache stops at the budget and a
mid-level max (ios_texmax 1024 MB, or the phone low) drops them: 6X E1L1-
E1L4 RSS peak 1.26 GB, 380-650 MB of textures a level (standing at the
start; real play adds up to the max). Not measured: the phone's own
numbers, real play.

Vulkan (lavapipe), Redneck 4X with ios_texmax 200: the precache stop,
three mid-level drops, a memory warning and `ios_memflush` mid-level: no
error, ran to the end, the level drawn right 3 s after the drops. Vulkan
frees through its delete list (frames in flight) and the materials'
descriptor sets go the same way (read: `VkTextureImage::Reset`,
`FGameTexture::CleanHardwareData`). VMA's total falls a frame later.

## The cap while moving (thrash), with the refill measure (7b48da9)

Rig only (its xBRZ upscale is slower than a phone's: the hitches are
upper bounds). "Tour" = `ios_rigtour`, a new sector every 3 s (harsher
than play); "walk" = the stick full forward through walls.

| Level, detail | Drops of the 1024 MB max | Refill after each (5 s) |
|---|---|---|
| Redneck E1L3, 6X, tour 4 min | **15: every 10-15 s (thrash)** | longest frame 2.1-5.0 s, 2-23 frames over 50 ms |
| Redneck E1L3, 6X, walk 4 min | 1 | longest 0.94 s, 14 frames over 50 ms |
| Redneck E1L3, 4X, tour 4 min | 1 (textures to ~1 GB) | longest 3.9 s |
| Duke E5L1, 4X, tour | 0 (650 MB) | - |
| Blood e1m2, 4X, tour | 0 (332 MB) | - |
| SW $tank, 4X, tour | 0 (352 MB) | - |
| PowerSlave lev25, 4X, tour | 0 (133 MB) | - |

So Redneck at 6X thrashes when much of a level comes into view quickly,
and every new area at 6X/4X costs a hitch to make its textures anyway.

Right after a drop (`ios_memflush`, next frame): the SPLIT pills, CLASSIC
bar, CLASSIC STRIP, the main menu and a CAMERA photo taken just after all
draw right (rig screenshots). The overlay's pictures are UIKit images made
from the game's data, not hardware textures (read).

## Long play: Shadow Warrior, 25 min

$bullet, CHEAT on, walking and turning by the stick, sw's save fix
72650eb and applayer's 2957adc applied (not committed here). Engine heap
(m_alloc) 57.7 -> 67.2 MB: +9.5 MB, steady ~4 KB/s after the first
minutes (~14 MB an hour), not levelling off; RSS 587 -> 603 MB, flat from
minute 10. Matches sw's report (theirs 20 KB/s in another spot); not
traced here.

### Traced: GC pacing, not a leak

Each frame SW copies the actors standing in stacked water
(`PreDrawStackedWater`) and destroys the copies after drawing
(`PostDraw`); destroyed objects wait for the GC. 10 min walking in
$bullet: `gc count` 2410 -> 6660 objects in 5 min; `gc full` at 5 and 10
min: m_alloc 62.3 -> 57.5 and 58.5 -> 57.5 MB, objects 6660 -> 1505: all
of it garbage, nothing kept.

Why it looked endless: the GC starts a cycle only when its bytes reach
`Pause`% (150) of its last estimate (`SetThreshold`, dobjgc.cpp), and
Raze reports every M_Malloc'd byte to it, so the threshold is ~1.5x the
whole engine heap: ~86 MB in SW (57 MB), ~28 MB of garbage, about two
hours at 4 KB/s before the first cycle. With `gc pause 105` (then
`gc now` so it takes effect) the GC collected by itself at 160 s and 460
s: a sawtooth 57.5-60.4 MB. So it's bounded: at the default the garbage
peaks around +50% of the engine heap (SW ~29 MB; Redneck, 108 MB of
engine heap, could reach ~54 MB) and then goes. Proposal, not done: a
lower GC pause on iOS (more GC work per frame), or counting only
DObjects' bytes.

## 15 min walking in the other games (both fixes above applied)

| Game | m_alloc | RSS |
|---|---|---|
| Duke E1L1 | 60.1 -> 60.2 MB: flat | 488 -> 492, flat |
| Blood E1M1 | 57.4 -> 58.2 (+0.8, ~0.9 KB/s) | 526 -> 529, flat |
| Redneck E1L1 | 108.0 -> 110.5 (+2.5, slowing: +0.3 in the last 10 min) | 508 -> 608 in the first 5 min (textures as new areas show), then flat |
| PowerSlave lev1 | 52.2 -> 55.1 (+2.9, ~3 KB/s) | 470 -> 482 |

Not checked with `gc full` whether Blood's, Redneck's and PowerSlave's
rise is garbage too (likely, as SW's: the same GC threshold applies).

## Saves: what my laps missed

sw found ~200 KB leaked per save (72650eb). My laps made 10 real saves
and showed +0.1-0.14 MB a save, which I put down to the save list; with
the fix applied Blood's pairs read +0.36 MB a save: the heap's noise
here (Mesa, ~1 MB) hides a leak that size over 10 saves. Laps of 100+
saves, read in m_alloc or heaptrack, would be needed.

## Not checked

- Anything on the phone or Metal (MoltenVK): only the rig (Mesa OpenGL
  ES, lavapipe Vulkan). The footprint line in i_ios.mm isn't compile-
  checked yet (CI asked of the lead).
- Rides Again, Duke's add-ons, NAM / WW2GI, Blood's Cryptic Passage, SW's
  Wanton Destruction / Twin Dragon, other editions' data.
- Real play through levels (the rig stands at the start), so a level's
  texture count is the precache's plus what's in view there.
- The overlay's UIKit pictures (IOSTouch.m, iosPhotos.mm): read only.
- LAN games: the code read only, no run.

## Network code (read only)

`ios/IOSNet.c`: every socket closed on each path, `getifaddrs` freed. `source/core/netgame.cpp`: no allocations. Nothing found.

## Mesa noise (rig only, not the app)

- Mesa's software driver keeps memory it allocates under draw calls
  (heaptrack: libgallium under `FGLRenderState::DrawIndexed`, 48 MB in one
  SW run), grown when the game sits in the menu after a failed load. Not
  ours; the phone has no Mesa.
- UBSan in asmjit and the RNG, LSan's dbus / pipewire / ALSA leftovers.
