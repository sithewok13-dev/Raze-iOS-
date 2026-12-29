// Added: the iOS touch controls' part for Blood (ios/IOSGame.h): the
// player's weapons for the weapon wheel, a pick from it, the item buttons, the cheat's
// noclip and its ammo kept full.

// (as the rest of Blood is built: games/blood/all.cpp)
#ifndef NOONE_EXTENSIONS
#define NOONE_EXTENSIONS
#endif

#include "ns.h"
#include "build.h"
#include "blood.h"
#include "bloodactor.h"
#include "gameinput.h"
#include "qav.h"
#include "automap.h"
#include "messages.h"
#include "../../../../ios/IOSGame.h"
extern int gametic;

#ifndef RAZE_IOS
extern int gametic; // Added: the rig's LAN tests
#ifdef RAZE_GLES_RIG
extern void (*iosRigTicHook)();
#endif
#endif

BEGIN_BLD_NS

// A weapon's ammo type (weapon.cpp's weaponModes: the flare gun's is 1 up
// to the remote TNT's 11), -1 for the pitchfork
static int AmmoType(int w)
{
	return (w >= kWeapFlareGun && w <= kWeapRemote) ? w - 1 : -1;
}

static void Weapons(IOSTouchWeapons* pw)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act) return;
	pw->bValid = 1;
	pw->bCanSelect = act->xspr.health > 0 && pPlayer->curWeapon != kWeapBeast;
	pw->iMap = IOSTOUCH_WHEEL_BLOOD;
	pw->iWanted = pPlayer->nextWeapon ? pPlayer->nextWeapon : pPlayer->curWeapon;
	for (int w = 0; w < IOSTOUCH_WPN_MAX && w < kWeapMax; w++)
	{
		pw->aiAmmo[w] = pw->aiMaxAmmo[w] = -1;
		if (w < kWeapPitchFork || w > kWeapRemote || !pPlayer->hasWeapon[w]) continue;
		pw->ulOwned |= 1u << w;
		const int t = AmmoType(w);
		if (t < 0)
		{
			pw->ulReady |= 1u << w;
			continue;
		}
		// (the spray can's counts in tenths, as the HUD shows it)
		const int div = (t == 6) ? 10 : 1;
		pw->aiAmmo[w] = pPlayer->ammoCount[t] / div;
		pw->aiMaxAmmo[w] = gAmmoInfo[t].max / div;
		if (pPlayer->ammoCount[t] > 0) pw->ulReady |= 1u << w;
	}
}

// A TNT pick from the proximity or remote TNT in hand: Blood's TNT slot steps
// through the three kinds from the one in hand (weapon.cpp), so it is pressed
// again (PickTick) until the TNT bundle is in hand
static int pending = -1, pendingFrames = 0, pendingWait = 0;

static void Pick(int w)
{
	pending = -1;
	// Blood's weapon slots are its weapon numbers
	if (w < kWeapPitchFork || w > kWeapRemote) return;
	gameInput.SendWeapon(w);
	if (w == kWeapDynamite)
	{
		pending = w;
		pendingFrames = 0;
		pendingWait = 20;
	}
}

#ifndef RAZE_IOS
static void RigSweepTick();
static void RigAimTick();
#endif
static void PickTick()
{
#ifndef RAZE_IOS
	RigAimTick(); RigSweepTick();
#endif
	if (pending < 0) return;
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor() || ++pendingFrames > 240 || pPlayer->curWeapon == pending)
	{
		pending = -1;
		return;
	}
	if (pendingWait > 0)
	{
		pendingWait--;
		return;
	}
	// another kind of TNT came up, and nothing else is on its way: the slot again
	if ((pPlayer->curWeapon == kWeapProximity || pPlayer->curWeapon == kWeapRemote) && pPlayer->newWeapon == kWeapNone && pPlayer->nextWeapon == kWeapNone)
	{
		gameInput.SendWeapon(kWeapDynamite);
		pendingWait = 20;
	}
}

static void Reset()
{
	pending = -1;
}

static bool Alive()
{
	auto pPlayer = getPlayer(myconnectindex);
	return pPlayer && pPlayer->GetActor() && pPlayer->GetActor()->xspr.health > 0;
}

static bool GodOn()
{
	auto pPlayer = getPlayer(myconnectindex);
	return pPlayer && pPlayer->godMode;
}

static void State(IOSTouchHud* pHud)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor()) return;
	pHud->iSecondary = IOSTOUCH_SEC_ALTFIRE;
}

// (an item button: its useitem number, a charge (0..1) or a count, on, dimmed)
static void AddItem(IOSTouchItems* pi, int iUse, int iKind, double fCharge, int iCount, bool bOn, bool bDim)
{
	if (pi->ctItems >= IOSTOUCH_ITEM_MAX) return;
	IOSTouchItem& it = pi->aItems[pi->ctItems++];
	it.iUse = iUse;
	it.iKind = iKind;
	it.fCharge = (float)clamp(fCharge, 0.0, 1.0);
	it.iCount = iCount;
	it.bOn = bOn;
	it.bDim = bDim;
}

// The item buttons: the doctor's bag (dimmed at full health), the crystal
// ball, beast vision and the jump boots (switched on and off), each its
// charge; the diving suit works by itself: no button. While the cheat
// menu's Jump boots switch gives them, the boots have none (a tap would
// only switch them off until the switch put them back on)
static bool bootsBySwitch = false; // (set by CheatSwitch, below)
static void Items(IOSTouchItems* pi)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor()) return;
	const bool full = (pPlayer->GetActor()->xspr.health >> 4) >= 100;
	static const int packOf[] = { 0, 2, 3, 4 }; // (useitem 1..4)
	for (int k = 0; k < 4; k++)
	{
		const auto& slot = pPlayer->packSlots[packOf[k]];
		if (slot.curAmount <= 0 || (k == 3 && bootsBySwitch)) continue;
		AddItem(pi, k + 1, IOSTOUCH_ITEM_CHARGE, slot.curAmount / 100.0, 0, k > 0 && slot.isActive, k == 0 && full);
	}
}

// ...their pictures: the world pickups (the doctor's bag, crystal ball,
// beast vision and jump boots: tiles 519, 760, 839, 827, the same art as
// the status bar's pack icons), made into larger, cleaner pictures
static bool ItemPictures()
{
	return true;
}

