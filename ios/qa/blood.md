# Blood QA (Linux rig)

The rig: the desktop build with the iOS touch core and the phone's OpenGL ES
path (Mesa llvmpipe under Xvfb, 2000x921, `TOUCHRIG_SCREEN="956 440 62 21"`),
`-nosound`. In `raze.ini`: `vid_preferbackend=2`, `gl_es=true` (else the rig
draws black with millions of GL errors). Console output goes to
`$HOME/.config/raze/raze.log`.

Data: One Unit Whole Blood (GOG): E1-E4, Post Mortem (E6), BloodBath maps;
Cryptic Passage (CP01-CP09, CPSL, CPBB01-04, `CRYPTIC.INI`) is in the same
data. blood-extras.zip holds the cutscene movies (cs1-cs6.smk + wav). No
Death Wish.

## How each level is checked (automated pass, `ios_rig*_blood` commands)

1. Loaded with `-map`; start screenshot; memory (`ios_rigrss`); stats
   (`ios_rigstat_blood`); the exit objects (`ios_rigexits_blood`).
2. God on; `ios_rigsweep_blood all`:
   - doors: every sector door / lift that opens on a push, pushed by the
     player, watched for a move (locked ones wait for the level's script,
     decoupled ones only send their channel: counted as working);
   - secrets: every object sending "secret found", triggered as the player
     (entered / pushed); the count checked against the level's total;
   - items: the player put on every item, weapon, ammo, armour, key in turn,
     emptied first; anything not picked up listed.
3. `give all`, save (`save rigq_<map>`), kill every monster
   (`ios_rigkill_blood`), load the save, compare stats and memory, kill all
   again (kills against the level's total).
4. The level's own exit object pushed as the player (`ios_rigexit_blood`),
   the stats screen, a tap to continue (as on the phone), the next level's
   start with what the player carries.

Not done by the pass: walking the level's real route, fighting (monsters
were killed by command, so their AI and attacks were only seen in passing),
sounds (-nosound), scripted events other than doors/secrets/exits, switches
that aren't door sectors, the order of keys and locks.

## Episode 1: The Way of All Flesh (sha 646773c + rig commands)

