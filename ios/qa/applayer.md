# QA: the iOS app layer (team/applayer)

Review of `ios/i_ios.mm`, `ios/IOSPicker.mm`, `ios/IOSTouch.m` (the view
half and parts of the core), `ios/iosPhotos.mm`, `ios/IOSPad.cpp`,
`ios/IOSNet.c`, `ios/Info.plist.in`, and the save and ini writers. "Proven"
means seen on the Linux rig (before and after). "Read" means reasoning from
the code only: it needs the iOS compile check and a try on the phone.

ARC: `IOSTouch.m`, `IOSPicker.mm` and `iosPhotos.mm` are built with
`-fobjc-arc`; `i_ios.mm` is not.

## Fixed

| # | Where | What went wrong | How sure | Commit |
|---|-------|-----------------|----------|--------|
| 1 | `source/common/utility/writezip.cpp` (WriteZip), `configfile.cpp` (WriteConfigFile) | Saves and raze.ini were written straight over the old file. A write that was cut off (iOS ends the app; the ini is written each time the app goes to the background) left a broken file, and a save that failed mid-write deleted the old save. Now they write `<name>.tmp`, check flush, ferror and fclose, then rename. | Proven: strace plus `prlimit --fsize` on the running rig. Before, `unlink test1.dsave` (the old save gone). After, the temp file is removed and the old save is the same md5 and unzips clean. A normal save goes through `.tmp` and a rename. | e62bb35 |
| 2 | `IOSTouch.m` `IOSTouch_TouchBegan`, `endTouches:` | MOVE & SIZE drops touches to "ignored", and their lifts went only to the editor, so the slots kept their UITouch pointers. A touch at a reused address then found the stale slot first, and the stick or FIRE stayed held. | Proven on the rig, before and after (`stick 1, slots 1` becomes `stick 0, slots 0`). | 4181a02 |
| 3 | `IOSTouch.m` opacityBack, gfxBack, buttonsBack | A tap on a panel's padding or a label went up the responder chain to the overlay: the tray and the panel closed and the touch acted in the game. Now `IOSTouchLevelPanel`, as the cheat and LEVEL panels already are. | Read (UIKit's responder chain) | 31753b4 |
| 4 | `IOSTouch.m` `stopMoving` | The editor brought the buttons to the front and never put them back, so they were drawn over the stick, the FPS readout and the tray. | Read | 0c48bb1 |
| 5 | `source/core/mainloop.cpp` background wait | `sleep_for(50 ms)` on the main thread, the last sleep there. Now `IOS_WaitRunLoop`. | Read | 30485e9 |
| 6 | `IOSNet.c` `NowSeconds`, `WifiAddress` | The scan's timer used the wall clock (a clock set back meant a scan with no end). With Wi-Fi off, the fallback address was mobile data. | Read; compiles on Linux | fa7d3e2 |
| 7 | `IOSPad.cpp` button up | With two pads, one letting go of a button released it while the other still held it. | Read | 11462f1 |
| 8 | `iosPhotos.mm` permission | The handler ignored its answer and could ask forever. | Read (suspect) | 11462f1 |
| 9 | `i_ios.mm` `IOS_Present` | The OpenGL ES present runs every frame with no pool and no ARC. Now in its own `@autoreleasepool`. | Read (suspect, not measured) | 74f876e |
| 10 | `source/core/rendering/scene/hw_drawinfo.cpp` `ClearBuffers` | **A memory leak in every game and both renderers.** `SlopeSpriteVertices` was never emptied: each flat sprite drawn added 4 vertices, every frame, for the whole session. That was about 10 MB a minute in SW's first level standing still, and more where there are many flat sprites. Upstream has the same code. Now emptied with the scene. | Proven. heaptrack diff (60 s run vs 120 s run): +10.65 MB from `hw_flats.cpp:176`, the whole growth. VmRSS over 140 s idle: before 587.0 to 611.5 MB, rising; after 586.3 to 588.0, flat. With touches, wheel, HUD switching and saves for 240 s, it levels off at about 598 MB (before, about 11 MB a minute). | see git log |