static const char* const* ItemIcon(int iUse)
{
	static const char* const icons[][4] = { { "#519", "Pack2Icon1", "PackIcon1" }, { "#760", "Pack2Icon3", "PackIcon3" },
	                                        { "#839", "Pack2Icon4", "PackIcon4" }, { "#827", "Pack2Icon5", "PackIcon5" } };
	return (iUse >= 1 && iUse <= 4) ? icons[iUse - 1] : nullptr;
}

static void FillAmmo()
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor() || pPlayer->GetActor()->xspr.health <= 0) return;
	for (int w = kWeapFlareGun; w <= kWeapRemote; w++)
	{
		const int t = AmmoType(w);
		if (pPlayer->hasWeapon[w] && t >= 0 && pPlayer->ammoCount[t] < gAmmoInfo[t].max) pPlayer->ammoCount[t] = gAmmoInfo[t].max;
	}
}

// The wheel's pictures: each weapon's pickup sprite (the game's own table
// of them; the proximity and remote bombs' from their ammo's), the
// pitchfork's from the HUD
static const char* const* Icon(int w)
{
	static char names[IOSTOUCH_WPN_MAX][16];
	static const char* lists[IOSTOUCH_WPN_MAX][2];
	if (w < 0 || w >= IOSTOUCH_WPN_MAX) return nullptr;
	int pic = -1;
	for (int i = 0; i < kItemWeaponMax - kItemWeaponBase && pic < 0; i++)
		if (gWeaponItemData[i].type == w && gWeaponItemData[i].picno > 0) pic = gWeaponItemData[i].picno;
	for (int i = 0; i < kItemAmmoMax - kItemAmmoBase && pic < 0; i++)
		if (gAmmoItemData[i].weaponType == w && gAmmoItemData[i].picno > 0) pic = gAmmoItemData[i].picno;
	// (the pitchfork: the biggest picture of its HUD's first frame held)
	if (pic < 0 && w == kWeapPitchFork)
	{
		auto qav = getQAV(kQAVFORKIDLE);
		int area = 0;
		for (int t = 0; qav && qav->nFrames > 0 && t < 8; t++)
		{
			auto tex = TexMan.GetGameTexture(qav->frames[0].tiles[t].texid);
			if (!tex || !tex->isValid()) continue;
			const int a = tex->GetTexelWidth() * tex->GetTexelHeight();
			if (a > area)
			{
				area = a;
				pic = legacyTileNum(qav->frames[0].tiles[t].texid);
			}
		}
	}
	if (pic < 0) return nullptr;
	snprintf(names[w], sizeof(names[w]), "#%d", pic);
	lists[w][0] = names[w];
	lists[w][1] = nullptr;
	return lists[w];
}

// CHEAT: the trapped soul (the life leech's ammo: a skull in a blue orb),
// made into the whole button with a blood-red glow (IOSIconLook.cpp); else
// the skull key, the same way
static const char* const* CheatIcon()
{
	static const char* const list[] = { "KeyIcon1", nullptr };
	return list;
}

static const char* const* CheatSign()
{
	static const char* const list[] = { "#820", nullptr };
	return list;
}

static const IOSIconSignStyle* CheatSignStyle()
{
	static const IOSIconSignStyle soul = { false, 1.0f, 0.0f, 0.0f, 0.0f, { 220, 30, 20 }, { 60, 8, 8 } };
	return &soul;
}

// Caleb's line as the cheat comes on: one of those he has for blowing
// something to pieces (the game's own list, gPlayerGibThingComments)
static void CheatSound()
{
	static const int lines[] = { 734, 735, 736, 737, 738, 739, 740, 741, 3038, 3049 };
	// channel 2, as the game's own lines for Caleb: replaces only an earlier
	// line (with -1 it would stop every unpositioned sound playing)
	sndStartSample(lines[rand() % countof(lines)], 255, 2, false, CHANF_UI);
}

// Swimming by the view (IOSGame_SoarBy): forward looking up rises, looking
// down sinks
static float Soar(float fForward)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act || act->xspr.health <= 0 || pPlayer->posture != kPostureSwim) return 0.f;
	return IOSGame_SoarBy(fForward, act->spr.Angles.Pitch.Degrees());
}

// The cheat menu's switches (ios/IOSGame.h: CheatRows): noclip, the full
// map, and the power-ups held for as long as their switch is on (guns
// akimbo, the jump boots, invisibility, the delirium shroom): their time
// topped up before it runs out, and off, ended at once. The jump boots are a
// pack item: what the player's own pair had (none, or some charge) is put
// back as the switch goes off, so the switch gives nothing to keep; while
// the switch gives them, their item button isn't shown (Items). Forgotten
// (3: a new level or a loaded save), noclip is turned off (the game keeps
// it across loads); the map and the player's power-ups and boots are the
// level's or the save's.
enum { SW_NOCLIP, SW_MAP, SW_AKIMBO, SW_BOOTS, SW_INVIS, SW_DELIRIUM, SW_COUNT };
static const IOSTouchCheatRow bloodRows[SW_COUNT] = {
	{ "Noclip", "Walk through walls" },
	{ "Full map", "The map shows every area" },
	{ "Guns akimbo", "A gun in each hand" },
	{ "Jump boots", "Jump much higher" },
	{ "Invisibility", "Cultists can't see you well" },
	{ "Delirium", "The delirium shroom's trip" },
};
static const int switchPowers[SW_COUNT] = { -1, -1, kPwUpTwoGuns, kPwUpJumpBoots, kPwUpShadowCloak, kPwUpDeliriumShroom };
static int bootsTime = 0, bootsAmount = 0; // (the player's own jump boots before the switch)

static int CheatRows(const IOSTouchCheatRow** ppRows)
{
	*ppRows = bloodRows;
	return SW_COUNT;
}

static bool CheatSwitchOn(int i)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor()) return false;
	if (i == SW_NOCLIP) return gNoClip;
	if (i == SW_MAP) return gFullMap;
	if (i < 0 || i >= SW_COUNT) return false;
	return powerupCheck(pPlayer, switchPowers[i]) > 0;
}

