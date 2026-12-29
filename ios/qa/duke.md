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

Not checked yet in E1: a save loaded from another level and from the main
menu; trip mines, remote bombs, the expander, shrinking and stomping an
enemy; scuba by itself; the steroids' speed.
