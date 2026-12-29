# PowerSlave / Exhumed: QA pass on the Linux rig

Data: the GOG PowerSlave (DOS) STUFF.DAT. Rig: the desktop build with the
phone's OpenGL ES renderer (Mesa, Xvfb 2000x921, the iPhone's 956 x 440 pt
screen), -nosound. Branch team/powerslave.

About the game: the PC game has 20 single-player levels (LEV1-LEV20), the
training level (LEV0) and 12 multiplayer levels (LEV21-LEV32). Its travel
map between levels only shows the way; there is no going back and no
abilities (sandals, mask, feather, anklets, scepter: those are the console
versions'), so there is nothing of that to check. Keys are per level (the
four key bits, cleared at each level, as on the PC). Each level ends at the
golden sarcophagus (pickup 960), Abu Simbel and Qubbet el Hawa at Ramses'
head (a floor sector, flag 0x8000); LEV20 by its own finale.

Rig helpers (ios_exhumed.cpp, not in the app): ios_rigstate_exhumed,
ios_riglist_exhumed, ios_riggo_exhumed <stat> [n] (960 the exit, 945-948
keys), ios_rigexit_exhumed [go n], ios_rigsect_exhumed <hex flag> [go n],
ios_rigmummy_exhumed. Rig setup: raze.ini gl_es=true, vid_preferbackend=2,
and LD_PRELOAD=libGLESv2.so.2 (the binary isn't linked to it: without it
the screen is black and the log fills with GL errors).

"Warped" = the player put on the exit by the rig (the exit's own pickup
then runs: the level ends as in play); it shows the exit and the level
change work, not that the level can be walked to its end.

## Episode 1: LEV0 - LEV10 (sha see the report)

Every level below: loads (-map) and is reached from the previous one by its
real exit in one run carrying weapons and ammo (LEV1 -> LEV11 chain, travel
map shown between); state and memory logged at each start.

| Level | Checked | Result | Not checked |
|---|---|---|---|
| LEV0 Training | loads; exit = sarcophagus present | ok | walked; its exit to the menu |
| LEV1 Abu Simbel | loads, menu New Game; give weapons/ammo/items; weapon NEXT taps; FIRE (magnum 300 -> 296); scarab item (mana 1000 -> 0, glows, dims); heart dimmed at full health (tap does nothing); all six HUD looks (numbers match: health 100, mana, ammo 296, keys); CHEAT from the tray (god, give all), cheat menu: Noclip, Full map, Lights on (game agrees), quick save, quick load (Noclip, Full map ON again from the save, Lights off: as designed); item and CHEAT pictures; Ramses' exit: head, speech, LEV2 | ok after FIX 1 (a tap could not end Ramses' speech) | walking it; enemies' AI by eye; secrets (the game counts none); sounds |
| LEV2 Dendur | from LEV1's exit; weapon wheel (slide NEXT WPN, pick: flamethrower 3); under water: swimming by the view (look down 39 deg: soar -1, sinks; Z 465 -> 552); mummy (SetNewWeapon mummified: soar 0, weapon 7, wheel can't pick); drowning; death x3 + USE restart (lives 3 -> 2 -> 1 -> 0), game-over scene; exit (sarcophagus) | ok after FIX 2 (crash: rats eating the corpse) | walked; looking up rises (only down tried); the mummy's spell from a real mummy |
| LEV3 Kalabsh | from LEV2; CAMERA photo, burst (state unchanged), selfie (off in PowerSlave: no poses), Action Freeze and the cinematic burst (level hash same before and after); LEVEL panel (row 4 -> LEV4); quick save, map LEV4, quick load (back in LEV3 with weapons, keys, items, mana); Load Game from the title menu; save pictures | ok after FIX 3 (freeze/cinema refused) and FIX 4 (save pictures noise on OpenGL ES) | walked; the CAMERA's touch gestures for hold/slides on the rig |
| LEV4 El Subua | from LEV3 (and LEVEL); exit | ok | walked, AI, items |
| LEV5 El Derr | from LEV4 (its intro cutscene plays); exit; memory test (repeated loads) | ok | walked, AI, items |
| LEV6 Abu Ghurab | from LEV5; exit; LEV6 <-> LEV7 x8 memory | ok | walked, AI, items |
| LEV7 Philae | from LEV6; exit | ok | walked, AI, items |
| LEV8 El Kab | from LEV7; exit; its autosave loaded from the title menu | ok | walked, AI, items |
| LEV9 Aswan | from LEV8; exit | ok | walked, AI, items |
| LEV10 Set Boss | from LEV9; the sarcophagus ends it; outro (After10) and LEV11's intro play, LEV11 starts | ok | the Set fight itself |

Memory (rig RSS, software GL, so only the growth means anything): level
starts along the chain LEV1 -> LEV11: 492, 499, 508, 512, 537, 542, 547,
547, 550, 553, 551 MB. Same level re-entered (LEV6 <-> LEV7, 16 changes):
514, then 552 at the second, then +70 kB a change (552.1 -> 553.0). Quick
load x6 in one level: flat at 519.6 MB, actor count flat (523-526). No leak
seen; caches fill once.

## Fixes

1. A tap ends Ramses' speech (touch controls hidden while he talks).
2. No crash when a rat eats (upstream's code).
3. Action Freeze and the cinematic burst work in PowerSlave.
4. OpenGL ES: save pictures no longer noise (shared renderer).

## Not checked (episode 1)

Sounds and music (-nosound), the Vulkan renderer (phone only), touch feel,
the iOS memory limit, walking each level to its end by hand, every door,
switch, lift and key by hand, enemy AI by eye, the snake cam and the
cheat's snake-cam row in use, LAN.