static void CheatSwitch(int i, int how)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor() || i < 0 || i >= SW_COUNT) return;
	if (how == 4) how = 3; // (a level finished or left: as forgotten here)
	if (how == 3)
	{
		if (i == SW_NOCLIP) gNoClip = false;
		if (i == SW_BOOTS) bootsBySwitch = false;
		return;
	}
	if (i == SW_NOCLIP)
	{
		gNoClip = how != 0;
		if (how) bPlayerCheated = true;
		return;
	}
	if (i == SW_MAP)
	{
		gFullMap = how != 0;
		return;
	}
	const int n = switchPowers[i];
	const int full = gPowerUpInfo[n].bonusTime;
	const int nPack = powerupToPackItem(n);
	if (how == 1)
	{
		if (nPack >= 0)
		{
			bootsTime = pPlayer->pwUpTime[n];
			bootsAmount = pPlayer->packSlots[nPack].curAmount;
			pPlayer->pwUpTime[n] = full;
			bootsBySwitch = true;
		}
		powerupActivate(pPlayer, n);
	}
	else if (how == 2)
	{
		if (pPlayer->pwUpTime[n] < full / 2) pPlayer->pwUpTime[n] = full;
	}
	else
	{
		// (only what is on: ending it twice would undo more than it did)
		if (powerupCheck(pPlayer, n) > 0)
		{
			pPlayer->pwUpTime[n] = 0;
			powerupDeactivate(pPlayer, n);
		}
		if (nPack >= 0)
		{
			bootsBySwitch = false;
			pPlayer->pwUpTime[n] = bootsTime;
			pPlayer->packSlots[nPack].curAmount = bootsAmount;
			if (pPlayer->packItemId == nPack && bootsAmount <= 0) pPlayer->packItemId = 0;
		}
	}
}

#ifndef RAZE_IOS
// The rig's level check (QA): where the player is, what they carry, the
// level's kills and secrets and the monsters still about
CCMD(ios_rigstat_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act) return;
	FString w, a;
	for (int i = 1; i < kWeapMax; i++) if (pPlayer->hasWeapon[i]) w.AppendFormat(" %d", i);
	for (int i = 0; i < 12; i++) a.AppendFormat(" %d", pPlayer->ammoCount[i]);
	int dudes = 0, alive = 0;
	TMap<int, int> types;
	BloodSpriteIterator it;
	while (auto actor = it.Next())
	{
		if (!actor->IsDudeActor() || actor->IsPlayerActor() || !actor->hasX()) continue;
		dudes++;
		if (actor->xspr.health > 0 && actor->spr.statnum == kStatDude) { alive++; auto c = types.CheckKey(actor->GetType()); if (c) (*c)++; else types.Insert(actor->GetType(), 1); }
	}
	FString t;
	decltype(types)::Iterator ti(types);
	decltype(types)::Pair* pair;
	while (ti.NextPair(pair)) t.AppendFormat(" %d:%d", pair->Key, pair->Value);
	Printf("rigstat level %s health %d armor %d %d %d weapon %d has%s ammo%s kills %d/%d secrets %d/%d dudes %d alive %d types%s sect %d%s pos %.1f %.1f %.1f keys %d%d%d%d%d%d\n",
		currentLevel ? currentLevel->labelName.GetChars() : "-", act->xspr.health >> 4, pPlayer->armor[0] >> 4, pPlayer->armor[1] >> 4, pPlayer->armor[2] >> 4,
		pPlayer->curWeapon, w.GetChars(), a.GetChars(), Level.kills.got, Level.kills.max, Level.secrets.got, Level.secrets.max, dudes, alive, t.GetChars(),
		act->sector() ? sectindex(act->sector()) : -1, act->sector() && !inside(act->spr.pos.X, act->spr.pos.Y, act->sector()) ? " VOID" : "", act->spr.pos.X, act->spr.pos.Y, act->spr.pos.Z,
		pPlayer->hasKey[1], pPlayer->hasKey[2], pPlayer->hasKey[3], pPlayer->hasKey[4], pPlayer->hasKey[5], pPlayer->hasKey[6]);
}

// What ends the level: every object sending to the exit channels (4 normal,
// 5 secret), and the ones sending to what they receive on (one step back)
// Lists the exits' objects, then who sends to them (their rx channel's
// senders, three steps back), so an exit worked by a switch is found
static void RigListTx(int chan, int depth)
{
	if (chan <= 0 || depth > 3) return;
	const char* ind = depth == 0 ? "" : depth == 1 ? "  <- " : depth == 2 ? "    <- " : "      <- ";
	TArray<int> next;
	for (auto& sect : sector) if (sect.hasX() && sect.xs().txID == chan)
	{
		Printf("%srigexit ch %d s %d at %.1f %.1f floor %.1f rx %d cmd %d\n", ind, chan, sectindex(&sect), sect.walls[0].pos.X, sect.walls[0].pos.Y, sect.floorz, sect.xs().rxID, sect.xs().command);
		next.Push(sect.xs().rxID);
	}
	for (auto& wal : wall) if (wal.hasX() && wal.xw().txID == chan)
	{
		auto c = wal.center();
		Printf("%srigexit ch %d w %d at %.1f %.1f sect %d rx %d cmd %d push %d\n", ind, chan, wallindex(&wal), c.X, c.Y, sectindex(wal.sectorp()), wal.xw().rxID, wal.xw().command, wal.xw().triggerPush);
		next.Push(wal.xw().rxID);
	}
	BloodSpriteIterator it;
	while (auto actor = it.Next()) if (actor->hasX() && actor->xspr.txID == chan)
	{
		Printf("%srigexit ch %d p %d type %d at %.1f %.1f %.1f sect %d rx %d cmd %d push %d data %d %d %d state %d on %d off %d vec %d lock %d wait %d\n", ind, chan, actor->GetIndex(), actor->GetType(), actor->spr.pos.X, actor->spr.pos.Y, actor->spr.pos.Z,
			actor->sector() ? sectindex(actor->sector()) : -1, actor->xspr.rxID, actor->xspr.command, actor->xspr.Push, actor->xspr.data1, actor->xspr.data2, actor->xspr.data3, actor->xspr.state, actor->xspr.triggerOn, actor->xspr.triggerOff, actor->xspr.Vector, actor->xspr.locked, actor->xspr.waitTime);
		next.Push(actor->xspr.rxID);
	}
	for (int rx : next) if (rx != chan && rx >= 100) RigListTx(rx, depth + 1);
}