## Open

- **A. One game installed (certain).** `gamecontrol.cpp:828` shows the
  picker only for more than one game. With one game there is no LAN
  multiplayer at start, and LAN picked in "Switch game" is lost
  (`IOSPicker_StartsWithLan` is read only in `I_PickIWad_Cocoa`). Fixing it
  is a visible change (a one-card picker): waiting for the owner's call.
- **B. (withdrawn)** The "script stops at 90 s" was the rig: it read at most
  512 script lines and dropped the rest silently. It now reads up to 8192
  and warns when it cuts a script short.
- **C. (found: fix 10)** The idle growth was the flat-sprite vertices.
- **D. Minor.** A MOVE & SIZE drag that iOS cancels (a call, Control
  Centre) is saved as a drop. `IOSTouch_Hide` is never called (motion
  updates are only stopped by the per-frame state check).
- **E. LAN, phone locked (suspect).** "Away too long" in a LAN game uses
  `I_msTime`, which may not count time while the phone sleeps.

## Checked, nothing found

- No CF objects leaked in IOSTouch.m or iosPhotos.mm.
- Nothing remade every frame. No timers, observers or gesture recognisers
  piling up.
- IOSNet closes its socket on every path and parses replies safely.
- The picker's 10-minute rule copes with clock changes.
- The notification-denied path is fine.
- Controllers that connect or disconnect mid-game are handled.
- The rest of the main-thread waits (`I_WaitForTic`, `I_WaitVBL`, the pace)
  run the run loop.
- `IOSTouchLayoutTest`: 109 checks, 0 failed.

## Batch 2 (after the lead's review)

- **Leak fix, safety check (proven on the rig, pictures kept locally).**
  Before and after 2957adc, same spot, same script:
  - Duke E1L1's bathroom mirror: 2530 of 1.84 M pixels differ, all in Duke's
    own reflection (another frame of his animation). The floor blood, the
    corpse and the switch plate in the mirror are identical.
  - Duke E1L1's translucent window sprite (cstat 594, pic 546): identical
    apart from the "GOD MODE: ON" message.
  - SW `$bullet`'s mirror (wall 381): the same apart from the moving
    enemies.
  - Duke memory after the fix, mirror in view: 510.4 to 512.8 MB in 110 s.
  - Rig commands added for this: `ios_rigwarp_duke`, `ios_rigwarp_sw`
    (x y yaw pitch, the right sector).
- **D fixed:** a MOVE & SIZE drag cancelled by iOS goes back where it
  started. Read only.
- **E fixed:** "Away too long" in a LAN game uses CLOCK_MONOTONIC, which
  Apple documents as counting during sleep. Read only.
- **Crash review of the game parts** (`source/games/*/src/ios_*.cpp`,
  `ios_pose_*.cpp`, `ios/IOSGame.cpp`). A full read found no certain crash.
  Each part null-checks the player and actor, bounds its weapon and item
  indexes, uses only `myconnectindex`, and keeps cheats out of network
  games. Driven on the rig in all four games: give all, a wheel slide, an
  item tap, CAMERA tap and hold, cheat rows, `map <next>` with the stick
  held, `endofgame`, then the wheel and a tap on the end screen; and
  death:
  - Duke: health 0.
  - SW and Blood: killed by enemies, then USE restarted the level.
  No stuck touches anywhere (`stick 0, slots 0`), and no weapon pick while
  dead.
  - **Crash found and fixed (PowerSlave):** `endofgame` on the map screen
    between levels read a null `currentLevel` (gameloop.cpp:195,
    upstream). Proven before (raze-crash.log) and after.
  - Suspect, not reproduced: SW's Fly switch left on across a level change.
    The next level starts on foot, fly off, moving normally.
  - Suspect, not fixed: `FindLevels` runs every frame when no level
    qualifies (a set of user maps only): a per-frame cost, not a crash.
