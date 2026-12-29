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

static void PickTick()
{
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