CCMD(ios_rigexits_blood)
{
	if (argv.argc() > 1) { RigListTx(atoi(argv[1]), 0); return; } // another channel (2: the secrets)
	RigListTx(4, 0);
	RigListTx(5, 0);
}

// Trigger an object as the player would (s / w / p and its index; the
// command, default 1 on, 30 push... as Blood's numbers)
CCMD(ios_rigtrigger_blood)
{
	if (argv.argc() < 3) return;
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	const int i = atoi(argv[2]);
	const int cmd = argv.argc() > 3 ? atoi(argv[3]) : kCmdOn;
	if (argv[1][0] == 's' && i >= 0 && i < (int)sector.Size() && sector[i].hasX()) trTriggerSector(&sector[i], cmd, act);
	else if (argv[1][0] == 'w' && i >= 0 && i < (int)wall.Size() && wall[i].hasX()) trTriggerWall(&wall[i], cmd, act);
	else if (argv[1][0] == 'p')
	{
		BloodSpriteIterator it;
		while (auto actor = it.Next()) if (actor->GetIndex() == i && actor->hasX()) trTriggerSprite(actor, cmd, act);
	}
	Printf("rigtrigger %s %d cmd %d\n", argv[1], i, cmd);
}

// Kill every monster (the rig's way past fights it can't play)
CCMD(ios_rigkill_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto pact = pPlayer ? pPlayer->GetActor() : nullptr;
	int n = 0;
	BloodSpriteIterator it;
	while (auto actor = it.Next())
	{
		if (!actor->IsDudeActor() || actor->IsPlayerActor() || !actor->hasX() || actor->xspr.health <= 0 || actor->spr.statnum != kStatDude) continue;
		actDamageSprite(pact, actor, kDamageBullet, 4000 << 4);
		n++;
	}
	Printf("rigkill %d\n", n);
}

// The rig's sweeps (QA), one target every few tics, from PickTick:
//   items   the player put on each item, weapon, ammo, armour and key in
//           turn, emptied first so nothing is refused for being full: what
//           wasn't picked up is listed
//   secrets each secret's trigger: a sector entered (the enter event, as a
//           step into it gives), a wall or sprite pushed by the player
//   doors   each sector that moves on a push (doors, lifts): pushed by the
//           player, its floor / ceiling watched for a move

static int sweepKind = 0, sweepIndex = 0, sweepNext = 0, sweepOK = 0, sweepBad = 0;
static TArray<int> sweepList;
static bool sweepAll = false;
static void RigSweepStart(const char* kind);
static double sweepZ[2];
static int sweepBusy;

static void RigPlace(DBloodActor* act, const DVector3& pos)
{
	SetActorZ(act, pos);
	act->backuploc();
	act->vel.Zero();
}

// (in a given sector: an item in a closed cupboard overlapping another room)
static void RigPlaceIn(DBloodActor* act, const DVector3& pos, sectortype* sect)
{
	RigPlace(act, pos);
	if (sect && act->sector() != sect) ChangeActorSect(act, sect);
}

static DBloodActor* RigSprite(int index)
{
	BloodSpriteIterator it;
	while (auto actor = it.Next()) if (actor->GetIndex() == index) return actor;
	return nullptr;
}

static void RigEmpty(DBloodPlayer* pPlayer)
{
	auto act = pPlayer->GetActor();
	act->xspr.health = 10 << 4;
	for (int i = 0; i < 3; i++) pPlayer->armor[i] = 0;
	for (int i = 0; i < 12; i++) pPlayer->ammoCount[i] = 0;
	for (int i = kWeapFlareGun; i < kWeapMax; i++) pPlayer->hasWeapon[i] = 0;
	for (int i = 0; i < 5; i++) pPlayer->packSlots[i].curAmount = 0;
	for (int i = 1; i < 7; i++) pPlayer->hasKey[i] = 0;
	pPlayer->curWeapon = pPlayer->nextWeapon = kWeapPitchFork;
}

CCMD(ios_rigsweep_blood)
{
	if (argv.argc() < 2) return;
	sweepAll = !stricmp(argv[1], "all");
	RigSweepStart(sweepAll ? "doors" : argv[1]);
}

static void RigSweepStart(const char* kind)
{
	sweepList.Clear();
	sweepIndex = sweepOK = sweepBad = 0;
	sweepNext = gametic + 2;
	if (!stricmp(kind, "items"))
	{
		sweepKind = 1;
		BloodStatIterator it(kStatItem);
		while (auto a = it.Next()) if (!(a->spr.flags & 32)) sweepList.Push(a->GetIndex());
	}
	else if (!stricmp(kind, "secrets"))
	{
		sweepKind = 2;
		for (auto& sect : sector) if (sect.hasX() && sect.xs().txID == kChannelSecretFound) sweepList.Push(sectindex(&sect));
		for (auto& wal : wall) if (wal.hasX() && wal.xw().txID == kChannelSecretFound) sweepList.Push(0x100000 | wallindex(&wal));
		BloodSpriteIterator it;
		while (auto a = it.Next()) if (a->hasX() && a->xspr.txID == kChannelSecretFound) sweepList.Push(0x200000 | a->GetIndex());
	}
	else if (!stricmp(kind, "doors"))
	{
		sweepKind = 3;
		for (auto& sect : sector)
			if (sect.hasX() && sect.type >= kSectorBase && sect.type < kSectorMax && (sect.xs().Push || sect.xs().Wallpush))
				sweepList.Push(sectindex(&sect));
	}
	else sweepKind = 0;
	Printf("rigsweep %s: %d targets (secrets %d/%d)\n", kind, sweepList.Size(), Level.secrets.got, Level.secrets.max);
}

