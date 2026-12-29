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
| Save/load | 20 loads: flat (629.0 -> 630.2). The pairs were not tested: the player was dead by then (no god mode), saves refused ("not in level"), loads of the missing saves failed; heap +114 MB while dead, Mesa again (same stacks). Cross-level loads flat (774-779). Redo with god mode. |

## PowerSlave

| Test | Result |
|---|---|
| lev1/lev2 x20 laps | Flat from lap 8: RSS 533.0-533.1 MB, heap 547.7-548.2, 375 hardware textures. |
| Whole game walk lev0..lev32 | RSS 469 -> 540 MB peak, textures 12 -> 33 MB. The smallest of the five. |
| Save/load | 20 loads, 10 pairs: flat (517.3-518.7). Cross-level: one jump of +157 MB at the first load of lev2's save (heap 522 -> 680), then flat for all 19 loads after (670-688). Not traced (the heaptrack retry didn't run its script); suspect Mesa as in SW. |

## Network code (read only)

`ios/IOSNet.c`: every socket closed on each path, `getifaddrs` freed. `source/core/netgame.cpp`: no allocations. Nothing found.

## Mesa noise (rig only, not the app)

- Mesa's software driver keeps memory it allocates under draw calls
  (heaptrack: libgallium under `FGLRenderState::DrawIndexed`, 48 MB in one
  SW run), grown when the game sits in the menu after a failed load. Not
  ours; the phone has no Mesa.
- UBSan in asmjit and the RNG, LSan's dbus / pipewire / ALSA leftovers.
