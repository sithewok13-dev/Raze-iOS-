# Raze for iOS: notes for Claude Code sessions

An unofficial iPhone/iPad build of Raze playing the Build engine games:
Duke Nukem 3D (Atomic, World Tour, add-ons), Redneck Rampage (and Rides
Again), Blood, Shadow Warrior and PowerSlave / Exhumed. App name **Raze**,
bundle id `io.github.sithewok13.raze` (`source/CMakeLists.txt`). The owner
plays it on an iPhone, isn't a programmer, and reads everything on a phone.
Their game data is private: local copies for the rig only, never in the
repository or anywhere public.

- **Build branch:** `ios`. `master` is left as upstream (Raze).
- **Renderer:** Vulkan on Metal (MoltenVK, bundled), OpenGL ES as the
  fallback; SDL2 backend. Game files go anywhere in Files > On My iPhone >
  Raze; the log is `raze-log.txt` there.
- **Game picker** (`ios/IOSPicker.mm`): a card for each game family found
  (held 0.5 s: its other games and add-ons), LAN multiplayer from it. The
  tray's GAMES ("Switch game") keeps the pick, writes the settings, asks
  for a "Tap to start <game>" notification and closes the app (Raze plays
  one game a run); the next start within 10 minutes goes straight to it.
- **LAN games** (`ios/IOSNet.c`, `source/core/netgame.cpp`, notes in
  `ios/NET_PLAN.md`): the picker's LAN multiplayer asks Host or Join
  first; the host picks the game, a guest just picks a host from the
  search (its game and mode shown) and Raze opens that game (matched by
  name, `GameStartupInfo.Name` in the host's answer; a typed address asks
  which game). Duke, Redneck, Blood and Shadow Warrior. No saving or
  loading in a network game.
- **Game controllers** (`ios/IOSPad.cpp`): through the engine's own pad
  bindings; a pad hides the touch controls until a touch.