// Rig: aim the view at the nearest living monster the player can see
// (ios_rigaim_blood 1 / 0), each tic, so a fight is fought with the real
// FIRE button and the game's own weapons, monsters and damage; and list the
// nearest monsters (ios_rignear_blood [n]) to go and find a fight
static bool rigAim;
static DBloodActor* RigNearest(bool visible, int skip = 0, bool print = false)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act) return nullptr;
	DVector3 eye(act->spr.pos.XY(), pPlayer->zView);
	TArray<std::pair<double, DBloodActor*>> list;
	BloodStatIterator it(kStatDude);
	while (auto a = it.Next())
	{
		if (!a->hasX() || a->xspr.health <= 0 || a == act) continue;
		int t = a->GetType();
		if (t == kDudeZombieAxeBuried || t == kDudeZombieAxeLaying || t == kDudeGargoyleStatueFlesh || t == kDudeGargoyleStatueStone) continue;
		double top, bottom;
		GetActorExtents(a, &top, &bottom);
		DVector3 mid(a->spr.pos.XY(), (top + bottom) * 0.5);
		bool see = cansee(eye, act->sector(), mid, a->sector());
		if (visible && !see) continue;
		list.Push({ (mid - eye).Length(), a });
	}
	std::sort(list.begin(), list.end(), [](auto& x, auto& y) { return x.first < y.first; });
	if (print) for (unsigned i = 0; i < list.Size() && i < (unsigned)max(skip, 1); i++)
	{
		auto a = list[i].second;
		Printf("rignear %d: p %d type %d dist %.0f health %d sect %d at %.1f %.1f %.1f\n", i, a->GetIndex(), a->GetType(), list[i].first, a->xspr.health >> 4,
			sectindex(a->sector()), a->spr.pos.X, a->spr.pos.Y, a->spr.pos.Z);
	}
	return list.Size() ? list[0].second : nullptr;
}

static void RigAimTick()
{
	if (!rigAim || gamestate != GS_LEVEL) return;
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act || act->xspr.health <= 0) return;
	auto a = RigNearest(true);
	if (!a) return;
	double top, bottom;
	GetActorExtents(a, &top, &bottom);
	DVector3 d = DVector3(a->spr.pos.XY(), (top + bottom) * 0.5) - DVector3(act->spr.pos.XY(), pPlayer->zView);
	act->spr.Angles.Yaw = d.XY().Angle();
	DAngle pitch = DAngle::fromRad(atan2(d.Z, d.XY().Length()));
	pitch = clamp(pitch, gi->playerPitchMax(), gi->playerPitchMin());
	act->spr.Angles.Pitch = pPlayer->ViewAngles.Pitch = pitch;
}

CCMD(ios_rigaim_blood)
{
	rigAim = argv.argc() > 1 ? atoi(argv[1]) != 0 : !rigAim;
	Printf("rigaim %d\n", rigAim);
}

// Go and find a fight: the player put about dist (200) from the nearest
// living monster (n: the n-th nearest; type: only that type), on open floor
// with a clear view of it, facing it (ios_riggo_blood [dist] [n] [type]);
// buried and lying zombies and the statues are left out (they can't fight)
CCMD(ios_riggo_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act) return;
	if (act->xspr.health <= 0) { Printf("riggo: the player is dead\n"); return; }
	double dist = argv.argc() > 1 ? atof(argv[1]) : 200;
	int n = argv.argc() > 2 ? atoi(argv[2]) : 0;
	int type = argv.argc() > 3 ? atoi(argv[3]) : 0;
	TArray<DBloodActor*> dudes;
	BloodStatIterator it(kStatDude);
	while (auto a = it.Next())
	{
		if (!a->hasX() || a->xspr.health <= 0 || a == act) continue;
		int t = a->GetType();
		if (type ? t != type : (t == kDudeZombieAxeBuried || t == kDudeZombieAxeLaying || t == kDudeGargoyleStatueFlesh || t == kDudeGargoyleStatueStone)) continue;
		dudes.Push(a);
	}
	DVector2 me = act->spr.pos.XY();
	std::sort(dudes.begin(), dudes.end(), [&](auto x, auto y) { return (x->spr.pos.XY() - me).LengthSquared() < (y->spr.pos.XY() - me).LengthSquared(); });
	static const double scale[] = { 1, 1.5, 0.6, 2, 2.5, 0.4 };
	for (unsigned i = n; i < dudes.Size(); i++)
	{
		auto a = dudes[i];
		double top, bottom;
		GetActorExtents(a, &top, &bottom);
		DVector3 mid(a->spr.pos.XY(), (top + bottom) * 0.5);
		for (double sc : scale) for (int k = 0; k < 16; k++)
		{
			DVector2 p = a->spr.pos.XY() + DAngle::fromDeg(k * 22.5).ToVector() * dist * sc;
			sectortype* sect = a->sector();
			updatesector(p, &sect);
			if (!sect || !inside(p.X, p.Y, sect)) continue;
			double fz = getflorzofslopeptr(sect, p), cz = getceilzofslopeptr(sect, p);
			if (fz - cz < 60) continue;
			if (sect->hasX() && sect->xs().Underwater) continue;
			DVector3 eye(p, fz - 48);
			if (!cansee(eye, sect, mid, a->sector())) continue;
			RigPlaceIn(act, DVector3(p, fz - 1), sect);
			act->spr.Angles.Yaw = (a->spr.pos.XY() - p).Angle();
			Printf("riggo near p %d type %d health %d: at %.1f %.1f sect %d dist %.0f\n", a->GetIndex(), a->GetType(), a->xspr.health >> 4, p.X, p.Y, sectindex(sect), dist * sc);
			return;
		}
	}
	Printf("riggo: no place found\n");
}

// Rig: a power-up as its item gives it (ios_rigpower_blood <n>: 17 guns
// akimbo, 18 diving suit...), or only shown (ios_rigpower_blood <n> show):
// its time left, its pack slot's amount and whether it is on
CCMD(ios_rigpower_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || argv.argc() < 2) return;
	int n = atoi(argv[1]);
	if (n < 0 || n >= kMaxPowerUps) return;
	if (argv.argc() < 3) powerupActivate(pPlayer, n);
	int nPack = powerupToPackItem(n);
	Printf("rigpower %d: time %d pack %d amount %d on %d health %d underwater %d\n", n, pPlayer->pwUpTime[n], nPack,
		nPack >= 0 ? pPlayer->packSlots[nPack].curAmount : -1, nPack >= 0 ? pPlayer->packSlots[nPack].isActive : -1,
		pPlayer->GetActor()->xspr.health >> 4, pPlayer->GetActor()->xspr.medium);
}

