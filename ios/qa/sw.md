# Shadow Warrior: QA checklist (team/sw)

Tested on the Linux rig (desktop build with the phone's OpenGL ES path on
Mesa, Xvfb 2000x921, `TOUCHRIG_SCREEN="956 440 62 21"`), GOG Classic
Complete data (Sw.grp 1.2, WT.GRP, the loose `dragon` folder). Run with
`-nosound` unless said. "Warped" = the rig's `ios_riggo_sw` (see
CLAUDE.md), not walked. Nothing here is tested on a phone: Vulkan/Metal,
touch feel, iOS memory limits and sound on the device are NOT checked.

Legend: OK = seen working; BUG = reproduced; SUSPECT = seen, not
reproduced; NC = not checked.

## Episode 1: Enter the Wang

| Level | Checked | Result | Not checked |
|---|---|---|---|
| 1 $bullet Seppuku Station | loaded by `-map` and as the first of a chain; keys 2 (silver master key picked up by warp, the other via the cheat); all 6 secrets triggered (6/6); exit switch (yin-yang, sprite 403) by USE through the touch USE button -> summary -> next level; quick save + quick load mid-level; cheat on (tray CHEAT: god, give all); cheat menu rows (Fly, Noclip, Full map, Bunny rockets) on, kept/dropped by a load as designed, all off at a new level; item buttons (medkit heals 40 -> 100 and dims at full health; smoke bomb runs; night vision on/off with the green enemies; gas bomb and caltrops counts drop and the row closes up); weapon wheel: all 11 slices pick their weapon (fists, sword, shurikens, riot gun, uzi, missiles, grenades, sticky bombs, rail gun, guardian head, ripper heart), the bottom gap cancels; FIRE with each; the 6 HUD looks (SPLIT, STRIP, CLASSIC SPLIT, CLASSIC STRIP, CLASSIC, NONE) screenshotted, numbers match the CLASSIC bar (100/100, 200 uzi ammo, keys); CAMERA photo, selfie, Action Freeze: level hash identical after | OK | walking the level start to end; doors/lifts by hand; enemy AI watched only in passing (coolies, ninjas attack and die); flash bomb; sounds; LEVEL list; dying and restarting |
| 2 $dozer Zilla Construction | reached by $bullet's real exit (carrying the cheat's inventory); 7/7 secrets; sector exit (sector 649, hitag 3) -> summary -> $shrine; quick save/load | OK | walking; doors; AI; sounds |
| 2 $dozer: vehicle and turret | the vehicle (object 1, sector 600): USE gets in, the stick drives it (x -5614 -> -5178), FIRE fires, the wheel can't be opened while driving (`canselect 0`), CLASSIC SPLIT drawn over the vehicle's view, USE gets out (`canselect 1` again); the turret (object 8, sector 145): USE gets in, the look turns it (yaw 90 -> 141), FIRE fires, USE out; xshots of each look right | OK | the boats ($boat), the mgun turret ($yamato); a vehicle on the phone's touch stick |
| 3 $shrine Master Leep's Temple | reached by $dozer's exit; 8/8 secrets; exit sector 393 -> $woods; quick save/load (also 45 in a row for memory) | OK; the exit switch sprite 527 (hitag 4) is at z 4 over a floor at 3532: no floor in reach found by the rig, not used | walking; the switch exit; AI; sounds |
| 4 $woods Dark Woods of the Serpent | loaded; 5/5 secrets; the Serpent (health 3800) killed with the sticky bombs (cheat): its ending cutscene, then the summary (the episode's end) | OK | the exit switch sprite 1354 (hitag 1): USE did nothing on the rig (behind the boss?); walking; AI; sounds |

## Episode 2: Code of Honor (rig chains, cheat on: all keys picked up or held, every secret triggered, quick save + key warp + quick load, the exit used)

| Level | Checked | Result | Not checked |
|---|---|---|---|
| 5 $whirl Rising Son | loaded by `-map` (start of the chain); 7/7 secrets; the keys; quick save/load; exit switch 441 by USE -> summary -> $tank | OK; switch 1055 (hitag 6) not reachable on the rig; **bug found and fixed** (a62e429): after a fall off the map (rig warp into no sector) Lo Wang had 0 health in god mode and took it into $tank | walking the level; AI and sounds; doors by hand |
| 6 $tank Killing Fields | reached by $whirl's exit; 5/5 secrets; a fortune cookie (+50, its line shown); exit switch 512 -> $boat | OK | walking the level; AI and sounds; doors by hand |
| 7 $boat Hara-Kiri Harbor | reached by the exit; 5/5 secrets; exit -> $garden | OK | walking the level; AI and sounds; doors by hand |
| 8 $garden Zilla's Villa | reached by the exit; 6/6 secrets; exit -> $outpost | OK | walking the level; AI and sounds; doors by hand |
| 9 $outpost Monastery | reached by the exit; 5/5 secrets; exit -> $hidtemp | OK | walking the level; AI and sounds; doors by hand |
| 10 $hidtemp Raider of the Lost Wang | reached by the exit; 6/6 secrets; exit -> $plax1 | OK | walking the level; AI and sounds; doors by hand |
| 11 $plax1 Sumo Sky Palace | reached by the exit; 5/5 secrets; the Sumo (health 6000) killed with the sticky bombs, about 70 s -> the summary -> $bath | OK; its exit switch (sprite 6) is the boss's, not used; a Serpent (id 1300) is also in the level, not fought | walking the level; AI and sounds; doors by hand |
| 12 $bath Bath House | loaded by `-map`; 5/5 secrets; exit switch 354 -> $airport | OK | walking the level; AI and sounds; doors by hand |
| 13 $airport Unfriendly Skies | reached by the exit; 7/7 secrets; the secret exit (sector 221) -> $auto | OK; the main exit switch 1067 (-> $refiner) is boxed in by walls on the rig: not used | walking the level; AI and sounds; doors by hand |
| 22 $auto Auto Maul (secret) | reached by $airport's secret exit; 6/6 secrets; exit switch 325 -> $refiner | OK | walking the level; AI and sounds; doors by hand |
| 14 $refiner Crude Oil | reached by $auto's exit; 3/3 secrets; exit sector -> $newmine | OK | walking the level; AI and sounds; doors by hand |
| 15 $newmine Coolie Mines | reached by the exit; 5/5 secrets; exit sector -> $subbase | OK | walking the level; AI and sounds; doors by hand |
| 16 $subbase Subpen 7 | reached by the exit; 5/5 secrets; exit sector -> $rock | OK | walking the level; AI and sounds; doors by hand |
| 17 $rock The Great Escape | reached by the exit; 6/6 secrets; exit switch 428 (on an upper floor: the rig's search fixed for rooms over rooms) -> $yamato | OK | walking the level; AI and sounds; doors by hand |

| 18 $yamato Floating Fortress | reached by $rock's exit; 6/6 secrets; exit -> $seabase | OK | walking the level; AI and sounds; doors by hand |
| 19 $seabase Water Torture | reached by $yamato's exit; 6/6 secrets | OK; exit switch 916 not reachable on the rig (it seems to sit on a moving part) | the exit; walking; AI; sounds |
| 20 $volcano Stone Rain | loaded by `-map`; 5/5 secrets; the Serpent (3800) and then the Sumo (6000) killed (sticky bombs, about 4 min) | OK | its exit after the bosses (not found by the rig); walking; AI; sounds |
| 21 $shore Shanghai Shipwreck (secret) | loaded by `-map`; 5/5 secrets; exit switch 143 -> $plax1 | OK | walking; AI; sounds |

## Wanton Destruction (WT.GRP, `-rigpick wanton`, the same chain)

| Level | Checked | Result | Not checked |
|---|---|---|---|
| 1 $whirl Chinatown | loaded; 7/7 secrets; exit -> 2 | OK | walking; AI; sounds |
| 2 $tank | reached by the exit; 8/10 secrets (the chain warps to 8 only); exit -> 3 | OK | 2 secrets; walking; AI |
| 3 $boat | reached by the exit; 5/5; exit -> 4 | OK | walking; AI |
| 4 $garden | reached by the exit; 7/7; exit -> 5 | OK | walking; AI |
| 5 $outpost | reached by the exit; 8/8; exit -> 6 | OK | walking; AI |
| 6 $hidtemp | reached by the exit; 3/3; exit -> 7 | OK | walking; AI |
| 7 $plax1 | reached by the exit; 6/6 | OK; its exit is a boss's, not used | the boss |
| 8 $bath | loaded by `-map`; 4/4; exit -> 9 | OK | walking; AI |
| 9 $airport | reached by the exit; 8/8; exit -> 10 | OK | walking; AI |
| 10 $volcano Skyline | reached by the exit; 3/3; the Sumo (500), the Serpent (1000) and Zilla (6000) killed: the summary (the end) | OK | walking; AI |
| 11 $shore Redwood Forest (secret) | loaded; 5/5; exit -> $boat | OK | walking; AI |
| 12 $auto The Docks (secret) | loaded; 5/5; exit -> $hidtemp | OK | walking; AI |

## Twin Dragon (GOG's loose files in "dragon"; found only after 0e9fdb2)

| Level | Checked | Result | Not checked |
|---|---|---|---|
| 1 $WHIRL Home Sweet Home | `-rigpick twin -map $WHIRL`; 3/3 secrets; exit -> 2; its own art seen | OK | walking; AI |
| 2 $tank City of Dispair | reached by the exit; 5/5; exit -> 3 | OK | walking; AI |
| 3 $BOAT Emergency Room | reached by the exit | OK | its secrets and exit (the chain started again at 4) |
| 4 $GARDEN Hide and Seek | loaded; 4/4; exit -> 5 | OK | walking; AI |
| 5 $OUTPOST Warehouse Madness | reached by the exit; 6/6; exit -> 6 | OK | walking; AI |
| 6 $HIDTEMP Weapons Research Center | reached by the exit; 5/5; exit -> 7 | OK | walking; AI |
| 7 $plax1 Toxic Waste Facility | reached by the exit; 3/3; exit -> 8 | OK | walking; AI |
| 8 $BATH Silver Bullet | reached by the exit; 5/5; exit -> 9 | OK | walking; AI |
| 9 $AIRPORT Fishing Village | reached by the exit; 3/3; exit -> 10 | OK | walking; AI |
| 10 $refiner Secret Garden | reached by the exit; 5/5; exit -> 11 | OK | walking; AI |
| 11 $newmine Hung Lo's Fortress | reached by the exit; 4/4; exit -> 12 | OK | walking; AI |
| 12 $SHORE Prison Camp | reached by the exit; 5/5; exit -> 13 | OK | walking; AI |
| 13 $volcano Hung Lo's Palace | reached by the exit | OK as far as tried | no exit tagged and no boss of the usual three found by the rig: its end not reached; secrets |

## Features (rig)

| Feature | Checked | Result |
|---|---|---|
| Diving by the view | $seabase water sector 152: look up + stick forward rose 148, look down sank 319 (`PF_DIVING`) | OK |
| Fly (cheat menu) | the row on, `PF_FLYING`; look up + stick rose 182, look down sank to the floor | OK |
| Flash bomb | item button: count 2 -> 1 -> 0, the screen washed white, the row closed up | OK |
| Dying | health 1 near a coolie: dead, "Press 'Use' to continue", USE: the level again, health 100 | OK |
| LEVEL | the tray's LEVEL, levels 9 and 21 loaded; the list has 27: the 22 and five DM-only maps (marked "(DM only)") | OK |
| HUD looks per episode | the six looks (SPLIT, STRIP, CLASSIC SPLIT, CLASSIC STRIP, CLASSIC, NONE) screenshotted on E2 $yamato (in the boat), Wanton $garden and Twin Dragon $GARDEN: numbers and keys as the CLASSIC bar | OK |
| Heat seeker card | no cheat, $dozer's card (item 559): "Heat Seeker Card", heat seekers 0 -> 5 (switching to them: see the modes gap below) | OK |
| Crush death off the map | $bullet, no cheat, warped onto the card in a tight spot (item 85): **crashed** (signal 11, DoPlayerFall); fixed in 4f52317: dead, USE, the level again | fixed (upstream code) |
| Fortune cookie | $tank, health 60: "Fortune Cookie +50 BOOST", its saying, health 110 | OK |
| CAMERA on the add-ons | Wanton $garden and Twin Dragon $GARDEN: photo, selfie (3 shots), Action Freeze, cinematic, burst by the console; the level's hash the same before and after the selfie on both | OK |
| Saves across levels | quick save on $bullet (a secret found), LEVEL to $shrine, quick load: back on $bullet, the secret kept | OK |
| Load from the main menu | after the intro, the main menu's Load Game (its list with the save pictures), the first save loaded into its level ($yamato) | OK |
| Sound | OpenAL on a null device: no sound errors with fire, items, a switch; the music falls back to the GOG CD tracks (the "Music ... not found" lines are its tries) | OK (nothing heard: no speaker) |
| $yamato boat and mgun | the boat (object 5): USE in, the stick drove it (x -6824 -> -5688); the mgun (object 0, sector 245): the rig couldn't stand the player in its sector (moved out at once), USE did nothing there | boat OK; mgun not tested |
| Missile, head, riot gun modes | the wheel picks the missiles; a second pick of the weapon in hand does nothing (by design in IOSTouch.m) | **gap**: the heat seekers, the nuke, the head's napalm and ring of fire, the riot gun's grenade shells and the uzi's single / double are only reached by pressing the weapon's key again: not on touch |

## Memory (rig, desktop RSS and malloc heap)

- Level starts in a row ($bullet, $dozer, $shrine, $woods, four times
  round by `map`): RSS 613, 650, 669, 715 MB, then flat at 714-723 MB:
  no growth per level change.
- Quick save: **BUG, fixed** (upstream Raze): each save leaked the two
  compressed JSON buffers, ~200 KB a save (commit "free the save's JSON
  buffers"). Quick load alone: flat (624 -> 625 MB over 45 loads).
- Plain play: the heap rises ~20 KB/s in play (also with the game held
  by the weapon wheel, also with HUD NONE; flat in the menu) and drops
  back when the garbage collector runs: 301 -> 304 MB, back to 301 at
  ~3.5 min, then 301 -> 307 MB by 10 min (no second drop seen yet); RSS
  624 -> 631 MB in 10 min. Heaptrack (attached in play, then the game
  killed) shows Shadow Warrior's stacked-water copies made each frame
  (`PreDrawStackedWater` -> `CopySprite`, destroyed in `PostDraw`, freed
  by the GC) as the game's share, the rest Mesa's own (rig only). Looks
  like GC lag, not a leak; a longer run is for the memory member.

- Long run (after the save fix, 0095356's binary): 10 rounds of LEVEL to $bullet, $tank, $refiner, each with a quick save and a quick load (30 level loads, 30 saves, 30 loads, 10 min). Heap at $bullet's start 380.6, 380.9, 381.2, 381.2, 381.6, 381.6, 382.1, 382.2 MB; RSS 703 -> 713 MB. About 0.2 MB a round: no per-level or per-save leak seen (the plain-play GC sawtooth is bigger than this).

- One hour of plain play on $bullet (cheat on, walking, turning, firing each minute): heap 287 -> 297 MB by minute 10, a collection (290), then up without a drop to 325 MB at minute 56, a collection at about minute 57 (297). RSS 611 -> 652 MB (malloc keeps it). A 12-minute run with `gc full` at the end: 294.3 -> 289.5 MB, the DObjects 6800 -> 1625: the growth is garbage the collector frees, mostly SW's per-frame water copies (PreDrawStackedWater). Not a leak, but the collections came 10 then 47 minutes apart, the garbage peaking 35 MB over the baseline: a longer session may peak higher. Handed to the memory member. A second, 40-minute run counting DObjects every 2 minutes: collections at about minutes 8, 22 and 36, each from about 12,500 objects (heap +11 MB) back to about 1,700 (the baseline): regular there; the hour run's 47-minute gap was the longest seen.

## Suspects (not reproduced)

- HUD: in one run STRIP showed SPLIT's two pills and CLASSIC showed no
  bar; four reruns (with and without the rig's settings file, under CPU
  load) were all right. Probably the rig's screenshot timing.
- CAMERA cinematic burst: in 2 of 4 runs one or two transient effect
  sprites (statnum 6, STAT_SKIP4) had a different `hitag` (32 -> 34)
  after it than before; selfie and freeze always left the level
  identical.