- **Frame rate** (all five games: one main loop, `source/core/mainloop.cpp`,
  and one Vulkan present): FPS in the tray (held: 60 <-> 120). The games
  tick at 30 Hz and the renderer interpolates. The pace (`ios/IOSPacer.h`,
  from the DOOM port, called as `IOS_FrameCap` at the top of the loop,
  before `I_SetFrameTime` and the touches are read): at 60 a frame starts
  every 1/60 s and asks the screen to show it one period later
  (VK_GOOGLE_display_timing: MoltenVK's presentAtTime, in
  `vk_framebuffer.cpp`), the starts steered onto the screen's refreshes by
  the real shown times; at 120 plain vsync; OpenGL ES only sleeps. Build 86
  slept at the bottom of the loop, after the time and the touches were
  read, and vsync on a 120 Hz screen showed a frame at one refresh or the
  next: choppy turning at "60.0 fps". The look is resampled by the
  touches' own timestamps (`IOSTouch_LookTake`). While the game is held
  still (wheel, LEVEL, CAMERA, GAMES) or paused, frames don't wait for a
  tic (`TryRunTics`). Log every 5 s of play (`IOS_PerfFrame`, `i_ios.mm`):
  fps and a frame's ms (its turn's wait, tics, input, drawing, Vulkan's
  waits), "shown every ... ms (min, max, spread): n uneven, n late", the
  screen's real present times, and a look line while dragging.
  `ios/rig/IOSPacerSim.cpp` runs the pacer against a pretend screen; the
  rig's `frames` and `lookstats` commands print its frame rate and the
  look line. (The display link's ticks can't measure the screen: build
  86's "the screen runs at 5 Hz" was that.)
- **Touches held back (Nov 2026, fixed):** the pace's wait between frames
  must run the main run loop (`CFRunLoopRunInMode` until the frame's time,
  in `IOS_FrameCap`), never sleep the main thread (`nanosleep`). Asleep,
  UIKit never saw the main thread idle and held touches back for seconds,
  up to a minute, in the menus and the first minute after a level started,
  then let them all through at once (the game kept drawing at 60 fps and
  asking SDL for events every frame). Signs: touches arriving seconds
  late in bursts, "moved but no turn", menus not answering. A touch log
  (each touch's lateness, `UITouch.timestamp` vs now) found it: branch
  `ios-touchlog`. It came back in the menus (Nov 15): the game waits
  there for its next tic (`I_WaitForTic`, and `I_WaitVBL` in screen
  wipes) and slept the main thread; both now wait in the run loop
  (`IOS_WaitRunLoop` in `i_ios.mm`). Any wait on the main thread must.
  Every build keeps a light check of it (`i_ios.mm`,
  `UIApplication sendEvent:`, every screen): "touch check: a touch N ms
  late" for each one 150 ms late or more, and a summary every 5 s with
  touches.
- **Textures at each level start** (`source/core/precache.cpp` with
  `ios/IOSMem.cpp`, `RAZE_TOUCH`; all games): Raze kept every texture it
  ever drew, so memory grew with each level played (rig: past 2.9 GB with
  DETAIL 4X, where iOS closes the app). Over `ios_texbudget` (256 MB) the
  hardware textures (brightmap layers too) are dropped as a level's
  precache starts, and the precache stops at the budget (the rest made when
  first drawn); in a level, over `ios_texmax` (1024 MB) or with the phone
  low (`os_proc_available_memory` under `ios_memlow`, 768 MB) or an iOS
  memory warning they are dropped too, at most once every 10 s. The log's
  memory line (phys_footprint, peak, available) at each level start.
- **iOS code:** `ios/`: `i_ios.mm` (main, paths, the log, alerts, the frame
  pace `IOS_FrameCap`), `IOSPacer.h`, `IOSPicker.mm`, `IOSTouch.m`/`.h` (the overlay: a C
  core plus a UIKit view), `IOSGame.cpp`/`.h` (the game side for every
  game), `IOSPad.cpp`, `IOSNet.c`, `iosCamera.h`, `iosCapture.cpp`,
  `iosPhotos.mm`, `Info.plist.in`, `build_deps.sh`, `rig/IOSTouchRig.c`.
  Each game's part is `source/games/<game>/src/ios_<game>.cpp` (an
  `IOSGamePart`: weapons for the wheel, a pick, the HUD struct, the item
  buttons, icons, the cheat's ammo and sound). Engine changes are
  `#ifdef RAZE_IOS` (the app), `RAZE_TOUCH` (the touch controls: iOS and
  the rig), `RAZE_IOSCAMERA` (the CAMERA) or `RAZE_GLES_RIG` (the rig's
  real OpenGL ES), marked "Added".

## Touch controls (`ios/IOSTouch.m`)

Modes: GAMEPLAY, CONSOLE (only MENU and its tray), PAUSED (RESUME), HIDDEN
(menus, cutscenes, loading: touches are SDL's mouse clicks). Buttons act on
the input bits the games read (`IOSGame_Input`), whatever keys are bound;
the look goes in as mouse counts (so the mouse sensitivity and invert
apply), tilt aiming straight into the view's angles.

- Flying and swimming by the view: the stick pushed while looking up
  rises, looking down sinks (each part's `Soar`, the maths shared in
  `IOSGame_SoarBy`: 8 degrees each way stay level, the sine doubled;
  JUMP / CROUCH still work). Duke and Redneck: the jetpack, or under water
  (`psectlotag` 2; not on Rides Again's vehicles); Blood: swimming
  (`kPostureSwim`); Shadow Warrior: diving or flying (`PF_DIVING |
  PF_FLYING`, not wading); PowerSlave: under water, not a mummy. 0
  everywhere else: on land the games read a down as a crouch, PowerSlave
  an up as a jump.
- Bottom right: FIRE, CROUCH / USE / JUMP on an arc round it, the
  secondary button (KICK in Duke, ALT FIRE in Blood, MODE in Shadow
  Warrior, none in Redneck and PowerSlave). MODE (the owner's call) shows
  only while the weapon in hand has another mode the player can switch to,
  its second line the mode on ("MODE\nHEAT"): the uzi 2 UZIS / 1 UZI (with
  two), the missile launcher ROCKET / HEAT / NUKE (with seekers or a nuke),
  the riot gun NORMAL / AUTO, the guardian head FLAME / RING / NAPALM; a
  tap is that weapon's key again (the game's own cycle, `NextMode` in
  `ios_sw.cpp`), one switch a press.
  Dragging on them also looks. In the HUD SPLIT and STRIP they sit 14 pt
  above the pills; in CLASSIC, CLASSIC SPLIT and CLASSIC STRIP 10 pt above
  the game's status bar (its top as drawn told by the game each frame,
  `IOSTouchHud.fBarTop`); laid out again as that changes
  (`IOSTouch_LayoutKey`).
- The top row, left to right: NEXT WPN, PREV WPN; a wider gap; the **item
  buttons**; a wider gap; CAMERA, CHEAT (just left of SAVE, 60 pt apart;
  CAMERA takes CHEAT's place while CHEAT doesn't show); SAVE, LOAD, MENU.
  The FPS readout is under SAVE.
- The weapon wheel: one slice per weapon of the game, its pickup picture
  from the player's data, ammo counts, the game's own look.

### Item buttons (the ITEM button is gone)

One full-size round button per usable item the player has, in the game's
fixed order, closing up as items come and go (`IOSTouchItems`, each game's
`Items`): its picture from the player's data (`ItemIcon`), the world
pickup as it lies in the levels, made once as fed by `ios/IOSIconLook.cpp`
(`ItemPictures`: hq4x, Lanczos, brighter, more contrast and colour, a thin
light outline, the larger side 3/4 of the button, `IOSTouch_SetItemPicture`;
PowerSlave's lifted less, `fItemEnhance` 0.35): Duke FIRSTAID 53, STEROIDS
55, HOLODUKE 1348, JETPACK 57, HEATSENSOR 59; Redneck whiskey 53, moonshine
55, beer 51, cow pie 57; Blood 519, 760, 839, 827 (the same art as its pack
icons); Shadow Warrior ICON_MEDKIT, ICON_CLOAK (smoke bomb),
ICON_NIGHT_VISION, ICON_CHEMBOMB, ICON_FLASHBOMB, and the status bar's
caltrops (their pickup is a shop sign); PowerSlave the status bar's (the
pickups' own art). NAM / WW2GI keep the plain icons. Drawn at
full strength (dimmed 0.4), a tap uses it directly (the game's `useitem N`: `SB_ITEM_BIT_1 << (N-1)`).
No hold action. Charge items: the ring is a gauge filling clockwise from
12 o'clock (gold, red under 25%), glowing (ring and picture) while the
item is on or its effect runs. Count items: the plain outline and a
number top right from 2. Items that can't be used now are dimmed (grey,
0.4) and a tap does nothing. Items the games use by themselves have no
button (Duke's scuba gear and boots, Redneck's snorkel and hip waders,
Blood's diving suit, Shadow Warrior's repair kit; Redneck's slot 5 is
"Yeehaa", not an item).

- Duke: medkit (1, charge of 100, dim at full health), steroids (2, of
  400: usable only whole, then they run and glow), HoloDuke (3, 2400),
  jetpack (4, 1600), night vision (5, 1200), the last three on/off.
- Redneck: whiskey (1, of 100), moonshine (2, as the steroids), beer (3,
  count = amount / 400), cow pies (4, count = amount / 100); the healing
  ones dim at full health.
- Blood: doctor's bag (1), crystal ball (2), beast vision (3), jump boots
  (4): charges of 100; the last three on/off.
- Shadow Warrior: medkit (1), smoke bomb (3, runs and can't be stopped),
  night vision (4, on/off): charges; gas bomb (5), flash bombs (6),
  caltrops (7): counts.
- PowerSlave: heart, scarab, torch, hand, eye, Sobek mask (1..6): counts
  up to 5, dimmed without their mana (500, 1000, 100, 500, 400, 200 of
  1000) and the heart at full health, glowing while their effect runs.

Placing (`IOSTouch_PlaceItems`): after PREV WPN a 32 pt gap, the items 12
pt apart, at least 32 pt again before CAMERA; where six don't fit the gaps
shrink (to 20/8 on 874 and 844 pt phones with CHEAT shown), then the
buttons (r 17 on a 667 pt iPhone SE).

### The HUD (MENU's tray: HUD and its panel)

Six looks (`IOSTOUCH_HUD_*`, kept values: SPLIT 0, STRIP 1, CLASSIC 2, NONE
3, CLASSIC SPLIT 4, CLASSIC STRIP 5), in the panel's order SPLIT, STRIP,
CLASSIC SPLIT, CLASSIC STRIP, CLASSIC, NONE (default SPLIT). SIZE: the
pills small / medium / large (30.6, 39.8, 51.7 pt at 440 pt high; default
medium), the classic bars small / medium / large (0.6, 0.75 of the game's
own scale, or it; default medium); CLASSIC and NONE one size. FACE (default on) only for
the pills, and only where the game's own status bar has a face: Redneck
(Leonard's head; Duke's face doesn't go in the HUD, the owner's call); the
classic bars always show their face. Remembered (`iosTouchHud`,
`iosTouchHudFace`, `iosTouchHudSize` 0-2, `iosTouchHudBarSize` 0-2,
`iosTouchHudOpacity`, `iosTouchOpacity`; the rig's `$HOME/.iosrig-hud`).

- The tray's HUD (its label the look: "HUD\nSPLIT", "CLASSIC\nSPLIT"...,
  lit while its panel is open): tap = a panel under the tray (the shared
  standard, from the DOOM port): dark, rounded, a 1.5 pt white border at
  40%, up to 560 pt wide inside the safe area, 40 pt rows, the row's name
  at the left (78 pt): LOOK (six chips), SIZE (not for CLASSIC or NONE),
  FACE (ON / OFF: the pills, in Redneck), GUNS (ON / OFF, only in a
  network game: the other players' guns above their heads, the games'
  `cl_showweapon`; default OFF, the owner's call; `iosTouchHudGuns`),
  HUD (the HUD's opacity;
  not for CLASSIC, always at full, the owner's call, nor NONE), a slider,
  20-100% in 5% steps, live, kept on lift, the value at its right (the
  controls' opacity is in BUTTONS' panel now). Hidden rows close up. Chips: radius 15,
  the chosen gold (fill 1, 0.75, 0.24 at 45%, a solid gold border), the
  others white 10% with a 45% white border; a tap applies at once (a light
  haptic, the buttons laid out again). A row's name tapped = that row back
  to its default (toast, haptic); HUD held 0.45 s (ring) = everything back
  (split, medium, face on, 100% opacity: a toast) and the panel closes. The
  tray and the wheel stay at full. Core: `IOSTouch_HudPick`,
  `IOSTouch_HudRowReset`, `IOSTouch_HudResetAll`, `IOSTouch_HudRowShown`,
  `IOSTouch_OpacityPanel`; view: `layoutHudPanel`, `hudChipTapped:`,
  `hudRowNameTapped:`.
- SPLIT, STRIP, CLASSIC SPLIT, CLASSIC STRIP and NONE give the 3D view the
  whole screen (`hud_size` set each frame from the HUD: `Hud_Nothing`;
  CLASSIC `Hud_Stbar`, the game's status bar). SPLIT: two dark rounded pills
  at the bottom, the player's at the left (health, armour or what stands
  for it), the ammo in hand and the keys at the right. STRIP: one pill in
  the middle, as wide as it needs up to the HUD frame (FIRE and its arc sit
  above it, as with SPLIT). NONE: nothing.
- CLASSIC STRIP and CLASSIC SPLIT (`DrawIOSBar` in `ioshud.zs`): the game's
  own status bar as CLASSIC draws it (each game's `IOSBarDraw`; hud_size
  read as `Hud_Stbar` through `IOSHudSize()`, its clip kept while
  `mIOSBar`), clipped to its 320 wide core (no side filler: that is the
  engines' `UpdateFrame`, not drawn), its bottom at the pills' bottom.
  STRIP: whole in the middle. SPLIT: two corner pieces, the left at the
  HUD frame's left edge, the right at its right, as SPLIT's pills, each
  made of parts of the bar put side by side in whole pixels
  (`IOSBarPieces`/`IOSBarPiece`: side, from-to across, top; the default
  cuts at `IOSBarCut`), the weapons' list and the item box left out (the
  wheel shows the ammo, the item buttons the items; the owner's calls), in
  the bar's 320 units: Duke two whole arches (the owner's design): its left
  end, HEALTH, ARMOR to the post after ARMOR (-12-81.6) | the right arch from
  the post before INV (225.9-332), INV's box showing AMMO: AMMO's label laid
  over it (`IOSBarOverlay`: a part drawn shifted, 41.4 across; the digits
  drawn there by the bar itself, so three fit;
  the bar's item box left empty while split, `mIOSNoInv`), then KEYS and the
  end. Duke's bar runs 12 past its
  320 core at each end, STRIP too (`IOSBarSpan`, as CLASSIC shows the wider
  picture), so the curves at the ends land on the flat metal (the owner's
  call; cut at the core they ended in mid-air); Shadow Warrior HEALTH + ARMOR with both ends | an end, AMMO, the pillar, KEYS, an end (0-87.5 +
  300-320 = 107.5 | 0-18 + 187-222.5 + 268-320 = 105.5); Blood gargoyle,
  armour, health and its skull (0-123.5) | the other skull, ammo, keys,
  gargoyle (192.5-254 + 276-320 = 105.5); Redneck without the weapon row
  along its top (the piece's top is the wood bar's; Rides Again's bar is
  the same) Leonard, HEALTH, AMMO (0-128, half way to KEYS) | KEYS, the
  gauges (128-170 + 229-320 = 133; 170 is just past KEYS' box shadow, so
  the join is wood to wood); PowerSlave cut at 145, before
  the compass (145 | 175: its four glyphs are the keys, and the item shows
  on the magic pool, so nothing is left out). FIRE keeps 10 pt above the pieces' real top. SIZE small / medium: the status bar's scale
  times 0.6 / 0.75 while it is drawn (`Raze.IOSBarScale`, `iosBarScale` in
  `base_sbar.cpp`). Its top as drawn goes to the overlay
  (`Raze.IOSBarTop`, `IOSGame_SetBarTop`). The HUD slider fades it, numbers
  and all (the status bar's `Alpha`; its text follows it too:
  `DStatusBarCore::DrawString`). Plain CLASSIC is always at full.
- The pills: MEDIUM (the owner's earlier LARGE) 39.8 pt high on a 440 pt screen (83 px at
  2000x921; SMALL 30.6, LARGE 51.7), scaled with the screen's height (0.8-1.25x), the bottom 16.3
  pt above the screen's bottom (where the mockups' was), 2.4 pt inside the
  HUD frame's sides. The overlay computes the layout
  (`IOSTouch_PillGeometry`, `IOSTouch_GetHudLayout`); the game only reads it
  (`IOSGame_HudValue`, `Raze.IOSHud` in ZScript).
- Drawn in ZScript: the shared drawer `wadsrc/static/zscript/games/ioshud.zs`
  (`DrawIOSHud`, called from `statusbar2.cpp` after the game's own status
  bar) draws the parts each game's status bar lists in `IOSHudParts`
  (`sbar_d.zs`, `sbar_r.zs`, `blood/ui/sbar.zs`, `sw/ui/sbar.zs`,
  `exhumed/ui/sbar.zs`), in the digits of the game's own status bar
  (CLASSIC), so the pills look like pieces of it: Duke and Redneck the
  red digital DigiFont, Shadow Warrior the green `PANEL_FONT_G`, Blood
  `SBarHealthAmount` (red) for health, `SBarNumberAmmo` (blue) for ammo
  and each armour's grey `SBarAmmoAmount` on a plate of its colour (red,
  blue, green, as the bar's), PowerSlave the ammo counter's stone tablets
  (status sequence 46, frame 3 x digit: the counter rolls) and its pools
  (red health under the ankh, blue magic). Digit pictures are spaced one
  of their own pixels apart, as the bars do; no leading zeros (Shadow
  Warrior's bar pads to three). Duke's access cards big and side by side.
  Warnings: health under 25 pulses red (twice a second); ammo red strictly
  below 25% of its maximum, or at 0: the same digits in red (a red copy of
  their own brightness over them) with a red glow round them, so the
  games' red digits show it too.
- The game's messages (`c_notifybuffer.cpp`): at the games' own size for
  the screen's height, below the top row of buttons; the ones at the left
  start at NEXT WPN's left edge (`IOSGame_MessagePlace`), the centred ones
  stay centred.

### BUTTONS: OPACITY, MOVE & SIZE, ICON (MENU's tray)

The owner's shared standard (`jk-files` `docs/move-buttons/README.md`;
as the DOOM 3, Half-Life and Jedi Knight ports).

- The tray's BUTTONS (right of HUD; one line, "BUTTONS" whole; lit while
  its panel is open): tap = a panel under the tray in HUD's look
  (`IOSTouch_ButtonsPanel`, 420 pt wide inside the safe area, 40 pt rows):
  OPACITY (the controls' strength, `iosTouchOpacity`, 20-100% in 5% steps,
  live, kept on lift, the value at the right); MOVE & SIZE (closes the
  panel and the tray, opens the editor); ICON, only with two or more app
  icons (`SWIconChoices` in Info.plist): a small picture of each, the one
  in use ringed gold, a tap = `setAlternateIconName` (iOS shows its own
  notice; what iOS answers is logged, "icon: ..." in raze-log.txt), the pick
  iOS said OK to kept (`iosTouchIconChoice`, "" the default) and ringed
  (iOS may keep reporting the old icon until a restart) with "Icon change
  may need a phone restart to show"; "The icon couldn't be changed" on an
  error; a tap on ICON's name = the first, the default. A touch off the
  panel closes it (the tray closes). Opening it closes HUD's and
  GRAPHICS' panels and they close it. BUTTONS held 0.45 s (ring) = 100%
  opacity and every button back to its place and size, the toast "Buttons
  back to normal: 100% opacity, every button in its place and size", a
  success haptic, the panel closed; the icon left alone. Messages fit their
  words and, while the panel is open, sit just under it in front of
  everything (`placeMessage`).
- MOVE & SIZE (the editor, `startMoving` / `stopMoving` in the view): the
  game holds still (`_bMoving` in `IOSTouch_HoldsGame`); every button in
  play shows with a dashed ring (FIRE, SECONDARY, CROUCH, USE, JUMP, NEXT
  WPN, PREV WPN, SAVE, LOAD, MENU, CAMERA and CHEAT as switched, and the
  item buttons the player has); a bar under the top row: "Drag to move /
  Tap one to size", the size, SIZE, ALL, RESET, DONE. Drag a button: each
  on its own; let go, it is kept in the safe area, clear of the corners,
  the cutout's band and the others (`IOSTouchLayout_Settle`). Tap one =
  picked (gold ring), SIZE sizes it alone ("FIRE 120%"); empty screen or
  ALL = SIZE sets every button ("ALL 100%", "ALL MIXED"), 70-150% in 5%
  steps. Double tap = that one back. RESET held 0.5 s (gold ring) = all
  back ("Buttons back where they started, at their normal size"); a tap
  only says "Hold RESET to put every button back". DONE closes it. A
  change of mode closes it too. Words stay whole on a line (`fitLabel:`).
- How it works: the moves are offsets from the layout's places plus a
  size, kept per screen size (NSUserDefaults `iosTouchButtonOffsets_<w>x<h>`,
  text `#:2;NAME:dx,dy[,size]`, names `_astrMoveNames`: FIRE, SECONDARY,
  CROUCH, USE, JUMP, NEXTWPN, PREVWPN, SAVE, LOAD, MENU, CAMERA, CHEAT,
  ITEM0..ITEM5). The core applies them after the layout
  (`IOSTouch_ApplyMoves`, from the end of `IOSTouch_LayoutButtons` and
  from `IOSTouch_PlaceItems` when the items come and go): each button from
  its normal place (`_afNormX/Y/R`), radius times its size, then those moved
  or sized resolved clear of the rest (`IOSTouchLayout_Resolve`). So FIRE's
  lift above the pills or bar still works with a move on top, the items
  still close up and each item place has its own move. The layout runs on
  the buttons' own radii (`_afBaseR`). The view draws a moved button scaled
  (a transform; the items at their radius); MENU's tray, the messages and
  FPS stay where the normal layout puts them. Plain C core:
  `ios/IOSTouchLayout.c/.h` (the shared kit, unchanged); its test
  `ios/rig/IOSTouchLayoutTest.c` (`cc -std=c99 -Wall -Wextra -Werror -O2 -I
  ios ios/IOSTouchLayout.c ios/rig/IOSTouchLayoutTest.c -lm`).
- Icons: PNGs in `ios/icons`, in the row's order (`1-duke.png`,
  `2-powerslave.png`, `3-blood.png`, `4-redneck.png`,
  `5-shadowwarrior.png`; the first is the app's icon). `ios/icon_choices.sh`
  (the kit's, run after the build by `source/CMakeLists.txt`) makes them an
  asset catalog in the phone and iPad sizes (no 1024 px App Store icon),
  compiles it into the app, puts the icon keys in Info.plist and writes
  `SWIconChoices` and `IconChoice-<name>.png`. Adding an icon is adding a
  PNG. Original art only (no game art in the icons).

### The cheat, LEVEL, CAMERA

- **CHEAT** (`sithewok`): the tray's CHEAT shows the button and switches
  the cheat on, or leaves cheat mode; CHEAT held 0.5 s = on/off; a tap
  opens the cheat menu (below). Its picture is the game's own, its
  hero's line plays as it comes on. Duke's is his worn radiation sign
  (tile 3392, `CheatSign`) made into the whole button by
  `IOSIconLook_CheatSign` (cropped to its yellow circle, hq4x, a black
  rim; off grey and dim, the button at 0.8; on its yellow orange-hot with
  a wide orange halo, the rim crisp over it): `IOSTouch_SetCheatPictures`,
  216 px covering 72/44 of the button; the nuke button if 3392 isn't the
  sign (another edition). The others the same way with a style
  (`CheatSignStyle`, `IOSIconLook_CheatSignStyled`: on lit and warmed, a
  halo of the game's colour, the rim crisp; off grey and dim): Redneck the
  Dairy Air Farm sign's cow (2700, cropped to 0.68), Rides Again the No. 20
  pig sign (7910), amber; Blood the trapped soul (820), red; Shadow Warrior
  the fortune cookie (ICON_BOOSTER 1810, the owner's pick over the
  yin-yang), inset on a dark disc as before (`bEmblem`, 0.84 of the disc),
  in its own colour on (`fOnColour` 1.0), an amber glow;
  PowerSlave the gold pharaoh mask (590, the owner's pick over the gold
  ankh 798) on a lapis disc (0.86 of it), a gold glow. Where the sign
  isn't there, CheatIcon's picture is made into the button in that style
  (PowerSlave: the drawn ankh). Rig dumps: `<dump>.cheatpic.rgba` (on, off). While on (single
  player, where the game's cheats work): god mode, "give all" at each
  level, ammo kept full. JUMP, USE and CROUCH have no cheat holds.
- **The cheat menu** (CHEAT tapped; the Half-Life and DOOM ports' design):
  a panel under CHEAT (`IOSTouchLevelPanel`, gold border), a row per
  switch of the game's own cheats: name, what it does, ON / OFF (gold); a
  row tap switches and the menu stays; a touch elsewhere closes it and
  does nothing more; the game held still while open; independent of the
  main cheat; all off at a new level and when CHEAT is hidden; a save
  loaded: off too, except the rows whose state the save keeps and only a
  cheat turns on (`uCheatSwitchesSaved`: Duke / Redneck Full map and
  Monsters off, Blood Full map, SW Fly, Noclip, Full map, PowerSlave
  Noclip, Full map, Snake cam): on in the save, they show ON and are the
  switch's (off turns them off); only what a switch turned on is turned off again, and only in
  its own level: as the level is left (finished, a save loaded, a new
  game, the menus: `IOSGame_LevelLeaving`, from `GameTicker` before it
  acts), so nothing of theirs is carried over; at the start they are only
  forgotten (3), never undoing what the new level or the loaded save has
  (Blood's boots, Leonard's drink); single player, where the game's
  cheats work. Rows from each part (`CheatRows`, `CheatSwitchOn`,
  `CheatSwitch(i, 1 on / 0 off / 2 kept on / 3 forgotten / 4 ended)`: 3
  drops what waits and turns off what the game keeps outside levels and
  saves (Duke's noclip, monsters off, cashman; Blood's noclip; SW's bunny
  rockets; PowerSlave's flashes); 4 is for a switch still on after 0 as
  the level is left by anything but a load (finished, a new game, the
  menus): SW lands a flying player at once in the level left (the next
  level keeps `PF_FLYING`), the others take it as 3; at most
  `IOSTOUCH_CHEAT_ROWS` 8; the panel sized for them), set straight in the
  game's variables; `CheatSwitchesFrame` in `IOSGame.cpp` keeps the wanted
  ones on. Duke / NAM / WW2GI: Noclip (`ud.clipping`), Full map
  (`gFullMap`), Monsters off (`actor_tog` 1; off: the ones it hid, cstat
  just `CSTAT_SPRITE_INVISIBLE`, made solid as the game's 2 does in a tic,
  and `actor_tog` 0: 2 kept went on setting every monster's cstat, new ones
  too, until the app closed; a save keeps them hidden, not `actor_tog`, so
  all monsters about hidden that way reads as on, leaving out the ones the
  game hides itself: the dead and LizTroopers hiding, `AITROOPHIDE`;
  those were taken for the switch's and a load turned it on), Cashman (`ud.cashman`), Third-person view
  (`over_shoulder_on`). Redneck: the same as Noclip, Full map, Critters
  off, Cluck, Third-person view; Rides Again adds Drug mode (`DrugMode`),
  Instadrunk (`drink_amt` 90, topped up under 80; off: the drink he had
  before, kept only the first time it comes on: `drunkBySwitch`), Seasick
  (`sea_sick_stat`). Blood: Noclip (`gNoClip`), Full map, Guns akimbo,
  Jump boots, Invisibility, Delirium (power-ups `powerupActivate`, their
  time topped up, off `powerupDeactivate`; the jump boots' pack slot put
  back as it was; while the switch gives the boots, their item button
  is hidden: `bootsBySwitch`). Shadow Warrior: Fly (`ToggleFlyMode`; without god mode
  too: `iosSWFlyAllowed` in `PlayerFlyKey`), Noclip (`PF_CLIP_CHEAT`),
  Full map, Bunny rockets (`sw_bunnyrockets`). PowerSlave: Noclip
  (`bSlipMode`), Full map (+ `bShowTowers`), Snake cam (`bSnakeCam`),
  Lights (lobolite: `bDoFlashes` off, `g_visibility` 512; off 1024).
  Rig: `cheatrow <i>`, `cheatrows`, the dump's `cheatrows`, `cmd
  ios_rigcheat` (wanted, applied, in the game; the soar), `cmd
  ios_rigwater_duke [n]` (Duke / Redneck: into the n-th underwater
  sector, to try swimming by the view; E1L4 has one).
- **LEVEL** (tray, any single-player level, and the host's in a network
  game): the game's levels; a tap goes there (in a network game a new game
  of that level for everyone, `Net_StartGame`, as the menu's New Game).
- **CAMERA** (top row): tap = photo, hold 0.5 s = selfie, slide sideways =
  burst, down = Action Freeze, up = the cinematic burst; the tray's CAMERA
  shows/hides it, held its options. `source/core/ioscamera.cpp` and each
  game's `ios_pose_*.cpp`.

## Testing without a Mac (the Linux rig)

- Configure a desktop build with `-DRAZE_TOUCH_RIG_SOURCE=$PWD/ios/rig/IOSTouchRig.c`
  and `-DCMAKE_C_FLAGS=-DRAZE_GLES_RIG -DCMAKE_CXX_FLAGS=-DRAZE_GLES_RIG`
  (ZMusic from a local build: `ZMUSIC_INCLUDE_DIR`, `ZMUSIC_LIBRARIES`);
  `make raze` and `make raze_pk3` (the ZScript is in the pk3).
- Run under Xvfb (`-screen 0 2000x921x24`, the owner's phone's screenshots)
  with `HOME=<scratch>` (its `raze.ini` points at the data; set `win_w`,
  `win_h` there for the window's size), `TOUCHRIG_SCRIPT=<script>`,
  `TOUCHRIG_LOG=<log>`, `TOUCHRIG_SCREEN="956 440 62 21"` (points wide,
  high, side and bottom insets; default the iPhone 14's 844 x 390) and
  `TOUCHRIG_DUMP=<file>` (`TOUCHRIG_ANYMODE=1`: the script's clock from the first frame, menus too, to drive the main menu); `./raze -nosound -stdout -gamegrp DUKE3D.GRP -map
  E1L1` (REDNECK.GRP E1L1, SW.GRP `$bullet`, BLOOD.RFF E1M1, STUFF.DAT LEV1).
- Script lines are `<seconds> <command>` (at most 8192 lines), seconds
  from the first frame of play; all lines due run in one frame, so leave a few seconds after a
  `cmd give all` or an `xshot` (it takes over a second). Commands: `down /
  move / up <id> <x|@BUTTON> <y|@BUTTON>` (`@QUICKSAVE`, `@MENU`,
  `@TRAYHUD`, `@ITEM0`...), `log`, `buttons`, `items`, `hud <split|strip|
  csplit|cstrip|classic|none> [face]`, `hudsize <small|medium|large|normal>`,
  `hudpick <row> <choice>` and `hudreset <row>` (HUD's panel: rows 0 LOOK,
  1 SIZE, 2 FACE, 3 GUNS, 4 HUD), `hudopacity`, `opacity`, `buttonspanel`,
  `moveset <NAME> <dx> <dy>`, `movesize <NAME> <0.7-1.5>`, `moves`,
  `movesreset` (MOVE BUTTONS' moves, applied as the app does; the editor's
  touches are the view's, not in the rig), `frames`, `lookstats`, `dump <name>`, `cheatrow <i>`, `cheatrows`, `xshot <png>`, `cmd <console
  command>` (`give all`, `ios_rigpos`, `ios_riginv_duke`, `ios_rigset_duke
  health|ammo <n>`), `picklevel`, `quit`. Shadow Warrior's level tools:
  `ios_rigstat_sw` (map, place, health, kills, secrets, keys, RSS),
  `ios_riglist_sw` / `ios_riggo_sw <exits|keys|items|secrets|enemies|bosses>
  <i>` (a warp to it: facing a switch, then `down 1 @USE @USE`; in a
  sector exit or secret it triggers), `ios_rigwarp3_sw x y z [yaw]`,
  `ios_rigset_sw health|ammo <n>`, `ios_rigactor_sw <sprite>`.
- The rig's raze.ini wants `vid_preferbackend=2` and `gl_es=true` (OpenGL
  ES: otherwise a black screen and GL errors); run it under `stdbuf -oL`,
  or the last console lines are lost at `quit`. `@BUTTON` needs both
  coordinates: `down 1 @USE @USE`.
- The rig draws no overlay: `dump` writes its state (buttons, items, HUD)
  and the items' pictures, to draw it over an `xshot` outside the rig.
- Objective-C (the overlay's view, `i_ios.mm`, the picker, `iosPhotos.mm`)
  only compiles in CI. Gameplay on the phone is only tested by the owner.

## CI

`.github/workflows/ios.yml` (macos-15, newest Xcode): deps cached, host
tools, the iOS build, `Raze.ipa`, a check that no game data is in the app.
Pushes to `ios` publish the public `ios-latest` release, marked Latest and
put at the top of the AltStore / SideStore source (body's first
line "Build <run> · <YYYY-MM-DD>"); a manual run on another branch (`gh
workflow run ios.yml --ref <branch>`) builds without publishing: use one to
compile-check Objective-C. The build stamp ("build 80 · Nov 9") shows under
the open MENU tray.

Numbered releases: a manual run of `ios` with `release=<tag>` (`gh workflow
run ios.yml --ref ios -f release=ios-v0.1`), modelled on Serious Sam's: it
stops unless the run is on `ios`, the tag is `ios-v*` and not on another
commit, and `ios/RELEASE_NOTES.md` has the exact line `### What's in <tag>`;
it creates the tag at the built commit with the notes as its text and only
the files in `RELEASE_IPAS` (`Raze.ipa`), then adds the release to the
AltStore / SideStore source `ios/altstore-source.json`
(`ios/update_altstore_source.py`, committed to `ios` by GITHUB_TOKEN, which
starts no run). Every run fails if game files end up in the app. The README's
top section, `docs/ios/screenshots/` and the source's icon
(`ios/icons/1-duke.png`; `docs/ios/icon-1024.png` is a copy) are for
people finding the port.

## Rules

- **Game data:** never commit, upload, bundle or publish game files (GRP,
  RFF, ART, MAP, STUFF.DAT, installers, zips), here or anywhere public. Work
  on local copies only, outside the repository.
- **Commits:**
  - Identity `Claude <noreply@anthropic.com>` (already configured); never
    the owner's email or name. Subject `iOS: ...`, then a plain wrapped
    body.
  - End with the attribution trailer lines your session provides. Apart from
    those, no AI model names in commits, code or docs.
  - No PRs unless asked. Never stash, reset or check out over a working tree
    that another job may be editing. Push with `git push -u origin ios`
    (pull first); never force-push, never push tags.
- **Releases:** each push to `ios` updates the public `ios-latest` release,
  the repository's Latest release and the top of the AltStore / SideStore
  source: every build goes to everyone (the owner's call, Dec 2026).
  Numbered releases are optional (one is Latest until the next push). Before
  a numbered release or other public text (README, website wording, release
  notes), build a preview and wait for the owner's explicit go.
- **Touch controls standard** (shared with the owner's other ports; keep it
  the same):
  - Move stick where the left thumb lands; drag elsewhere to look.
  - SAVE / LOAD: tap = the game's Save Game / Load Game menu; a 0.3 s hold
    with a ring = quick save / quick load. Sliding off cancels; SAVE wins a
    tie (LOAD's tap does nothing while SAVE is held); only a finished hold
    saves or loads, a tap never does.
  - MENU: tap = game menu; hold 0.45 s = tray with LOOK, SENS, GYRO, FPS,
    HUD, BUTTONS, GRAPHICS, CAMERA, CHEAT, LEVEL, GAMES, keyboard, and the
    build stamp under it.
  - BUTTONS: tap = its panel (OPACITY, MOVE & SIZE, ICON, see "BUTTONS");
    held 0.45 s = 100% opacity and every button back in its place and
    size (the icon left alone).
  - GRAPHICS: tap = its panel under the tray (as HUD's: dark, rounded,
    chips): PIXELS (SMOOTH, the default / SHARP: `gl_texture_filter` 4 / 5)
    and DETAIL (ORIGINAL / 2X / 4X / 6X: xBRZ, `gl_texture_hqresizemode`
    4 and `gl_texture_hqresizemult`; 6X is for the owner's test, to go
    once tried), each with a line saying what the chosen one does; a
    row's name = its default; held 0.45 s = both defaults. Kept
    (`iosTouchGraphics`: bit 0 sharp, bits 1-2 the detail). Opening it closes HUD's and BUTTONS' panels and back.
  - LOOK: the drag's look speed ("LOOK 1x"); a tap steps 0.5, 0.75, 1,
    1.25, 1.5, 2, 2.5, 3x; held 0.45 s (ring) back to 1x. Remembered.
  - GYRO: OFF (default) / TOUCH (aims while either thumb is down) / ALWAYS.
    SENS 1.0/1.5/2.0/3.0, default 1.5. Remembered.
  - HUD: tap = its panel (LOOK, SIZE, FACE, HUD opacity, see "The HUD");
    a row's name = that row's default; held 0.45 s = all the defaults.
  - FPS: tap = show/hide the readout; held 0.45 s (ring) = 60 <-> 120.
    Remembered.
  - NEXT WPN / PREV WPN: tap = next/previous; a 10 pt slide opens the
    weapon wheel at once; a 0.3 s hold opens it to tap. The gap at the
    bottom cancels. The game holds still while a wheel is open. A haptic
    tick per slice.
  - HUD and buttons stay clear of the corners, the notch or Dynamic Island,
    and the home bar (Raze's own status bar, CLASSIC, goes to the very
    bottom: the owner's choice).
- **Testing:** say plainly what was and wasn't tested. The owner tests on
  the device.
- **Lean mode:** small contexts, no full log or file dumps
  (grep/sed/head/tail), reuse builds.
- **Talking to the owner:** plain words, short messages, direct links, and
  honesty about mistakes and untested things. If they skip a question,
  choose a sensible default and say what you chose.