CCMD(ios_rignear_blood)
{
	RigNearest(false, argv.argc() > 1 ? atoi(argv[1]) : 5, true);
}

static void RigSweepTick()
{
	if (!sweepKind || gamestate != GS_LEVEL || gametic < sweepNext) return;
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act) return;
	// the last target's result
	if (sweepIndex > 0)
	{
		const int t = sweepList[sweepIndex - 1];
		if (sweepKind == 1)
		{
			auto a = RigSprite(t);
			const bool gone = !a || a->spr.statnum != kStatItem || (a->spr.flags & 32) || (a->spr.cstat & CSTAT_SPRITE_INVISIBLE);
			if (gone) sweepOK++;
			else { sweepBad++; Printf("rigsweep item NOT picked: p %d type %d at %.1f %.1f %.1f sect %d flags %d cstat %d stat %d\n", t, a->GetType(), a->spr.pos.X, a->spr.pos.Y, a->spr.pos.Z, sectindex(a->sector()), a->spr.flags, (int)a->spr.cstat, a->spr.statnum); }
		}
		else if (sweepKind == 2)
		{
			Printf("rigsweep secret %s %d: secrets now %d/%d\n", (t & 0x100000) ? "w" : (t & 0x200000) ? "p" : "s", t & 0xfffff, Level.secrets.got, Level.secrets.max);
		}
		else if (sweepKind == 3)
		{
			auto& sect = sector[t];
			// (a decoupled sector only sends its channel; a locked one waits for the level's script)
			const bool moved = sect.floorz != sweepZ[0] || sect.ceilingz != sweepZ[1] || sect.xs().busy != 0 || sect.xs().decoupled || sect.xs().locked
				|| sweepBusy != 0; // (already moving, set going by a door linked to it: the push reversed it)
			if (moved || sect.type == kSectorSlide || sect.type == kSectorRotate || sect.type == kSectorSlideMarked || sect.type == kSectorRotateMarked)
				sweepOK += moved, sweepBad += !moved;
			else sweepBad++;
			if (!moved) { auto& x = sect.xs(); Printf("rigsweep door NOT moving: s %d type %d busy %d floor %.1f ceil %.1f state %d locked %d key %d once %d triggered %d rx %d tx %d cmd %d busyA %d\n", t, sect.type, x.busy, sect.floorz, sect.ceilingz,
					x.state, x.locked, x.Key, x.triggerOnce, x.isTriggered, x.rxID, x.txID, x.command, x.busyTimeA); }
		}
	}
	if (sweepIndex >= (int)sweepList.Size())
	{
		Printf("rigsweep done: kind %d targets %d ok %d bad %d secrets %d/%d kills %d/%d\n", sweepKind, sweepList.Size(), sweepOK, sweepBad, Level.secrets.got, Level.secrets.max, Level.kills.got, Level.kills.max);
		const int k = sweepKind;
		sweepKind = 0;
		if (sweepAll && k > 1) RigSweepStart(k == 3 ? "secrets" : "items");
		else if (sweepAll) { sweepAll = false; Printf("rigsweep all done\n"); }
		return;
	}
	const int t = sweepList[sweepIndex++];
	if (sweepKind == 1)
	{
		auto a = RigSprite(t);
		if (!a) return;
		RigEmpty(pPlayer);
		RigPlaceIn(act, a->spr.pos.plusZ(-8), a->sector());
		sweepNext = gametic + 4;
	}
	else if (sweepKind == 2)
	{
		if (t & 0x100000) trTriggerWall(&wall[t & 0xfffff], kCmdWallPush, act);
		else if (t & 0x200000) { if (auto a = RigSprite(t & 0xfffff)) trTriggerSprite(a, kCmdSpritePush, act); }
		else
		{
			auto& sect = sector[t];
			// (the enter event, as walking in sends it; a push where it takes one)
			trTriggerSector(&sect, sect.xs().Enter ? kCmdSectorEnter : kCmdSectorPush, act);
		}
		sweepNext = gametic + 3;
	}
	else if (sweepKind == 3)
	{
		auto& sect = sector[t];
		sweepZ[0] = sect.floorz;
		sweepZ[1] = sect.ceilingz;
		sweepBusy = sect.xs().busy;
		trTriggerSector(&sect, kCmdSectorPush, act);
		sweepNext = gametic + 8;
	}
}

// Put the player at x y z [yaw] (its sector found, unlike warptocoords),
// or on sprite / at sector / in front of wall: p|s|w <index>
CCMD(ios_rigto_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act || argv.argc() < 3) return;
	DVector3 pos = act->spr.pos;
	DAngle yaw = act->spr.Angles.Yaw;
	int wantSect = -1;
	if (argv[1][0] == 'p') { if (auto a = RigSprite(atoi(argv[2]))) pos = a->spr.pos.plusZ(-8); }
	else if (argv[1][0] == 'f')
	{
		// in front of a sprite (a switch on a wall), facing it
		if (auto a = RigSprite(atoi(argv[2])))
		{
			auto dir = a->spr.Angles.Yaw.ToVector();
			if (!(a->spr.cstat & CSTAT_SPRITE_ALIGNMENT_WALL)) dir = (act->spr.pos.XY() - a->spr.pos.XY()).Unit();
			pos = DVector3(a->spr.pos.XY() + dir * 40, a->spr.pos.Z);
			yaw = (-dir).Angle();
			wantSect = sectindex(a->sector());
		}
	}
	else if (argv[1][0] == 's')
	{
		auto& sect = sector[atoi(argv[2])];
		DVector2 c(0, 0);
		for (auto& w : sect.walls) c += w.pos;
		c /= sect.walls.Size();
		pos = DVector3(c, sect.floorz - 8);
	}
	else if (argv[1][0] == 'w')
	{
		auto& wal = wall[atoi(argv[2])];
		auto d = wal.delta().Unit();
		DVector2 n(d.Y, -d.X); // into the wall's own sector
		auto c = wal.center() - n * 24;
		yaw = n.Angle();
		pos = DVector3(c, wal.sectorp()->floorz - 8);
		wantSect = sectindex(wal.sectorp());
	}
	else if (argv.argc() >= 4) { pos = DVector3(atof(argv[1]), atof(argv[2]), atof(argv[3])); if (argv.argc() > 4) yaw = DAngle::fromDeg(atof(argv[4])); }
	act->spr.Angles.Yaw = yaw;
	RigPlace(act, pos);
	Printf("rigto %.1f %.1f %.1f yaw %.1f want %d sect %d floor %.1f ceil %.1f\n", act->spr.pos.X, act->spr.pos.Y, act->spr.pos.Z, yaw.Degrees(), wantSect, act->sector() ? sectindex(act->sector()) : -1,
		act->sector() ? act->sector()->floorz : 0., act->sector() ? act->sector()->ceilingz : 0.);
}