| Level | Loaded | Doors | Secrets | Items | Kills after kill-all | Save/load | Exit -> | RSS start / after load / next level |
|---|---|---|---|---|---|---|---|---|
| E1M1 Cradle to Grave | yes | 3/3 | 11/11 | 20/20 | 18/18 | same pos/stats | E1M2, kit carried | 543 / 555 / 589 MB |
| E1M2 Wrong Side of the Tracks | yes | 5/5 | 8/8 | 30/30 | 64/64 | same | E1M3 | 560 / 563 / 577 |
| E1M3 Phantom Express | yes | 9/9 | 6/6 | 49/49 (beast vision in a closed cupboard: needed the rig's fix) | 72/72 | same | E1M3 -> E1M4 | 548 / 570 / 571 |
| E1M4 Dark Carnival | yes | 8/8 (2 locked till the level's script opens them) | 12/12 (2 found by walking in, not a direct sender) | 64/65 (the crystal ball: single player can't pick it up, as the original's code) | 107/109 (2 gargoyle statues, as designed) | same | E1M5 | 577 / 597 / 610 |
| E1M5 Hallowed Grounds | yes | 6/6 | 9/9 | 54/54 | 106/111 (5 statues) | same | E1M6 | 581 / 603 / 628 |
| E1M6 The Great Temple | yes | 8/8 | 6/6 | 112/113 (the death mask: picked up when the player is put there alone; a timing miss of the sweep) | 206/210 (statues) | same | E1M7 | 587 / 630 / 655 |
| E1M7 Altar of Stone (boss) | yes | 0 | 3/3 | 21/21 | 3/4 (the boss statue) | same | episode end: cutscene plays | 549 / 550 / - |
| E1M8 House of Horrors (secret) | yes | 7/7 | 5/5 | 47/47 | 83/85 (statues) | same | E1M5 (as BLOOD.INI) | 575 / 604 / 630 |

Also on E1 (by touch, as the phone):
- Title: logos skip with a tap, main menu by taps: NEW GAME, the episode,
  the difficulty; the E1 intro movie plays; E1M1 starts. The episode list:
  E1-E4, Post Mortem, User Map (Cryptic Passage is its own game).
- Item buttons (E1M2, `give all`): doctor's bag, crystal ball, beast vision,
  jump boots; the diving suit has no button (used by the game). Doctor's
  bag dimmed at full health; at health 40 a tap healed to 100 (bag 100 ->
  40). Beast vision and jump boots on by a tap, ring draining. Two item
  buttons tapped in the very same frame: only one went on (not realistic
  with two thumbs; noted only).
- Weapon wheel: opened by a hold on NEXT WPN, each of the 12 slices tapped:
  each weapon came into the hand and fired (FIRE held 1.2 s): flare 2,
  shotgun 2, tommy 15, napalm 2, TNT 1 (thrown on release), spray can 92
  (HUD shows /10: 284), tesla 10, life leech 5, voodoo (no target: Caleb
  stabs himself, no ammo used, as the PC game), proximity and remote TNT 1
  each. Screenshots looked right; the HUD's ammo matched each time.
- HUD looks (E1M3, health 20, 200/200/200 armour, all keys): SPLIT, STRIP,
  CLASSIC SPLIT, CLASSIC STRIP, CLASSIC, NONE: numbers match the classic bar
  (health 20 red, armour, keys in both bars). Armour at 0 isn't shown in
  the pills (as designed).
- CHEAT: tray's CHEAT on ("Cheat on"), the menu: Noclip, Full map, Guns
  akimbo, Jump boots, Invisibility, Delirium: each row on, applied in the
  game (`ios_rigcheat`); while the switch gives the jump boots their item
  button is hidden; all rows off at a new level.
- CAMERA tap: a photo saved, the player's position, angle and the tic
  count unchanged.
- SAVE held: "Quick save"; the player moved; LOAD held: "Quick load", back
  at the saved place.
- LEVEL: the list (54 rows), row 4 -> E1M4 loads, what the player carries
  kept, the cheat menu's switches off.
- Death (`ios_rigset_blood die`): red screen, "You killed yourself!"; USE
  then a tap: back at E1M4's start as autosaved (Raze loads the last save).

Sweep notes for every episode: a door counted "working" when it moved, or
was locked (opened later by the level's script), decoupled, or already
moving (set going by a door linked to it). Kills after kill-all fall short
only by gargoyle statues (they wake when the level says so) and bosses that
change form (the two-headed Cerberus becomes one-headed).

## Episode 2: Even Death May Die (sha 80100e9)

| Level | Doors | Secrets | Items | Kills after kill-all | Save/load | Exit -> | RSS start / after load / next |
|---|---|---|---|---|---|---|---|
| E2M1 Shipwrecked | 0 | 5/5 | 38/39 (crystal ball: single player) | 49/49 | same | E2M2 | 568 / 585 / 594 |
| E2M2 The Lumber Mill | 5/5 | 2/2 | 32/32 | 53/53 | same | E2M3 | 545 / 550 / 568 |
| E2M3 Rest for the Wicked | 7/7 | 5/5 | 50/50 | 64/64 | same | E2M4 | 553 / 571 / 626 |
| E2M4 The Overlooked Hotel | 34/34 | 19 found of 17 (19 objects send "secret found": map data, the game counts each sender) | 102/103 (type 136, not an item the game knows) | 130/136 (6 statues) | same | E2M5 | 602 / 614 / 657 |
| E2M5 The Haunting | 21/21 | 8/8 | 120/120 | 113/113 | same | E2M6 | 623 / 650 / 661 |
| E2M6 The Cold Rush | 8/8 | 5/5 | 68/68 | 53/53 | same | E2M7 | 543 / 558 / 606 |
| E2M7 Bowels of the Earth | 3/3 | 2/2 | 73/73 | 106/107 (statue) | same | E2M8 | 577 / 590 / 592 |
| E2M8 The Lair of Shial (boss) | 0 | 0 | 6/6 | 3/3 | same | episode end: cutscene plays | 490 / 494 / - |
| E2M9 Thin Ice (secret) | 1/1 | 2/2 | 60/60 | 70/71 (statue) | same | E2M5 (as BLOOD.INI) | 546 / 576 / 658 |

## Episode 3: Farewell to Arms (sha 80100e9)

| Level | Doors | Secrets | Items | Kills after kill-all | Save/load | Exit -> | RSS start / after load / next |
|---|---|---|---|---|---|---|---|
| E3M1 Ghost Town | 12/12 | 10 found of 9 (map data, as E2M4) | 64/64 | 50/50 | same | E3M2 | 564 / 569 / 610 |
| E3M2 The Siege | 8/8 | 3/3 | 59/59 | 86/86 | same | E3M3 | 578 / 592 / 612 |
| E3M3 Raw Sewage | 9/9 | 5/5 | 55/55 | 61/61 | same | E3M4 | 554 / 559 / 591 |
| E3M4 The Sick Ward | 14/14 | 5/5 | 43/43 | 58/61 (statues) | same | E3M5 | 568 / 571 / 589 |
| E3M5 Spare Parts | 11/11 | 4/4 | 64/64 | 56/57 (statue) | same | E3M6 | 546 / 563 / 595 |
| E3M6 Monster Bait | 14/14 | 5/5 | 85/85 | 63/63 | same | E3M7 | 559 / 574 / 582 |
| E3M7 The Pit of Cerberus (boss) | 1/1 | 0 | 36/36 | 3/4, then 4/4 (Cerberus: two heads, then one) | same | episode end: cutscene plays | 503 / 507 / - |
| E3M8 Catacombs (secret) | 8/8 | 6/6 | 64/64 | 113/113 | same | E3M5 | 561 / 579 / 595 |

## Episode 4: Dead Reckoning (sha 80100e9)

| Level | Doors | Secrets | Items | Kills after kill-all | Save/load | Exit -> | RSS start / after load / next |
|---|---|---|---|---|---|---|---|
| E4M1 Butchery Loves Company | 5/5 | 5/5 | 32/32 | 29/29 | same | E4M2 | 551 / 555 / 570 |
| E4M2 Breeding Grounds | 9/9 | 3/3 | 62/63 (a life seed in sector 200, not reached: a closed alcove?) | 65/66 (statue) | same | E4M3 | 547 / 574 / 589 |
| E4M3 Charnel House | 4/4 | 2/2 | 52/52 | 69/69 | same | E4M4 | 557 / 640 / 640 |
| E4M4 Crystal Lake | 15/15 | 6/6 | 85/85 | 94/94 | same | E4M5 | 570 / 589 / 599 |
| E4M5 Fire and Brimstone | 7/7 | 5/5 | 59/59 | 49/52 (statues) | same | E4M6 | 553 / 566 / 615 |
| E4M6 The Ganglion Depths | 6/6 | 1/1 | 87/87 | 85/91 (statues) | same | E4M7 | 579 / 591 / 609 |
| E4M7 In the Flesh | 0 | 3/3 | 38/38 | 36/37 (statue) | same | the cutscene to E4M8 | 518 / 528 / - |
| E4M8 The Hall of the Epiphany (Tchernobog) | 1/1 | 1 found of 0 | 29/29 | 4/4 in a clean run | the sweep's run ended the game early (the rig's sweeps on the boss level) | no exit object: with the bosses dead the end movie plays | 528 / - / - |
| E4M9 Mall of the Dead (secret) | 5/5 | 5/5 | 48/48 | 91/94 (statues) | same | E4M5 | 557 / 572 / 595 |

## Episode 6: Post Mortem (sha 181d1c2)

| Level | Doors | Secrets | Items | Kills after kill-all | Save/load | Exit -> | RSS start / after load / next |
|---|---|---|---|---|---|---|---|
| E6M1 | 8/8 | 4/4 | 38/38 | 46/46 | same | E6M2 | 548 / 559 / 580 |
| E6M2 | 2/2 | 2/2 | 52/52 | 60/60 | same | E6M3 | 552 / 571 / 602 |
| E6M3 | 14/14 | 7/7 | 65/65 | 79/80 (statue) | same | E6M4 | 570 / 575 / 603 |
| E6M4 | 19/19 | 5/5 by the end (4 by the sweep) | 90/90 | 99/99 | same | E6M5 | 572 / 591 / 601 |
| E6M5 | 15/15 | 5/5 | 68/68 | 109/109 | same | E6M6 | 570 / 602 / 620 |
| E6M6 | 25/25 | 10/10 | 98/99 (the crystal ball: single player can't pick it up, the original rule) | 112/113 (statue) | same | E6M7 (INI: EndingB 9) | 588 / 623 / 632 |
| E6M7 | 9/9 | 3/3 | 108/108 | 178/181 (statues) | same | E6M8 | 592 / 611 / 626 |
| E6M8 Beauty and the Beast | 0 | 0 | 106/106 | 10/13: the three cultists that turn into beasts when killed (one kill pass) | same | the episode's end, then the credits | 514 / 525 / - |
| E6M9 (secret) | 9/9 | 5/5 | 77/77 | 68/69 (statue) | same | E6M7 | 556 / 569 / 607 |

## Cryptic Passage (started with -cryptic; sha c695bb6)

| Level | Doors | Secrets | Items | Kills after kill-all | Save/load | Exit -> | RSS start / after load / next |
|---|---|---|---|---|---|---|---|
| CP01 Boat Docks | 2/2 | 5/5 | 137/137 | 73/73 | same | CP02 | 608 / 626 / 648 |
| CP02 Old Opera House | 15/15 | 3/4: the map has only 3 secret senders (map data) | 65/65 | 94/94 | same | CP03 | 592 / 613 / 646 |
| CP03 | 5/5 | 4 found of 3 | 53/53 | 30/32 (statues) | same | CP04 | 580 / 585 / 620 |
| CP04 | 3/3 | 10 found of 6 | 97/97 | 86/86 | same | CP05 | 604 / 613 / 620 |
| CP05 | 5/5 | 4 found of 1 | 92/95 (suspect rig: items in low sectors 237-241 and 392 by a closed one; other items missed on a second run, so the sweep's timing, not reproduced as a game fault) | 41/41 | same | CP06 | 573 / 592 / 653 |
| CP06 | 15/15 | 7 found of 6 | 106/106 | 112/112 | same | CP07 | 631 / 634 / 643 |
| CP07 | 7/7 | 3/3 | 67/67 | 52/52 | same | CP08 | 566 / 578 / 602 |
| CP08 | 0 | 0/2: the map has no secret senders (map data) | 53/53 | 58/58 | same | CP09 | 577 / 609 / 711 |
| CP09 (Cerberus) | 16/16 | 7 found of 5 | 175/176 (the death mask, as E1M6's: the sweep's timing) | 140/145 (Cerberus' second form after one kill pass; statues) | same | the ending text and stats | 675 / 701 / - |
| CPSL (secret) | 5/5 | 0 | 57/57 | 18/18 | same | CP07 | 546 / 563 / 593 |

"N found of M" with N > M: the maps send the same secret from more than
one place (the game counts each sender), as in E2M4 and E3M1.

Also checked, E2-E6, CP and generally:
- A save made in E1M2 loaded from E1M5 (console `load`): back in E1M2 with
  what was carried. A save loaded from the main menu by taps (LOAD GAME, a
  tap on the save): loads.
- Load Game's save pictures were noise on OpenGL ES: fixed (sha 1475055,
  see the commit). The Vulkan path (the phone's default), tried in the rig
  with lavapipe: the game, the classic bar, a CAMERA photo and the save
  picture all right.
- Sound (OpenAL to a file, not -nosound): sounds start (ambient, doors,
  thunder), the output isn't silent; all ten of Caleb's cheat lines
  (734-741, 3038, 3049) are found and play.
- Swimming by the view (E1M4's water, ios_rigwater_blood): looking up 30-45
  degrees with the stick forward rises to the surface and out into the air
  (then sinks back, as JUMP does); looking down sinks to the bottom; level
  swims level. JUMP still swims up.
- Every episode's end: the end cutscene plays (E1M7, E2M8, E3M7, E4M8;
  E6M8 ends in the credits).

Checked after E1's first pass (see above): Caleb's lines and sounds;
swimming by the view; a save loaded from another level and from the main
menu; the Vulkan path (lavapipe); the selfie, burst, freeze and cinema
camera modes (E1M1: the level's state the same before and after).

Not checked anywhere: fighting and the monsters' AI by real play (the
rig kills with damage, it doesn't fight); guns akimbo firing for long
(the row turns on, the tommy picks; the ammo count wasn't followed); the
crystal ball's effect (single player can't pick it up); the diving suit
used by hand; the secret exits by their own objects other than E1M4's
(E1M4 -> E1M8 by its dial lock 3/1/5 and the 8 s timer: worked, the kit
carried); Cryptic BloodBath (multiplayer maps); touch feel; Metal / MoltenVK; iOS
memory limits.

## Round 3: real fights, the void, akimbo, the diving suit, secret exits, Vulkan (sha after c23295a)

Real fights (no god mode; the touch FIRE button and the weapon wheel; the
rig only turns the view to the nearest monster it can see and puts the
player near one; sound on through OpenAL to a file), on E1M1 and every
boss level:
- E1M1: shotgun, tommy and flare kills; cultists shoot back (100 -> 28);
  the napalm launcher fired at a monster 30 units away killed the player
  by its own splash (the game's rule); USE after death restarts the level.
- E1M7 (Cheogh): the stone gargoyle killed the player again and again; it
  was never brought down (the rig stands still). Every restart worked.
- E2M8 (spider mother): hurt 100 -> 43, she kept spawning spiders, and a
  later run killed her: the episode's end cutscene played.
- E3M7: Cerberus stayed asleep (he wakes on the map's trigger; the rig
  doesn't walk there); fought in E4M8 instead.
- E4M8: Cerberus brought down by real shots (two heads -> one head ->
  dead); Tchernobog attacked and killed the player; the restart worked.
- E6M8: cultists killed in the fight turn into beasts (249 -> 251), which
  kill the player.
- CP09: cultists and bats fought, the player killed and restarted.
- Sounds in the fights: Caleb's lines (PLAY1106, 1108, 1118, 1119), his
  death cry, every weapon, cultists firing, the spider's call, Cerberus'
  call and death; no missing-sound messages.

- Noclip into the void (the cheat menu's Noclip, walked through the walls
  out of the map): USE, the item buttons, NEXT / PREV WPN, FIRE, a CAMERA
  photo, a selfie ("Can't take a selfie here"), every cheat row, quick
  save and quick load: no crash, no hang.
- Guns akimbo over a fight (the power-up as its item gives it, not the
  cheat, which keeps the ammo full): two guns drawn for the shotgun,
  tommy, flare and tesla, the akimbo timer at the top left, the ammo pill
  following the shots (shells 100 -> 88, bullets 500 -> 402, tesla 250 ->
  177, napalm 100 -> 86).
- The diving suit: on by itself under water, its charge 100 -> 0 in 30 s,
  no harm; without it the player drowns from about 15 s (100 -> 76).
- Every secret exit by its own object, with the touch USE button looking
  at the switch: E1M4 -> E1M8 (the dial lock 3/1/5), E2M4 -> E2M9 (walked
  into its sector), E3M4 -> E3M8, E4M4 -> E4M9, E6M6 -> E6M9, CP06 -> CPSL.
- Every boss level on Vulkan (lavapipe): drawn right (fire, explosions,
  the classic bar), no Vulkan errors; E1M7's grey sky is the same on
  OpenGL ES. Memory on Vulkan: 580-670 MB, CP09 816 MB (the most seen).

Not proven: Cheogh and Tchernobog killed by real shots; E3M7's Cerberus
woken; fights by a person's hands (aiming, dodging); touch feel; Metal.
