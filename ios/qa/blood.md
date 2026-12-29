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
| E1M2 Wrong Side of the Tracks | yes | 5/5 (s155 decoupled) | 8/8 | 30/30 | 64/64 | same | E1M3 | 560 / 563 / 577 |
| E1M3 Phantom Express | yes | 9/9 | 6/6 | 49/49 (1 in a closed cupboard: rig fix) | 72/72 | same | E1M3 -> E1M4 | 548 / 570 / 571 |
| E1M4 Dark Carnival | yes | 8/8 (2 locked till scripted) | 12/12 (2 found by walking in, not a direct sender) | 65/65 (crystal ball in a closed cupboard) | 107/109 (2 gargoyle statues, as designed) | same | E1M5 | 577 / 597 / 610 |
| E1M5 Hallowed Grounds | yes | 6/6 | 9/9 | 54/54 | 106/111 (5 statues) | same | E1M6 | 581 / 603 / 628 |
| E1M6 The Great Temple | yes | 8/8 | 6/6 | 112/113 (death mask in sect 507: closed cupboard, before the rig fix) | 206/210 (statues) | same | E1M7 | 587 / 630 / 655 |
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

Not checked on E1: sounds and Caleb's lines; fighting and the monsters'
AI by play; guns akimbo firing (row on only); swimming by the view and the
diving suit; the crystal ball's effect; selfie / burst / freeze / cinema
camera modes; a save loaded from another level and from the main menu;
the secret exit E1M4 -> E1M8 by its own object; touch feel; the phone's
Vulkan path; iOS memory limits.
