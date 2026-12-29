# Duke Nukem 3D: QA checklist (team/duke)

Data: the 20th Anniversary World Tour edition (DUKE3D.GRP and its loose
files): episodes 1-5, 49 maps. No add-ons are in the data (no Duke It Out
in D.C., Caribbean, Nuclear Winter, NAM or WW2GI): not checked.

How (Linux rig, OpenGL ES on Mesa, 2000x921, `TOUCHRIG_SCREEN="956 440 62
21"`, sound through OpenAL's null device so the sound log works): the
rig's level tour (`ios_rigtour_duke`, rig only). For each level: loaded with
`-map`; 12 items visited (picked up); every key visited (picked up); the
cheat switched on through the tray (MENU held, CHEAT tapped: god mode,
give all); every secret sector entered; the first 3 enemies visited (seen
from where they can be seen, shot at, the sounds playing listed); every
enemy killed (the game's own damage); quick save (SAVE held) and quick
load (LOAD held) after moving away (the place comes back); the normal exit
pressed (pistol shot first, for glass) with USE through the touch button;
screenshots at the start, each key, 3 enemies and the exit, looked at.
Memory is the rig's RSS (Linux, OpenGL ES on Mesa: only the changes mean
anything; the rig starts at about 500 MB without sound, 600 MB with).

What a tour does NOT check: playing the level's route by hand (doors,
lifts and switches on the way are only met where a teleport lands; locked
doors are not opened by walking up to them), the enemies' AI over time
(they are seen, shoot, hurt and die, but no fights are fought through),
scripted events away from the start and the exit, how the touch controls
feel, Metal/Vulkan (the phone's renderer), the phone's memory limits.

## Episode 1: L.A. Meltdown

| Level | Result | Checked | Not checked / notes |
|---|---|---|---|
| E1L1 Hollywood Holocaust | OK | 332 sectors, 736 sprites; key picked up (blue); 8/8 secrets; 33/33 enemies killed; 13 items picked up; quick save + load; exit: the glass in front of the button shot, then USE: summary screen (time, par, kills, secrets); E1L1 -> E1L2 by the exit in a chained run. RSS 500 MB at start, +25 MB after the tour | The nuke button can't be pressed through its glass (as in the original: `hitablockingwall`) |
| E1L2 Red Light District | OK | 3 keys (2 picked up: the third not reached by a teleport), 7/8 secrets, 62/65 kills, timed exit sector (lotag -2) taken: summary; arrived from E1L1 with what the player had | One secret sector not entered by the tool |
| E1L3 Death Row | OK | start in the electric chair: shocked (SHORT_CIRCUIT, white flashes, health falling) until moving off, as in the original; 3 keys, 10/10 secrets, 62/64 kills, exit button: summary | |
| E1L4 Toxic Dump | OK | 2 keys, 14/14 secrets, 59/61 kills, exit and secret exit (pal 14, lotag 6) both pressed (secret -> E1L6 in the chained run); jetpack soar by the view (looked up + stick forward: rose 177 units; looked down: sank); underwater sector reached, sinking by the view | Rising under water by the view not measured |
| E1L5 The Abyss | OK | the Battlelord comes from a respawn controller (lotag 4650): triggered, killed: the episode's ending (Duke over the Battlelord, then the logo); 6/7 secrets; arrived from E1L6's secret exit | The way to the Battlelord not walked |
| E1L6 Launch Facility (secret) | OK | 2 keys, 4/4 secrets, 42/42 kills; its exit is the secret button (lotag 5) back to E1L5 (taken in the chained run). Its other nuke button lies outside the map in the map file itself (x 536861694): unusable in the original too | |
| E1L7 Faces of Death | partly | 1 key, 2/2 secrets, 7/7 kills | Exit not taken: its secret button (lotag 5) couldn't be reached by the tool (a wall in front); its normal button is outside the map in the map file (as E1L6) |
| E1L8 User Map | OK | a 14-sector stub map (World Tour's): loads, items, no enemies, no exit | |

Once for the episode (E1L1 unless said):
- HUD: all six looks (SPLIT, STRIP, CLASSIC SPLIT, CLASSIC STRIP, CLASSIC,
  NONE) drawn, numbers match the game's (health 100, armour 100, ammo 200,
  keys); screenshots looked at. CLASSIC / CLASSIC STRIP's INV box is empty
  right after the cheat's "give all" (no item selected yet: icon 0) and
  fills once an item is used.
- Item buttons: medkit (dim at full health), steroids (used, ran down),
  HoloDuke, jetpack, night vision (each on, then off with a second tap).
- Weapons: every slot fired (pipe bomb thrown, shrinker, devastator,
  freezer seen in screenshots; sounds listed). Weapon wheel: opened by a
  slide off NEXT WPN, cancelled at the gap (the rig draws no overlay: its
  state only).
- CAMERA: photo, selfie (3), burst (10), Action Freeze (on, a photo, off:
  `ioscam_freeze`; the freeze has its own UIKit controls on the phone),
  cinematic burst (5): the level's hash the same before and after each,
  the player where he was.
- Cheat: on from the tray (god, give all, ammo kept full); its line plays
  (all five lines heard, Commander's "Suck it down" = commat.ogg); the
  cheat menu: every row on, then off (Noclip, Full map, Monsters off,
  Cashman, Third-person view: the view seen from behind Duke).
- Dying: USE restarts the level (health 100); LEVEL while dead: the picked
  level with health 100. The cheat switched on while dead brings Duke back
  (its god mode does, as the original's DNKROZ does).
- LEVEL: the list (49 levels), a row picked loads it.
- Saves: quick save / quick load in every level; a named save in each level
  of the chained run (E1L1 -> E1L2 -> E1L3 -> E1L4 -> E1L6 -> E1L5 ->
  ending); RSS through it 609 -> 682 MB, flat over the last three levels.

- More (E1L1): the shrinker shrinks a trooper (scale 0.63 -> 0.38, seen) and
  it is squashed walking into Duke; a trip mine placed on a wall (it stays,
  STAT_STANDABLE); a pipe bomb thrown and set off by the detonator (its
  explosion sound); a named save made in E1L1, E1L3 loaded, the save
  loaded from there (E1L1, the place and kills as saved), and loaded again
  from the start screens (the intro, the full console) after a fresh start.

Not checked yet in E1: the expander growing an enemy until it bursts (only
selected); a trip mine's laser set off by an enemy; loading through the
game's own Load Game menu (the console's `load` was used); scuba on its
own; the steroids' speed.

## Episode 2: Lunar Apocalypse

Each level toured as in E1 (all with the cheat after the pickups, god mode
from the start so the pickups are made alive).

| Level | Result | Checked | Not checked / notes |
|---|---|---|---|
| E2L1 Spaceport | OK | 2 keys (1 reached), 6/6 secrets, 22/22 kills, exit button: summary | |
| E2L2 Incubator | OK | key, 5/5 secrets, 47/48 kills (more enemies hatch from the eggs: kills' total grows 33 -> 48), exit: summary | |
| E2L3 Warp Factor | OK | 2 keys (1), 2/2 secrets, 29/30 kills, exit: summary | |
| E2L4 Fusion Station | OK | 7/7 secrets, 61/61 kills, exit: pressed from 20 units (from 32 or more the place in front is a higher ledge) | |
| E2L5 Occupied Territory | OK | 2 keys (1), 4/4 secrets, 42/44 kills, exit and secret exit (lotag 10) listed, normal exit: summary | |
| E2L6 Tiberius Station | OK | 2 keys (1), 7/8 secrets, 61/65 kills, exit: summary | one secret not entered by the tool |
| E2L7 Lunar Reactor | OK | 3 keys (1), 7/7 secrets, 54/62 kills, exit: summary | |
| E2L8 Dark Side | OK | 2 keys (1), 7/7 secrets, 97/103 kills (a Battlelord among them), the exit under water (scuba on by itself: "SCUBA GEAR ON"), exit: summary; secret exit lotag 11 listed. Highest RSS of the episode: 662 MB (741 sectors, 1325 sprites) | |
| E2L9 Overlord | OK | 4/4 secrets, 73/73 kills: the Overlord's death plays the episode's ending (Duke on the Overlord) | |
| E2L10 Spin Cycle (secret) | OK | 16/16 kills, secret exit (lotag 6) | |
| E2L11 Lunatic Fringe (secret) | OK | 25/25 kills, secret exit (lotag 9) | |

RSS at the end of each tour: 608-662 MB (by level size), back to about
610 MB at each new start.
Chained (real exits, carried inventory): E2L5 -> E2L6 -> E2L7.

## Episode 3: Shrapnel City

Toured as E2.

| Level | Result | Checked | Not checked / notes |
|---|---|---|---|
| E3L1 Raw Meat | OK | 7/7 secrets, 34/35 kills, exit: summary | |
| E3L2 Bank Roll | OK | 5/5 secrets, 32/34 kills, exit: summary | |
| E3L3 Flood Zone | OK | 5/5 secrets, 51/52 kills, exit: summary | |
| E3L4 L.A. Rumble | OK after a fix | 3/3 secrets, 43/44 kills, exit: summary | **Bug, fixed** (below). The first tours also died at the sentry gun: the tour put Duke overlapping a wall and the game's "squeezed" check killed him, god mode or not (as the original); the tour now checks for room |
| E3L5 Movie Set | OK | 4/4 secrets, 29/29 kills, exit: summary | |
| E3L6 Rabid Transit | OK | 6/6 secrets, 24/26 kills, exit: summary | |
| E3L7 Fahrenheit | OK | 4/4 secrets, 37/43 kills, exit: summary | |
| E3L8 Hotel Hell | OK | 3/3 secrets, 36/40 kills, exit: summary | |
| E3L9 Stadium | OK | 5/5 kills: the Cycloid Emperor's death plays the episode's ending | |
| E3L10 Tier Drops (secret) | OK | 4/4 secrets, 15/16 kills, exit: summary | |
| E3L11 Freeway (secret) | OK | 5/5 secrets, 60/67 kills, exit: summary | |

RSS 607-639 MB.

Chained by real exits, carried inventory: E3L1 -> E3L2 -> E3L3 -> E3L4 ->
E3L5 (secret exit) -> E3L10, and (a second run, started at E3L10) E3L10
-> E3L6 -> E3L11 -> E3L9, the Cycloid Emperor killed: the ending. (E3L6
went to E3L11 because the run started at E3L10 itself, so the game didn't
know it came from E3L5 and took its button as a secret exit; reached from
E3L5 it goes back to E3L6, then E3L7.) RSS in the chains 480-550 MB.

Once in E3 (E3L1), as in E1: every HUD look against the game's numbers,
the item buttons, the wheel, every weapon fired, CAMERA (photo, selfie,
burst, Action Freeze, cinematic burst: the level the same before and
after, 3 of 3), every cheat menu row on and off, dying and USE to start
again (FIRE doesn't, as the original), LEVEL. The same on E2L1, except
the cinematic burst there changed `cstat2` of three sprites (most likely
the automap's "seen" mark set by drawing from the camera; nothing else
changed): suspect, harmless.

**Fixed (E3L4): the cheat menu's "Monsters off" switched itself on after
a load.** With only hiding LizTroopers left (the game makes them invisible
until Duke comes near, `AITROOPHIDE`), a quick save loaded read as one
made with the switch on, and turned it on: every monster hidden and frozen
for the rest of the level, the row ON. Before: "cheat menu: row 2 on in
the save", actor_tog 1. After: neither. The game's own hidden monsters
(hiding troopers, the dead) are left out now.

Seen, not port bugs:
- God mode doesn't save Duke from being crushed or squeezed (a moving
  floor, a train, walls): the same in the original. He is then dead with
  100 health (god keeps it there), so a quick save is allowed and saves a
  dead Duke; loading it, USE ("Press Use to restart") loads that same
  save again, over and over. Getting out: the menu, another save or a new
  game. Also original behaviour, but a trap with the cheat on.
- The tour's `killall` doesn't kill LizTroopers while they hide.

**Fixed: god mode let enemies' bullets through.** Raze's god check lets
the LIGHTDAMAGE attackers through, and only the bullets' spark
(`DukeShotSpark`) has that flag; the original lets only the shrinker's
spark through. With the CHEAT on, bullets went on hitting Duke (the game
pushes a player it hits; at E3L10 something pushed him off the exit button
while enemies shot at him: likely this, not proven), his health put back
each tic. The hurt sounds and flashes a hit plays: not checked. Before: ShotSpark hits got through with god
on; after: every hit stops at the god check.

## Episode 4: The Birth

Toured as E3 (after the fixes above).

| Level | Result | Checked | Not checked / notes |
|---|---|---|---|
| E4L1 It's Impossible | OK after a fix | 2/2 keys, 7/7 secrets, 64/65 kills, exit: summary | **Bug, fixed** (below): the first tour aborted the game to the menu |
| E4L2 Duke-Burger | OK | 2 keys (1), 4/4 secrets, 52/59 kills, exit: summary | |
| E4L3 Shop-N-Bag | OK | 3/3 keys, 7/7 secrets, 74/77 kills, exit: summary | the first tour died at a key: the tour's spot, now checked for room |
| E4L4 Babe Land | OK | 2/2 keys, 4/4 secrets, 74/78 kills, exit: summary | |
| E4L5 Pigsty | OK | 3/3 keys, 4/5 secrets, 46/47 kills, exit and secret exit (lotag 11) listed, exit: summary | one secret not entered by the tool |
| E4L6 Going Postal | OK | 3 keys (2), 4/4 secrets, 67/70 kills, exit: summary | |
| E4L7 XXX-Stacy | OK | 2/2 keys, 3/3 secrets, 38/39 kills, exit: summary | |
| E4L8 Critical Mass | OK | 3/3 keys, 4/4 secrets, 36/36 kills, exit: summary | |
| E4L9 Derelict | OK | 3/3 keys, 4/5 secrets, 138/141 kills, exit: summary. 812 sectors, RSS 660 MB | one secret not entered |
| E4L10 The Queen | OK | 3/3 keys, 7/7 secrets, 72/72 kills: the Queen's death ends the level (summary) | the ending after the summary: in the chain below |
| E4L11 Area 51 (secret) | OK | 3/3 keys, 7/7 secrets, 49/57 kills, secret exit (lotag 6): summary | |

RSS 618-662 MB. (Once, after the abort below dropped the game to the
menu, 750 MB: the error path, not a level.)

Once in E4 (E4L2): the features as in E3, all OK (CAMERA the same before
and after, 3 of 3).

**Fixed (E4L1): "VM execution aborted: division by zero", the game
dropped to the menu.** The weapons' scripts divide by the distance across
the map between shooter and target, 0 when both stand at the same x and y
(here the tour had put Duke exactly on a pig cop; in play: hovering right
over an enemy, or one appearing on Duke). The original's distance adds 1.
Each of the 18 such distances (Duke's weapons, World Tour's flamethrower,
Redneck's ripsaw and Vixen attacks) is now at least 1/16 unit. Before:
Duke put on each of 15 enemies in turn (`ios_rigtour_duke onto`), the
third enemy's shot aborted the game. After: two runs, about 30 shots each
at distance 0, no abort. Redneck's two not tried.

E4 by its real exits, inventory carried (from E4L2): E4L2 -> L3 -> L4 ->
L5 secret exit -> E4L11 -> L6 -> L7 -> L8 -> L9 -> L10; the Queen killed:
summary. The ending (separately, from E4L10): the Queen's death, then the
"Thanks to all our fans" screen, then the title. OK.

## Episode 5: Alien World Order (World Tour)

Started with `-map maps/E5L1.map` (World Tour's maps are in a folder).

| Level | Result | Checked | Notes |
|---|---|---|---|
| E5L1 High Times | OK | 2 keys, 4/4 secrets, 34/51 kills, 1028 sectors | exit behind the VIP door (a keycard panel the tour doesn't press): not reached |
| E5L2 Red Ruckus | OK | 3 keys, 5/5 secrets, 136/143 kills, exit: summary | |
| E5L3 Bloody Hell | OK | 3 keys, 5/5 secrets, 99/101 kills, 2101 sectors, RSS 822 MB (the largest), exit: summary (see below) | |
| E5L4 Mirage Barrage | OK | 1 key, 6/6 secrets, 93/105 kills, exit: summary | |
| E5L5 Tour De Nukem | OK | 2 keys, 5/5 secrets, 105/112 kills, exit: summary | |
| E5L6 Golden Carnage | OK | 2 keys, 5/5 secrets, 138/146 kills, exit (nuke button, lotag 32767) pressed 4 units off its middle: summary | first tour missed it |
| E5L7 Hollywood Inferno (boss) | OK | 2/3 secrets, 56/62 kills; the bosses (Boss5 and the old ones) die, the level ends: summary | ending below |
| E5L8 Prima Arena (secret) | OK | 3 keys, 5/5 secrets, 52/55 kills | its secret exit button is out of the tour's reach: not reached |

RSS 629-822 MB. No VM aborts, no errors. The monsters left after the
tour's `killall` (E5L1's 16, and a few elsewhere) are fireflies while
shrunk: World Tour makes them unhurtable at that size (`minhitscale`),
so the rig's kill misses them too; not a bug.

E5 by its real exits, inventory carried (the jetpack): E5L2 -> L3 -> L4
secret exit -> E5L8 (its exit button is out of the tour's reach), and
E5L4 normal exit -> L5 -> L6 -> L7, the bosses killed, the ending, the
summary, the title. Features once (E5L2): all as in E3/E4, CAMERA the
same before and after (3 of 3).

E5L3's exit: a World Tour light (a sector effector) stands just in front
of the button's middle, so USE from dead centre finds the light; 4 units
to a side, the button is pressed and the level ends (summary). The same search as the original's (sprites with a tag are found);
likely not a port bug. (The tour now tries 4
units off as well: `ios_rigtour_duke nudge`.)

The E5 ending: Raze shows an episode's ending before the level's summary.
After the Boss5 kill: World Tour's campfire picture, then the summary,
then the title. OK.

Seen, not a port bug (rig only): one early rig run (before any level was
toured) stopped drawing at its first screenshot and ignored timeout's
SIGTERM for hours; killed. Not seen again in hundreds of runs.

## Memory across levels

Raze kept every texture it ever drew, so memory grew with every level
played. Rig RSS, going to each level in turn with `map` (8 E5 levels,
then E1L1-E4L1, then more), on team/duke before any fix:

| | fresh | after 13-24 level loads |
|---|---|---|
| DETAIL original | 611 MB | 944 MB, 998 MB on a second pass |
| DETAIL 4X | 716 MB | 2961 MB, still climbing (2626 MB after 7 levels) |

Not a leak per load: E5L2 <-> E5L3 eight times stays at 706 MB. The fix
is the memory member's (team/memory c3b9f94 + 1392669, on team/join: a
texture budget at each level's precache, a cap at high DETAIL, the iOS
memory warning). A version of mine (free what the new level doesn't use)
was reverted so the join keeps one; with it: 852-855 MB at original,
1129-1238 MB at 4X, both flat. The same runs on team/join (f86ca16, the
memory member's fix): original 606 MB -> 779 MB after the first pass,
811 MB peak on the second; 4X 706 MB -> 1109 MB peak, about 1000 MB at
the end. Lower than mine on both, so mine isn't needed.

## Leftovers

- The expander (E1L1, on a pig cop): each hit takes health (100 -> 58 ->
  16 -> -12), the killing one makes it grow (0.63 -> 0.69 -> 0.92) and
  burst. OK.
- The game's own Load Game menu from LOAD's tap: listed, RETURN loads the
  first (an autosave, into E2L4). OK.
- Under water (E1L4, `ios_rigwater_duke`): the scuba gear is used by
  itself (6368 -> 6296 in a few seconds); looking up with the stick
  pushed brings Duke up and out to the surface sector, as the original's
  water does. OK.
- Steroids (E2L1): from standing, the first ~0.6 s covered 70 units
  walking normally and 162 with steroids running, about double, as the
  game's code says. OK.
- Not tried: an enemy setting off a trip mine (the rig can't steer an
  enemy through the beam).
- **Fixed (OpenGL ES only): the save's picture in Load Game was noise.**
  Raze read it with `GL_RGB`, which OpenGL ES doesn't read; the picture
  kept whatever was in memory. Now read as RGBA and kept as RGB (also the
  `screenshot` command's read). Before / after on the rig: a new save's
  picture noise / the spot where it was made. The phone draws with Vulkan
  unless that fails, so this is the fallback renderer's (and the rig's).

## A long session (E5L2, rig, god mode)

RSS each minute: standing still for 10 min, 596 -> 597 MB (nothing grows
per frame, the touch overlay's core included); shooting and moving every
20 s for 10 min, 596 -> 655 MB while the sprites went 1475 -> 2596 (holes,
casings, debris, as the game makes them); 21 minutes of play with a quick
save + quick load (SAVE / LOAD held) every 5 min, 598 -> 653 MB in the
first 11 minutes, then flat at 654-659 MB. Each quick load landed on the
tic and spot it saved. No leak found in play. NOT proven: the phone (the
rig's RSS counts Mesa's copies), sound on (these ran with -nosound).

## Noclip into the void, and saving while dead

The lead's check (from sw's crash): cheat on, the cheat menu's Noclip,
walk through E1L1's rooftop fence out of the map (no sector), then USE,
the item buttons, a weapon change, CAMERA photo and selfie, the jetpack
and the soar, cheat rows, a quick save, Noclip off.

- **Fixed: the HoloDuke used outside the map crashed the game** (signal
  11 in `hud_input`, input.cpp:286): with no sector, no HoloDuke is
  made, and the code used it anyway. Now nothing happens. Duke's pipe
  bomb thrown out there had the same unchecked use (player_d.cpp; Redneck's
  dynamite checks): now checked too. Before: the crash at the second item
  button; after: the whole list runs through.
- **Fixed: a dead Duke could be saved, and loading it trapped you.** The
  game refuses a save at 0 health (as the original), but god mode keeps
  the health at 100 while a crush, a squeeze or Noclip switched off out
  of the map still kills (`quickkill`, as the original). Duke lay dead
  (PEXPLODEAD) at 100 health, SAVE's hold saved him, and after loading,
  USE ("restart") loaded that save again, over and over. Duke's
  `CanSave` (d_menu.cpp, every save: SAVE's hold, the Save menu, the
  console) now also says no while his action is a death's (PLYINGDEAD,
  PEXPLODE, PEXPLODEAD, PTHROWNBACK, PGROWING: set only once dead), and
  while he is outside the map (a save made there loads with Noclip off,
  so he dies at once, and USE loads it again). Before: "Quick save" twice
  (alive in the void, then dead), the load dead, USE reloading it. After:
  "Can't save now" twice, "No quick save yet", USE restarts the level
  alive. Redneck shares this code: not tried there (no data here).

## The camera and the automap

The lead's question: do the selfie's, the freeze's and the cinematic
burst's views mark parts of the level as seen on the automap? Counted
before a stage, at its end and after (seen sectors, walls, and sprites
marked seen): 12 stages in E1L1, E2L1, E3L1 and E5L2, never a change, and
the level hash equal each time. The sprites' mark was already held back
while the camera hides the HUD (`hw_drawinfo.cpp`); walls and sectors
weren't marked by those views here. No fix: nothing to show before and
after. The cstat2 change once seen in E2L1 (episode 2) didn't come back
in 15 more stages.

## Real fights and walked routes (one level per episode)

Fights (god mode, no kill command; `ios_rigtour_duke aim` turns Duke to
the nearest living enemy, four weapons per enemy, five enemies a level):
E1L1 11 kills, E2L1 6, E3L1 11, E4L1 11, E5L2 18. Fought: LizTroopers
(and their stay-put, ducking and jetpack kinds), LizMen, drones,
octabrains, pig cops (and divers), sharks, slimes, eggs, the new beast,
commanders, rotating guns. They shoot back, flinch, die and gib, with
their sounds (6-16 different ones a level); underwater tint, rockets,
devastator fire, pipe bombs all look right. No errors.

Routes walked (`ios_rigtour_duke door n` / `lift n`: Duke put in front of
a door or in a lift, then USE and the stick): 11 doors opened and walked
through by the stick (E1L1 3, E2L1 2, E3L1 1, E4L1 2, E5L2 3: the
sectors he passes logged), 7 of 8 lifts ridden (E2L1's warp elevators
448 units each way); the one that didn't move has a hitag (switch-run).
Doors he didn't pass are likely locked or switch-run: not looked at one
by one. Swinging doors (lotag 23) are left out (their sector is the door
itself).
