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

The tour's commands (console, rig only): `ios_rigtour_duke list [kind]`,
`go <kind> <n> [v]` (v: why each place was refused), `look <kind> <n>`
(picture, a monster's health), `state` (a hash of the level's sectors and
walls), `sect <n>`, `goto x y yaw [z]`, `transports`; kinds `switch exit
secret key monster item vehicle boss bubba`. Also `ios_riginv_duke` (items;
Rides Again's vehicles, gut, sea sickness), `ios_rigmem` (RSS),
`ios_rigmusic`, `ios_rigwater_duke [n|big]`. Script times are fixed, so in
a long chain a slow summary screen can push a level past its own lines.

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
| E1L7 Smeltin' Plant | OK | 5 of 5 OK | 0 of 3 (ledges) | 4 of 10 OK (access switches NO even with all keys: suspect the tour's aim, not proven) | OK: the boss (the turd boss, TURDBOSS.CON, included by GAME.CON): killed with the alien arm gun (1500 -> 0), the level's summary follows (`endofgame 2`) | OK | 597 / 700 / - |

Checked once in the episode (E1L1, E1L7):

- HUD looks: SPLIT, STRIP, CLASSIC SPLIT, CLASSIC STRIP, CLASSIC, NONE:
  screenshots, numbers match the game's own (health 100, ammo 48, beer 0,
  cow pies 0; the classic bar's split pieces as designed). OK.
- Weapons: `give all`, slots 1-10, each fired: crowbar, revolver,
  shotgun, rifle, dynamite, crossbow, ripsaw, alien arm gun, (slot 9: the
  tour's timing, closed at the end), teat gun: pictures and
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

Suspects at the time (both closed since, see "Closed suspects" at the end):

- Slot 9 (powder keg) with `give all`: ammo 1, gotweapon set, but `slot 9`
  left the shotgun in hand.
- RSS climbs about 25-50 MB per level in one session (590 MB at E1L1 to
  866 MB at E1L6 in the chain). Checked in episode 2: NOT a leak (see
  "Memory" there): it is the art of each new level cached, and it stops
  growing once the levels have been seen.

NOT checked in episode 1: enemies' AI and deaths fought through (god mode,
tour only), sounds (-nosound), music, item buttons' use (only listed),
dying and restarting, a save loaded from another level and from the main
menu (these five checked in episode 2, below), swimming, the jetpack, every door by hand, the look of the overlay
(the rig draws none), anything on the phone.

## Episode 2 (`team/redneck`, Dec 29 2026)

E2L1 -> E2L2 -> ... -> E2L7 through each level's real exit in one run
(give all at E2L1, god mode; a death at E2L2 without god mode: the player
died, health 0, and the game restarted him, health 100). Every level:
loaded, quick save + quick load mid-level OK, all secrets found by the
tour. E2L7's exit sectors end the episode: the summary screen, then the
ending (the UFO), the game ends ("endgame").

