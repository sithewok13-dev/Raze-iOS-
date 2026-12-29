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

## Batch 3: LAN on the rig

Two instances on loopback (Xvfb :7 and :8), `+set net_checksums 1` (2
for the every-tic check with sectors and walls), touches from the rig's
scripts. A rig-only warp at a set game tic (`ios_rigwarpat_duke`,
`_blood`, `_sw`) moves a player on both machines in the same tic, so
pickups can be reached without breaking the sync.

- **Fixed (proven): Duke and Redneck, the dead player's prompt and
  respawn.** In a LAN game, a guest who died got "Press USE to restart"
  on the host's screen, and the guest's own USE did nothing. Two causes,
  both in upstream Raze:
  - `premap.cpp` `resetplayerstats` zeroed `p->pnum` at every level start,
    so to the CON every player was player 0 (`quote`, `ifhitspace`,
    `resetplayer`, per-player variables). This is the old "second
    player's pnum reset to 0" bug; it was still there.
  - `actors.cpp` `TickActor` ran a player's CON for the nearest other
    living player (`findotherplayer`). The original game ran it for the
    player itself and used the other only for the distance.

  Proof: with only the pnum fix, the host's prompt went to the guest and
  the host couldn't respawn. With both fixes, Duke DM and co-op and
  Redneck DM: each prompt only on the dead player, each player's own USE
  respawns them, checksums the same.
- **Duke** (E1L1, co-op and DukeMatch). Checksums the same all along.
  - Both players move, turn and look; each view is its own (camera and
    weapon right on both).
  - Walk-over pickups: the host's medkit and the guest's ammo (48 to 60).
  - The guest's elevator moved, seen the same on both.
  - Level change by the host (`changemap`; the host's tap ends the
    summary screen for both): both arrive in E1L2.
  - Death each way: fixed, above.
  - A guest leaving cleanly (`quit`; the app's GAMES uses `exit`, which
    sends the leave): the host gets "Player 2 left the game" and plays on.
    A killed process (`_exit`): the host waits 30 s, then drops the guest.
  - 10 minutes: 609 of 609 checksums the same. RSS host 508 to 519 MB,
    guest 512 to 519, flat over the last 4 minutes.
- **Redneck** (E1L1). Checksums the same all along.
  - DM: a death each way, the prompt only on the dead player, each one's
    own USE respawns them.
  - Co-op: whiskey and beer picked up; level change to E1L2 together;
    each sees the other.
  - Every tic, sectors and walls included: 385 of 385 the same.
  - 10 minutes: 610 of 610 the same. RSS rises in the first 100 s, then
    flat (host 593 to 644 MB, guest 585 to 615).
- **Blood** (E1M1). Checksums the same all along.
  - BloodBath: cheats are single player only in Blood, so real kills.
    The host died to the guest and the guest to the host; each one's own
    USE respawned them, and the other was untouched. Blood shows no
    restart text, as the original.
  - Co-op: TNT and body armour picked up, gone on both machines; level
    change to E1M2 together.
  - 10 minutes: 609 of 609 the same. RSS host 543 to 548 MB, guest 544,
    flat.
- **Fixed (proven): Shadow Warrior, the second player was player 0.**
  The core player's `Clear()` (`coreplayer.h`) zeroed `pnum`, and SW's
  new game calls it for every player (PowerSlave's too). With the old
  zeroing, the guest's "Press 'Use' to continue" went to the host (host 3
  prompts, guest 0) and the guest's rig line said pnum 0. After: the
  guest is player 1 and each prompt shows on its own machine.
- **Fixed (proven): Shadow Warrior, both players started in the same
  spot.** At a level start `PlayerSpawnPosition` picked each player's
  spot before the actors existed, so the pick was dropped and
  `InitAllPlayerSprites` made everyone at the map's start (upstream).
  Before: both at -5116,3838, in WangBang, co-op and after a level
  change. After: host -5108,3872, guest -1696,3232, and apart in $dozer.
