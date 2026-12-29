# Redneck Rampage: the QA pass, level by level (Linux rig)

Tested on the Linux rig (desktop build, the phone's OpenGL ES path on Mesa
under Xvfb, 2000x921, the overlay's C core; no Metal/Vulkan, no UIKit view,
no real touches). Data: the GOG Redneck Rampage Collection (REDNECK.GRP,
Route 66, Rides Again), private, outside the repository.

How: `ios/rig/qa/mkrun.py` writes a script per level, `ios/rig/qa/rigrun.sh`
runs it; the rig's `ios_rigtour_duke` (in `ios_duke.cpp`, rig only) lists
and visits each level's switches, secrets, keys and exit. "Tour" below
means the player is put in front of the thing and the rig presses the
real USE / FIRE / stick touches. God mode on (console `godon`), so enemies
were present but not fought through.

Words used: OK = seen working in the log and/or a screenshot; NO = the tour
tried and it didn't happen (with the likely reason); not checked = not
tried.

## Episode 1 (`team/redneck`, Dec 29 2026)

Every level: loaded with `-map`; and E1L1 -> E1L2 -> ... -> E1L6 -> E1L7
reached through each level's real exit in one run, with the inventory
carried (give all at E1L1: items, weapons, ammo carried on; health
carried; god mode is lost on a load, upstream's way; the app's CHEAT
keeps god mode through a quick load: checked). Quick save (SAVE held) and
quick load (LOAD held) mid-level on every level: the player back at the
saved place, the level's state as saved.

| Level | Loaded | Secrets (tour) | Keys (tour) | Switches (tour) | Exit | Save / load | RSS start / after load / after next level |
|---|---|---|---|---|---|---|---|
| E1L1 Taylor Town | OK | 6 of 6 OK | 3 of 3 picked up | none in the level | OK: the touch plate brings Bubba, crowbar smack ends it (bonus screen, E1L2 starts) | OK | 590 / 704 MB / E1L2 at 740 MB (chain) |
| E1L2 Lumberland | OK | 2 of 2 OK | 3 of 3 | 10 of 15 OK; 5 NO: one key-locked, 4 not hit by the tour's aim (wall sprites off-centre) | OK: exit sector | OK | 561 / 669 / E1L3 707 |
| E1L3 Junkyard | OK | 11 of 11 OK | 1 of 3 (2 on ledges the tour didn't reach) | 2 of 3 OK | OK: Bubba | OK | 562 / 649 / E1L4 723 |
| E1L4 Drive-In | OK | 1 of 1 OK | 3 of 3 | 1 of 1 OK | OK: Bubba | OK | 580 / 652 / E1L5 717 |
| E1L5 Dairyair Farms | OK | 6 of 6 OK | 1 of 3 (no place found to walk up from) | 1 of 3 OK | OK: exit sector | OK | 590 / 618 / E1L6 640 |
| E1L6 Sewers | OK | 4 of 4 OK | none | 8 of 16 OK (others: same lotag groups, one-shots, aim) | OK: the exit pit (reached through a sector teleporter) | OK | 540 / 615 / E1L7 600 |
| E1L7 Smeltin' Plant | OK | 5 of 5 OK | 0 of 3 (ledges) | 4 of 10 OK (access switches NO even with all keys: suspect the tour's aim, not proven) | NOT FOUND: no exit sector, switch, Bubba or exit sprite in the map; how the episode ends here is still open | OK | 597 / 700 / - |

Checked once in the episode (E1L1, E1L7):

- HUD looks: SPLIT, STRIP, CLASSIC SPLIT, CLASSIC STRIP, CLASSIC, NONE:
  screenshots, numbers match the game's own (health 100, ammo 48, beer 0,
  cow pies 0; the classic bar's split pieces as designed). OK.
- Weapons: `give all`, slots 1-10, each fired: crowbar, revolver,
  shotgun, rifle, dynamite, crossbow, ripsaw, alien arm gun, (slot 9
  stayed on the shotgun: suspect, see below), teat gun: pictures and
  ammo counts right in the screenshots.
- Weapon wheel: opened by the NEXT WPN slide (the rig draws no overlay,
  so only the state was seen, not the look).
- CAMERA: photo, selfie (3), Action Freeze (on, then ended), cinematic
  burst: the level's hash the same before and after, the player's place
  and angle the same, the game unpaused after each. OK.
- Cheat (tray CHEAT on, its menu): all five rows (Noclip, Full map,
  Critters off, Cluck, Third-person view) switched on and off and the
  game's own variables followed; the game held while the menu is open.
  OK.
- LEVEL: its panel opened (the list is UIKit's: not seen on Linux).
- Pitch at the level start sometimes -17 degrees (looking up) on the rig:
  the X pointer's first motion; rig only, not on the phone.

Suspects (not proven yet):

- Slot 9 (powder keg) with `give all`: ammo 1, gotweapon set, but `slot 9`
  left the shotgun in hand. To check in the original.
- E1L7's ending (above).
- RSS climbs about 25-50 MB per level in one session (590 MB at E1L1 to
  866 MB at E1L6 in the chain); a quick load adds about 10-20 MB the
  first time, then little. Told to the lead / memory member: textures
  cached per level on Mesa (llvmpipe keeps them in RAM), not proven to
  be a leak.

NOT checked in episode 1: enemies' AI and deaths fought through (god mode,
tour only), sounds (-nosound), music, item buttons' use (only listed),
dying and restarting, a save loaded from another level and from the main
menu, swimming, the jetpack, every door by hand, the look of the overlay
(the rig draws none), anything on the phone.