// Rig: turn the view to a sprite (ios_riglook_blood <idx>): yaw and pitch
// from the eye, as a player looks at a switch before USE
CCMD(ios_riglook_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act || argv.argc() < 2) return;
	auto a = RigSprite(atoi(argv[1]));
	if (!a) return;
	double top, bottom;
	GetActorExtents(a, &top, &bottom);
	DVector3 d = DVector3(a->spr.pos.XY(), (top + bottom) * 0.5) - DVector3(act->spr.pos.XY(), pPlayer->zView);
	act->spr.Angles.Yaw = d.XY().Angle();
	DAngle pitch = clamp(DAngle::fromRad(atan2(d.Z, d.XY().Length())), gi->playerPitchMax(), gi->playerPitchMin());
	act->spr.Angles.Pitch = pPlayer->ViewAngles.Pitch = pitch;
	Printf("riglook p %d: dist %.1f pitch %.1f\n", a->GetIndex(), d.XY().Length(), pitch.Degrees());
}

// End the level through its own exit, as the player: the first object
// sending to the normal exit (or the secret one: ios_rigexit_blood 1)
// pushed or entered (n: the n-th such object)
CCMD(ios_rigexit_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act) return;
	const int chan = (argv.argc() > 1 && atoi(argv[1])) ? kChannelLevelExitSecret : kChannelLevelExitNormal;
	int n = argv.argc() > 2 ? atoi(argv[2]) : 0;
	for (auto& sect : sector) if (sect.hasX() && sect.xs().txID == chan && n-- == 0)
	{
		Printf("rigexit go ch %d s %d\n", chan, sectindex(&sect));
		trTriggerSector(&sect, sect.xs().Enter ? kCmdSectorEnter : kCmdSectorPush, act);
		return;
	}
	for (auto& wal : wall) if (wal.hasX() && wal.xw().txID == chan && n-- == 0)
	{
		Printf("rigexit go ch %d w %d\n", chan, wallindex(&wal));
		trTriggerWall(&wal, kCmdWallPush, act);
		return;
	}
	BloodSpriteIterator it;
	while (auto a = it.Next()) if (a->hasX() && a->xspr.txID == chan && n-- == 0)
	{
		Printf("rigexit go ch %d p %d\n", chan, a->GetIndex());
		trTriggerSprite(a, kCmdSpritePush, act);
		return;
	}
	Printf("rigexit go ch %d: none\n", chan);
}

// Set the player's health (ios_rigset_blood health <n>) or kill them
// (ios_rigset_blood die: real damage, so the death and the restart are the game's)
CCMD(ios_rigset_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act || argv.argc() < 2) return;
	if (!stricmp(argv[1], "health") && argv.argc() > 2 && act->xspr.health > 0) act->xspr.health = atoi(argv[2]) << 4;
	else if (!stricmp(argv[1], "armor") && argv.argc() > 3) // armor <0 body, 1 fire, 2 spirit> <n>
	{
		int k = atoi(argv[2]);
		if (k >= 0 && k < 3) pPlayer->armor[k] = atoi(argv[3]) << 4;
	}
	else if (!stricmp(argv[1], "die"))
	{
		pPlayer->godMode = 0;
		actDamageSprite(act, act, kDamageExplode, 5000 << 4);
	}
	Printf("rigset %s: health %d\n", argv[1], act->xspr.health >> 4);
}

// The underwater sectors (to try swimming by the view): their count, and the
// player put in the n-th (ios_rigwater_blood <n> [pitch]), at its middle; then the
// posture and z, every call
CCMD(ios_rigwater_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	auto act = pPlayer ? pPlayer->GetActor() : nullptr;
	if (!act) return;
	TArray<int> list;
	for (auto& sect : sector) if (sect.hasX() && sect.xs().Underwater) list.Push(sectindex(&sect));
	if (argv.argc() > 1)
	{
		const int n = atoi(argv[1]);
		if (n >= 0 && n < (int)list.Size())
		{
			auto& sect = sector[list[n]];
			DVector2 c(0, 0);
			for (auto& w : sect.walls) c += w.pos;
			c /= sect.walls.Size();
			RigPlaceIn(act, DVector3(c, (sect.floorz + sect.ceilingz) * 0.5), &sect);
			// (as playerStart does for a start under water: the water's link,
			// which a dive goes through, is skipped)
			pPlayer->posture = kPostureSwim;
			act->xspr.medium = kMediumWater;
		}
	}
	if (argv.argc() > 2) { act->spr.Angles.Pitch = DAngle::fromDeg(atof(argv[2])); act->backuploc(); }
	DCoreActor* up = act->sector() ? act->sector()->lowerLink.Get() : nullptr; // (the water surface: a low-water marker at its ceiling)
	Printf("rigwater sectors %d: surface link %d ceil %.1f: player sect %d underwater %d posture %d z %.1f pitch %.1f vel z %.2f soar %.2f\n", list.Size(), up ? (int)up->spr.type : -1, act->sector() ? act->sector()->ceilingz : 0., act->sector() ? sectindex(act->sector()) : -1,
		act->sector() && act->sector()->hasX() ? act->sector()->xs().Underwater : 0, pPlayer->posture, act->spr.pos.Z, act->spr.Angles.Pitch.Degrees(), act->vel.Z, Soar(1.f));
}

