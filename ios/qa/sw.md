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
| 3 $shrine Master Leep's Temple | reached by $dozer's exit; 8/8 secrets; exit sector 393 -> $woods; quick save/load (also 45 in a row for memory) | OK; the exit switch sprite 527 (hitag 4) is at z 4 over a floor at 3532: no floor in reach found by the rig, not used | walking; the switch exit; AI; sounds |
| 4 $woods Dark Woods of the Serpent | loaded; 5/5 secrets; the Serpent (health 3800) killed with the sticky bombs (cheat): its ending cutscene, then the summary (the episode's end) | OK | the exit switch sprite 1354 (hitag 1): USE did nothing on the rig (behind the boss?); walking; AI; sounds |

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

## Suspects (not reproduced)

- HUD: in one run STRIP showed SPLIT's two pills and CLASSIC showed no
  bar; four reruns (with and without the rig's settings file, under CPU
  load) were all right. Probably the rig's screenshot timing.
- CAMERA cinematic burst: in 2 of 4 runs one or two transient effect
  sprites (statnum 6, STAT_SKIP4) had a different `hitag` (32 -> 34)
  after it than before; selfie and freeze always left the level
  identical.