| Level | Secrets (tour) | Keys (tour) | Switches (tour) | Exit | RSS at start (chain) |
|---|---|---|---|---|---|
| E2L1 Downtown Hickston | 3 of 3 OK | 3 of 3 | 3 of 5 OK | OK: touch plate (lotag 337) | 578 MB (first level) |
| E2L2 Nut House | 4 of 4 OK | not picked up (no place to walk up from found) | 5 of 6 OK | OK: touch plate (500) | 731 MB |
| E2L3 J.Cluck's! | 1 of 1 OK | not picked up | 4 of 7 OK (one key-locked) | OK: touch plate (533) | 785 MB |
| E2L4 The Ruins | 3 of 3 OK | not picked up | 0 of 1 (key-locked) | OK: Bubba | 822 MB |
| E2L5 Grimley's Mortuary | 2 of 2 OK | not picked up | 3 of 3 OK | OK: sector 991 | 867 MB |
| E2L6 Uranium Mines | 4 of 4 OK | not picked up | 7 of 16 OK (3 key-locked; the rest wall sprites the tour's USE missed) | OK: Bubba | 909 MB |
| E2L7 Beaudry Mansion | 6 of 6 OK | 3 of 3 | 2 of 6 OK (4 NO: sprite switches the tour's USE didn't hit) | OK: sectors, the episode's end | 673 MB (alone) |

("Keys not picked up": the tour's walk to a key failed; a tool limit, not
a game fault. The level names are the game's own.)

Checked once in the episode:

- HUD looks (E2L1, E2L7): all six, numbers right. OK.
- Weapons (E2L1): slots 1-10 as in E1; slot 9 the same (the tour's timing, closed at the end).
- CAMERA (E2L7): level hash and the player the same after. OK.
- Cheat menu rows (E2L1, E2L7): OK.
- Item buttons used (E1L1, give all): whiskey (1) +10 health, its charge
  100 -> 90 -> 80; moonshine (2) runs, its button glows and the gauge
  falls; beer (3) count 6 -> 5; cow pie (4) count 6 -> 5. OK.
- A save loaded from another level: `rrtest` (made at E2L2) loaded while
  in E1L3: E2L2 as saved, the level's hash the same as when loaded from
  the main menu. OK.
- A save loaded from the main menu (the game menu's End Game, yes, then LOAD GAME
  tapped, then the save picked): the game loaded, the menu closed, the
  player walks. OK. (A console `load` typed at the title loads too but
  leaves the main menu up: the console's way, not the player's.)
- Music (an earlier run with sound): redneck02 -> 03 -> 04 at E1L1, E1L2,
  E1L3, redneck05 at E2L1: a new track each level. OK. Not listened to.
- Death and restart (E2L2): OK, as above.

Memory (the special weight):

- 12 quick loads in a row at E2L1: 577 -> 579 MB, then flat. No leak.
- `map E2L1` 12 times in a row: 579 -> 585 MB in the first 4, then flat.
- E2L2, E2L3, E2L1 in turn, 6 rounds (18 level loads): 579 -> 656 MB in
  the first round, then 652-662 MB for the other 17. Bounded.
- So the climb in the chain (578 -> 909 MB over seven levels) is each new
  level's art being cached (on the rig's Mesa the textures sit in the
  process's RAM; on the phone they go to the GPU's memory), and it stops
  once the levels are known. Not a leak. On the phone, a whole episode in
  one session would hold every level's textures: not measured there.

Not checked in episode 2: the same as E1 apart from the five above (the
fighting itself, sounds by ear, swimming, the jetpack, every door by
hand, the overlay's look, anything on the phone).

## Route 66: Suckin' Grits (`-route66`, Dec 29 2026)

Both halves in one run each, through every map's real exit: Hit the Road
-> Carnival of Terror -> Big Bertha's -> Big Billy's Brewery -> Flea
Market -> Slaughterhouse -> Fun Park -> Gassin' Up, and Gassin' Up ->
House of Ill Repute -> Mystery Dino Cave -> Campy Crystal Lake ->
Bigfoot Convention -> Hoover Dam -> Oddity Museum. God mode, give all
at the start of each half. Quick save + quick load on every map OK.

| Map | Secrets (tour) | Keys (tour) | Exit | RSS at start |
|---|---|---|---|---|
| Hit the Road (Start) | none | none | OK: the exit sector | 479 MB |
| Carnival of Terror | 6 of 6 | 3 of 3 | OK: Bubba | 595 MB |
| Big Bertha's (Truckstp) | 2 of 2 | not picked up | OK: touch plate (846), Bubba | 739 MB |
| Big Billy's Brewery | 3 of 3 | not picked up | OK: Bubba | 762 MB |
| Flea Market | 4 of 4 (1 in the chain; 3 more by the fixed tour, see below) | not picked up | OK: Bubba | 809 MB |
| Slaughterhouse | 4 of 4 | not picked up | OK: Bubba | 834 MB |
| Fun Park (Minigolf) | 4 of 4 | not picked up | OK: Bubba (pal 3: `endofgame`, the half's end, then Gassin' Up) | 877 MB |
| Gassin' Up | none | none | OK: the exit sector | (new run) |
| House of Ill Repute (Ranch) | 5 of 5 | 3 of 3 | OK: Bubba | |
| Mystery Dino Cave (Coffin) | 4 of 4 | not picked up | OK: Bubba | |
| Campy Crystal Lake | 4 of 4 | not picked up | OK: the exit sector | |
| Bigfoot Convention | 4 of 4 | not picked up | OK: Bubba | |
| Hoover Dam | 1 of 1 | not picked up | OK: Bubba | |
| Oddity Museum (Alien) | 1 of 1 | not picked up | OK: the queen vixen (pal 34) killed (3000 -> 0): the summary, `endofgame` | |

- Flea Market: three secret sectors are narrow strips; the tour put the
  player down in them and the game pushed him out of their walls before
  it looked. The tour now counts the arrival in the same tic (commit
  11b1fe0); a walking player crosses them. Not proven by walking.
- HUD looks, CAMERA, cheat rows (House of Ill Repute): as in E1/E2, OK.
- Switches: not toured in Route 66 (the tour's count only).
- Not checked: as E1/E2 (fighting, sounds by ear, swimming, the overlay's
  look, the phone).

## Rides Again (`AGAIN/REDNECK.GRP`, Dec 29 2026)

Episode 1: E1L1 Area 69 -> E1L2 Camino del Diablo -> E1L3 El Peso -> E1L4
Jack O' Lope Farm -> E1L5 Wako -> E1L6 El Peso, Again -> E1L7 Refinery ->
E2L1 in one run through every real exit (exit sectors and Bubbas). Every
secret found (20 of 20), quick save + quick load OK on each map.

Episode 2: E2L1 Sunny Shores -> E2L2 Gamblin' Boat -> E2L3 Lummockston ->
E2L4 Disgraceland -> E2L5 Moto Madness -> E2L6 Brothel -> E2L7 Back to
Hickston through every real exit, in three runs (the tour needed teaching
between them, see below); every secret (14 of 14), saves OK. The ending:
E2L7's touch plate brings Bubba, the crowbar ends the game: the summary,
the ending cutscene (the Earth, the UFO), the main menu. OK.

How the exits work (all as the game intends; the tour learnt them):

- E2L2: two switches (lotag 1999, both to be thrown) open a ceiling door
  on a box; the switch inside (hitag 10001: the one-way Rides Again
  switch, `sectors.cpp`) brings Bubba across the boat; smacked, the level
  ends. (The piano's notes are lotag -1 too, but only a tune.)
- E2L3, E2L7: a touch plate brings Bubba (respawn controller hitag 4504).
- E2L4: a touch plate brings Bubba Elvis (4770), sitting small on his
  throne: the crowbar reaches him looking down. The class is spelt
  `RedneckBubbaelvis`, which the tour missed until it ignored case.
- E2L6: the real Bubba, not the four fake ones (pal 105).

Checked once:

- HUD looks (E1L1, E2L1): OK. Cheat menu (E1L1, E2L1): all eight rows
  (Noclip, Full map, Critters off, Cluck, Third-person view, Drug mode,
  Instadrunk, Seasick) on and off, the game's values following. OK.
  CAMERA (E1L1): the level's hash the same before and after each. OK.
- Vehicles: bikes in E1L1, E1L2, E1L7, E2L5, E2L6; boats in E2L1, E2L3,
  E2L6; no map starts on one. Bike (E1L2) and boat (E2L1) with the touch
  controls: USE gets on, the stick drives (speed 114 bike, 59 boat), a
  drag turns, FIRE fires the vehicle's gun (ammo 200 -> 188), USE gets off
  once stopped, on again OK; a quick save made riding loads back riding,
  the throttle working after it. (Speed drops when it runs into things.)
  OK.
- Items at full health (god mode): whiskey, beer and cow pie dimmed and
  inactive (the healing ones, by design); moonshine runs. Redneck's item
  test (E2 above) covers their use.
- Drunkenness: Instadrunk's row sets it and the game follows (above);
  E2L2 sets the sea sickness at the start (seasick 1). The view's sway
  not judged (screenshots only).
- Swimming by the view (`ios_rigwater_duke big`, Rides Again E1L1 and
  Redneck E1L1): looking up (soar 1.0) rises to the water's ceiling (these
  sectors are 56-64 deep), looking down (soar -0.3) sinks 50-95 units, the
  stick moves along. OK, in shallow water only.
- Music (with sound): redneckrides02, 03, 04 ... 09 then round again, a
  new track at each map loaded (upstream's way: the track moves on by one
  per map, it isn't tied to the map). OK.
- Memory: E1L2, E1L3, E1L1 in turn, five rounds (15 loads): 808 -> 912 MB
  in the first round, then 912-922 MB. Bounded, as in Redneck. Rides
  Again holds more (766-808 MB at the start, 1.24 GB after all 14 maps in
  one session on the rig's Mesa).

Not checked in Rides Again: switches toured (only exits), keys beyond the
count, the fighting itself, sounds by ear, the overlay's look, the phone.

## Closed suspects

- Slot 9 (powder keg) after give all: works (slot 9 -> powder keg, again
  -> bowling ball; slot 10 -> teat gun). The tour sent slots 1.2 s apart
  with firing between, faster than the weapon change: the tour's timing.
- E1L7's ending: the boss (above).
- Memory: bounded in Redneck and Rides Again (above); not a leak.

## The lead's four last checks (Dec 29 2026)

Done with other members' commits applied to the working tree only (not
committed here), the rig rebuilt without them afterwards.

1. Rides Again's 14 maps in one session with team/memory's c3b9f94 and
   1392669 (with c6de506, which they need): peak RSS 969 MB (1239 MB
   without them), and from E1L7 on it holds at 929-962 MB: the texture
   budget (256 MB) drops the old level's textures at a precache ("all
   dropped, 1540 -> 0 hardware textures") and stops the precache at it.
2. Noclip into the void (cheat menu Noclip, walked through walls until
   the player is in no sector), Redneck E1L1 and Rides Again E1L1: USE,
   the four item buttons, NEXT WPN, slot 3 and FIRE, CAMERA photo (taken;
   the level's hash the same after), selfie ("Can't take a selfie here",
   nothing else), the cheat rows (Full map, Third-person view on and
   off), quick save and quick load there: no crash, no hang, the run went
   on to its end. OK.
3. The duke member's 2e283d8 (shots at distance 0), the player put on an
   enemy's own x and y every half second (`onto`):
   - Vixen's attack (Route 66's Oddity Museum): before, "VM execution
     aborted: division by zero" (vixenatk.zs:100 -> projectiles.zs:71)
     and the game dropped out of the level; after, 2 runs of 40 times,
     no abort.
   - The ripsaw: the player's own saw didn't reach the division (the
     autoaim doesn't pick a target at distance 0); the cheerleaders'
     saws (Rides Again E2L3) do: before, the abort (ripsaw.zs:103) in 1
     of 2 runs; after, none in 2 runs.
4. Real fights, no god mode, sound on (OpenAL's null device), the alien
   arm gun at Billy Rays, Coots, Hulks, Minions (Redneck) and Bikers,
   Dogs, Billy Rays, Rabbits (Rides Again), 36 bursts each: Redneck E1L1
   18 kills, 5 deaths; E2L1 15 kills, 4 deaths; Rides Again E1L1 12
   kills, 8 deaths; the enemies hurt the player (health down to 0), each
   death restarted the level on USE. The log has no missing sound, no
   abort. The sounds themselves not listened to.