// A sound by its resource id, as the game starts its lines (channel 2):
// found or not, then what plays (ios_rigsnd_blood <id>)
CCMD(ios_rigsnd_blood)
{
	if (argv.argc() < 2) return;
	const int id = atoi(argv[1]);
	auto snd = soundEngine->FindSoundByResID(id);
	auto sfx = snd.isvalid() ? soundEngine->GetSfx(snd) : nullptr;
	Printf("rigsnd %d: valid %d enabled %d name %s lump %s size %d\n", id, (int)snd.isvalid(), (int)SoundEnabled(), sfx ? soundEngine->GetSoundName(snd) : "-",
		sfx && sfx->lumpnum >= 0 ? fileSystem.GetFileFullName(sfx->lumpnum) : "-", sfx && sfx->lumpnum >= 0 ? (int)fileSystem.FileLength(sfx->lumpnum) : -1);
	sndStartSample(id, 255, 2, false, CHANF_UI);
	C_DoCommand("ios_rigsounds");
}

// One sector's state (a door's): floor, ceiling, busy, state, its first wall
CCMD(ios_rigsect_blood)
{
	if (argv.argc() < 2) return;
	const int i = atoi(argv[1]);
	if (i < 0 || i >= (int)sector.Size()) return;
	auto& sect = sector[i];
	Printf("rigsect %d type %d floor %.1f ceil %.1f wall0 %.1f %.1f busy %d state %d busyA %d busyB %d interrupt %d\n", i, sect.type, sect.floorz, sect.ceilingz,
		sect.walls[0].pos.X, sect.walls[0].pos.Y, sect.hasX() ? sect.xs().busy : -1, sect.hasX() ? sect.xs().state : -1, sect.hasX() ? sect.xs().busyTimeA : -1,
		sect.hasX() ? sect.xs().busyTimeB : -1, sect.hasX() ? sect.xs().interruptable : -1);
	if (sect.hasX()) Printf("rigsect %d flags push %d wallpush %d enter %d exit %d key %d locked %d tx %d rx %d cmd %d\n", i, sect.xs().Push, sect.xs().Wallpush,
		sect.xs().Enter, sect.xs().Exit, sect.xs().Key, sect.xs().locked, sect.xs().txID, sect.xs().rxID, sect.xs().command);
	for (auto& w : sect.walls) if (w.twoSided())
		Printf("rigsect %d wall %d next wall %d sect %d (floor %.1f ceil %.1f)\n", i, wallindex(&w), w.nextwall, w.nextsector, w.nextSector()->floorz, w.nextSector()->ceilingz);
}

// The Linux test rig's: the player's items, for its log (ITEM)
CCMD(ios_riginv_blood)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor()) return;
	FString s;
	for (int i = 0; i < 5; i++) s.AppendFormat(" %d:%d%s", i, pPlayer->packSlots[i].curAmount, pPlayer->packSlots[i].isActive ? "on" : "");
	Printf("riginv item %d (shown %d) health %d%s\n", pPlayer->packItemId, pPlayer->packItemTime, pPlayer->GetActor()->xspr.health >> 4, s.GetChars());
}

// The rig's LAN tests: player n warped at game tic t on every machine (as
// ios_rigwarpat_duke), standing on the floor there: ios_rigwarpat_blood
// <tic> <player> x y yaw
static struct { int tic, pnum; double x, y, yaw; } rigWarps[8];
static int rigWarpCount;

static void RigTic()
{
	for (int i = 0; i < rigWarpCount; i++)
	{
		auto& w = rigWarps[i];
		if (w.tic != ::gametic || w.pnum >= MAXPLAYERS || !playeringame[w.pnum]) continue;
		auto act = getPlayer(w.pnum)->GetActor();
		if (!act) continue;
		for (auto& sect : sector)
		{
			if (!inside(w.x, w.y, &sect)) continue;
			act->spr.pos = DVector3(w.x, w.y, sect.floorz);
			double top, bottom;
			GetActorExtents(act, &top, &bottom);
			act->spr.pos.Z -= bottom - act->spr.pos.Z;
			act->spr.Angles.Yaw = DAngle::fromDeg(w.yaw);
			ChangeActorSect(act, &sect);
			act->backuploc();
			Printf("rigwarp player %d sector %d at %.1f %.1f %.1f\n", w.pnum, sectindex(&sect), w.x, w.y, act->spr.pos.Z);
			break;
		}
	}
}

// The rig's LAN tests: the items lying in the level (type, place), nearest
// to player 0 first, for a pickup test
CCMD(ios_rigitems_blood)
{
	auto p0 = getPlayer(0)->GetActor();
	if (!p0) return;
	TArray<std::pair<double, DBloodActor*>> list;
	BloodStatIterator it(kStatItem);
	while (auto act = it.Next()) list.Push({ (act->spr.pos.XY() - p0->spr.pos.XY()).Length(), act });
	std::sort(list.begin(), list.end(), [](auto& a, auto& b) { return a.first < b.first; });
	for (unsigned i = 0; i < list.Size() && i < 12; i++)
		Printf("rigitem type %d at %.0f %.0f %.0f (%.0f away)\n", list[i].second->spr.type, list[i].second->spr.pos.X, list[i].second->spr.pos.Y, list[i].second->spr.pos.Z, list[i].first);
}

CCMD(ios_rigwarpat_blood)
{
	if (argv.argc() < 6 || rigWarpCount >= 8) return;
	rigWarps[rigWarpCount++] = { atoi(argv[1]), atoi(argv[2]), atof(argv[3]), atof(argv[4]), atof(argv[5]) };
#ifdef RAZE_GLES_RIG
	iosRigTicHook = RigTic;
#endif
}
#endif

END_BLD_NS

const IOSGamePart iosBloodPart = { BLD_NS::Weapons, BLD_NS::Pick, BLD_NS::PickTick, BLD_NS::State, BLD_NS::FillAmmo, true,
                                   BLD_NS::Alive, BLD_NS::GodOn, BLD_NS::Reset, BLD_NS::Icon, BLD_NS::CheatIcon, BLD_NS::CheatSound,
                                   BLD_NS::Items, BLD_NS::ItemIcon, BLD_NS::ItemPictures, BLD_NS::CheatSign,
                                   BLD_NS::CheatSignStyle, 0.f, BLD_NS::Soar, BLD_NS::CheatRows, BLD_NS::CheatSwitchOn,
                                   BLD_NS::CheatSwitch, 1u << BLD_NS::SW_MAP };