- **Shadow Warrior** ($bullet). Checksums the same all along. Note: SW's
  net_mode 0 is co-op; WangBang is 1.
  - WangBang: a death each way (a rig-only kill at a set tic on both
    machines, as if by the other's sword). The prompt only on the dead
    player, each player's own USE respawns them.
  - Co-op: armour (0 to 100) and shurikens (30 to 39) picked up; level
    change to $dozer together.
  - 10 minutes (WangBang): 608 of 608 the same. RSS host 619 to 634 MB
    (one 10 MB step at about 7 minutes, then flat), guest 612 to 613.
    Both players were killed by monsters early and lay dead (the script
    pressed no USE), so this is mostly a long idle game.
- **Not possible / not proven**
  - LEVEL (the tray) is off in network games by design
    (`IOSGame.cpp`: `!netgame`). The host's level change was tested with
    `changemap`, which goes through the same `ChangeLevel`.
  - Joining a game already running: the new guest waits at "Contacting
    host" for good (no drop-in in Raze). On the desktop it also ignored
    SIGTERM; the phone has the waiting box's Cancel.
  - A door in Redneck: not hit on purpose (the warp missed it). The
    every-tic check covers anything that moves.
  - Unexplained: the host's starting pitch was not 0 in some rig runs
    (19.98, 3.22), the guest's was. Probably the desktop's mouse.
  - Cosmetic, upstream, only with `net_cheats`: another player's cheat
    message prints "%s cheats:" with the `%s` left in.

## Batch 4: the ios-hud6 LAN fixes ported

The LAN fixes tested on phones in builds 119-122 were only on
`ios-hud6`. Ported onto this branch: LEVEL for the host, the network log
lines, Duke's view following the player, other players drawn standing,
joining opening the host's game (UIKit, not testable on the rig), the
checksum in the log, and GUNS (redone by hand on the current HUD panel:
rows LOOK, SIZE, FACE, GUNS, HUD). Their pnum and "script runs for that
player" changes are the same as 22115fb98 here (kept; notes taken). The
swimming commit was already covered on `ios`.

Re-run on the rig after the port, checksums the same unless said:

- Duke: a death each way (prompt only on the dead player, own USE
  respawns); the view follows its own player (the log's "view drawn ...
  at" is the player's place); LEVEL in the host's tray (49 levels; the
  guest has none) took both to E1L3; GUNS shows only in the network game
  and sets `cl_showweapon`; pickups and the level change as before.
- Redneck co-op, Blood (deaths each way, pickups, level change), SW
  (WangBang deaths each way, co-op pickups, level change, separate
  starts): as before the port.
- **Fixed (d543c572f): Redneck deathmatch went out of step after a
  respawn.** A respawned player was given Duke's size (player.cpp,
  resetplayer). Redneck's drawing code (animatesprites_r.cpp) sets the
  real sprite back to Redneck's size each time it draws that player, so
  only a machine that saw him had him right. The stomp check (actors.cpp,
  knee_incs: a tall player close to a short one) then killed someone on
  one machine only. Found with every actor dumped on both machines in a
  failing run: the first difference was the host player's size
  (0.375 x 0.266 on one, 0.656 x 0.563 on the other), 70 tics before the
  checksums split. Before: 4 of 31 runs out of step, every one of them a
  respawn on the other player. After: 0 of 31, 14 of them with that
  landing; 10 more with the players' sizes compared each tic: the same
  on both. Redneck co-op re-run: in step, level change fine. Duke shares
  the code but already uses Duke's size: 6 of 6 runs with every respawn
  forced onto the other player (rig: `ios_rigspot_duke 1`) stayed in
  step.
- Upstream note, not changed: Redneck's drawing code still writes the
  player's size into the game (the same value now, so harmless). Any
  other game state set while drawing would split LAN games the same way.

### Joining opens the host's game (6960efd, read, not run)

Read against today's picker; UIKit, so only the phone can run it.
- The match: the host sends `GameStartupInfo.Name`, which is the game's
  name in the game list (the GRP's `FileInfo.name`); the guest compares
  it, case ignored, with its own list's names, built from the same field.
  So the same game matches. A different edition of a game (another GRP)
  gets "isn't on this phone", which is right: they can't play together.
  A mod with its own startup title (GAMEINFO `STARTUPTITLE`) would also
  say that, though the base game is there. Rare; not changed.
- Game missing: the alert, the `-join` taken back off, and the search
  again. Back from the search: the picker. A typed address: the list of
  this phone's network games, Back = the search again. "LAN multiplayer"
  from Switch game goes straight to these questions once, then the
  normal picker.
- Small: each join tried and gone back on leaves one more
  `+set net_checksums 1` on the command line (DropJoin takes only
  `-join` off). Harmless: the checksums log only in a network game.
