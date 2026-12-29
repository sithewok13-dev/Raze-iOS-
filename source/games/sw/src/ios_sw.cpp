// Added: the iOS touch controls' part for Shadow Warrior (ios/IOSGame.h):
// the player's weapons for the weapon wheel, a pick from it, the item
// buttons, the cheat menu's switches, the cheat's ammo kept full, and
// flying and diving by the view.

#include "ns.h"
#include "build.h"
#include "names2.h"
#include "panel.h"
#include "game.h"
#include "misc.h"
#include "weapon.h"
#include "gameinput.h"
#include "automap.h"
#include "../../../../ios/IOSGame.h"

#ifndef RAZE_IOS
extern int gametic; // Added: the rig's LAN tests
#ifdef RAZE_GLES_RIG
extern void (*iosRigTicHook)();
#endif
#endif

BEGIN_SW_NS

// The wheel's weapons: the fists (0), the sword (13, sharing the fists'
// slot) and the shurikens up to the ripper heart (1..9)
static bool OnWheel(int w)
{
	return (w >= WPN_FIST && w <= WPN_HEART) || w == WPN_SWORD;
}

static bool IsMelee(int w)
{
	return w == WPN_FIST || w == WPN_SWORD;
}

static void Weapons(IOSTouchWeapons* pw)
{
	auto pp = getPlayer(myconnectindex);
	auto act = pp ? pp->GetActor() : nullptr;
	if (!act || !act->hasU()) return;
	pw->bValid = 1;
	pw->bCanSelect = !(pp->Flags & PF_DEAD) && pp->sop == nullptr && act->user.Health > 0;
	pw->iMap = IOSTOUCH_WHEEL_SW;
	int cur = act->user.WeaponNum;
	// (the guardian head's napalm and ring of fire are the head; the nuke, the missiles)
	if (cur == WPN_NAPALM || cur == WPN_RING) cur = WPN_HOTHEAD;
	if (cur == WPN_ROCKET) cur = WPN_MICRO;
	pw->iWanted = cur;
	for (int w = 0; w < IOSTOUCH_WPN_MAX; w++)
	{
		pw->aiAmmo[w] = pw->aiMaxAmmo[w] = -1;
		if (!OnWheel(w)) continue;
		// (the sword comes with the fists)
		const bool owned = (w == WPN_SWORD) ? (pp->WpnFlags & BIT(WPN_FIST)) != 0 : (pp->WpnFlags & BIT(w)) != 0;
		if (!owned) continue;
		pw->ulOwned |= 1u << w;
		if (IsMelee(w))
		{
			pw->ulReady |= 1u << w;
			continue;
		}
		pw->aiAmmo[w] = pp->WpnAmmo[w];
		pw->aiMaxAmmo[w] = DamageData[w].max_ammo;
		if (pp->WpnAmmo[w] > 0) pw->ulReady |= 1u << w;
	}
}

static void Pick(int w)
{
	auto pp = getPlayer(myconnectindex);
	auto act = pp ? pp->GetActor() : nullptr;
	if (!act || !act->hasU() || !OnWheel(w)) return;
	if (IsMelee(w))
	{
		// slot 1 is the fists or the sword, whichever came last (and in hand,
		// it switches to the other)
		const int cur = act->user.WeaponNum;
		if (cur == w) return;
		if (!IsMelee(cur) && !netgame) pp->WpnFirstType = (uint8_t)w; // (single player: this isn't sent over the network)
		gameInput.SendWeapon(1);
		return;
	}
	gameInput.SendWeapon(w + 1);
}

static void State(IOSTouchHud* pHud)
{
	auto pp = getPlayer(myconnectindex);
	if (!pp || !pp->GetActor()) return;
	pHud->iSecondary = IOSTOUCH_SEC_NONE;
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

// The item buttons: the medkit (dimmed at full health), the smoke bomb
// (running: it can't be stopped), night vision (on and off), each its
// charge; the gas bomb, flash bombs and caltrops, counts. The repair kit
// works by itself: no button.
static void Items(IOSTouchItems* pi)
{
	auto pp = getPlayer(myconnectindex);
	auto act = pp ? pp->GetActor() : nullptr;
	if (!act || !act->hasU()) return;
	const bool climbing = (pp->Flags & PF_CLIMBING) != 0;
	for (int i = 0; i < MAX_INVENTORY; i++)
	{
		if (i == INVENTORY_REPAIR_KIT || pp->InventoryAmount[i] <= 0) continue;
		const bool count = (InventoryData[i].Flags & INVF_COUNT) != 0;
		const bool on = pp->InventoryActive[i];
		bool dim = climbing;
		if (i == INVENTORY_MEDKIT && act->user.Health >= 100) dim = true;
		if (i == INVENTORY_CLOAK && on) dim = false; // (running: it glows)
		AddItem(pi, i + 1, count ? IOSTOUCH_ITEM_COUNT : IOSTOUCH_ITEM_CHARGE, pp->InventoryPercent[i] / 100.0,
		        pp->InventoryAmount[i], on, dim);
	}
}

// ...their pictures: the world pickups (ICON_MEDKIT, ICON_CLOAK the smoke
// bomb, ICON_NIGHT_VISION, ICON_CHEMBOMB, ICON_FLASHBOMB), made into
// larger, cleaner pictures; the caltrops the status bar's (their pickup is
// a shop sign), made the same way
static bool ItemPictures()
{
	return true;
}

static const char* const* ItemIcon(int iUse)
{
	static const char* const icons[][3] = { { "ICON_MEDKIT", "PanelMedkit" }, { "PanelRepairKit" }, { "ICON_CLOAK", "PanelCloak" },
	                                        { "ICON_NIGHT_VISION", "PanelNightVision" }, { "ICON_CHEMBOMB", "PanelChemBomb" },
	                                        { "ICON_FLASHBOMB", "PanelFlashBomb" }, { "PanelCaltrops" } };
	return (iUse >= 1 && iUse <= 7) ? icons[iUse - 1] : nullptr;
}

static void FillAmmo()
{
	auto pp = getPlayer(myconnectindex);
	auto act = pp ? pp->GetActor() : nullptr;
	if (!act || !act->hasU() || act->user.Health <= 0) return;
	for (int w = WPN_STAR; w <= WPN_HEART; w++)
	{
		if ((pp->WpnFlags & BIT(w)) && pp->WpnAmmo[w] < DamageData[w].max_ammo) pp->WpnAmmo[w] = DamageData[w].max_ammo;
	}
}

static bool Alive()
{
	auto pp = getPlayer(myconnectindex);
	auto act = pp ? pp->GetActor() : nullptr;
	return act && act->hasU() && !(pp->Flags & PF_DEAD) && act->user.Health > 0;
}

// Flying (the cheat menu's Fly) and diving under water by the view
// (IOSGame_SoarBy): forward looking up rises, looking down sinks; not
// wading (PF_SWIMMING: the surface, where a down would crawl), nor driving
static float Soar(float fForward)
{
	auto pp = getPlayer(myconnectindex);
	auto act = pp ? pp->GetActor() : nullptr;
	if (!Alive() || pp->sop || !(pp->Flags & (PF_DIVING | PF_FLYING))) return 0.f;
	return IOSGame_SoarBy(fForward, act->spr.Angles.Pitch.Degrees());
}

// The cheat menu's switches (ios/IOSGame.h: CheatRows): Fly (the game's own,
// which wants god mode: here it doesn't, PlayerFlyKey in player.cpp; JUMP
// rises, CROUCH sinks, the stick by the view), noclip, the full map, bunny
// rockets. Flying is asked for (ToggleFlyMode) and taken by the game at its
// next step on foot; off, it lands the same way. Forgotten (3: a new level
// or a loaded save), what is still asked for is dropped and the bunny
// rockets (a setting, not the save's) go off; flying, noclip and the map
// are the level's or the save's. Left still flying (4: the level finished,
// a new game, the menus), he is landed at once in the level left.
extern bool ToggleFlyMode;
extern bool iosSWFlyAllowed;
enum { SW_FLY, SW_NOCLIP, SW_MAP, SW_BUNNY, SW_COUNT };
static const IOSTouchCheatRow swRows[SW_COUNT] = {
	{ "Fly", "JUMP rises, CROUCH sinks" },
	{ "Noclip", "Walk through walls" },
	{ "Full map", "The map shows every area" },
	{ "Bunny rockets", "The rocket launcher fires bunnies" },
};

static int CheatRows(const IOSTouchCheatRow** ppRows)
{
	*ppRows = swRows;
	return SW_COUNT;
}

static bool CheatSwitchOn(int i)
{
	auto pp = getPlayer(myconnectindex);
	if (!pp || !pp->GetActor()) return false;
	switch (i)
	{
	case SW_FLY: return (pp->Flags & PF_FLYING) != 0;
	case SW_NOCLIP: return (pp->Flags & PF_CLIP_CHEAT) != 0;
	case SW_MAP: return gFullMap;
	case SW_BUNNY: return sw_bunnyrockets;
	}
	return false;
}

static void CheatSwitch(int i, int how)
{
	auto pp = getPlayer(myconnectindex);
	if (!pp || !pp->GetActor()) return;
	if (how == 4)
	{
		// the level finished or left by a new game or the menus, still
		// flying: landed here, in the level left (the next level's start
		// keeps PF_FLYING: DoPlayerBeginRun doesn't clear it)
		if (i == SW_FLY)
		{
			pp->Flags &= ~(PF_FLYING);
			pp->pbob_amt = 0;
			pp->bob_ndx = 0;
			ToggleFlyMode = false;
			iosSWFlyAllowed = false;
			return;
		}
		how = 3;
	}
	if (how == 3)
	{
		if (i == SW_FLY)
		{
			// (a landing asked for in the level left: dropped)
			ToggleFlyMode = false;
			iosSWFlyAllowed = (pp->Flags & PF_FLYING) != 0;
		}
		if (i == SW_BUNNY) how = 0;
		else return;
	}
	const bool on = how != 0;
	switch (i)
	{
	case SW_FLY:
		if (how == 1)
		{
			iosSWFlyAllowed = true;
			ToggleFlyMode = true;
		}
		else if (how == 0)
		{
			// flying: land (asked again until it does); not: nothing left waiting
			const bool flying = (pp->Flags & PF_FLYING) != 0;
			ToggleFlyMode = flying;
			iosSWFlyAllowed = flying;
		}
		break;
	case SW_NOCLIP:
		if (on) pp->Flags |= PF_CLIP_CHEAT;
		else pp->Flags &= ~PF_CLIP_CHEAT;
		break;
	case SW_MAP: gFullMap = on; break;
	case SW_BUNNY: if (sw_bunnyrockets != on) sw_bunnyrockets = on; break;
	}
}

static bool GodOn()
{
	return GodMode != 0;
}

// The wheel's pictures: the pickup sprites (the alternate HUD's weapon
// icons); the fists and the sword the HUD's own
static const char* const* Icon(int w)
{
	static const char* const list[][3] = {
		{ "FIST_REST" }, { "ICON_STAR" }, { "ICON_SHOTGUN" }, { "ICON_UZI" }, { "ICON_MICRO_GUN" }, { "ICON_GRENADE_LAUNCHER" },
		{ "ICON_LG_MINE" }, { "ICON_RAIL_GUN" }, { "ICON_GUARD_HEAD" }, { "ICON_HEART" }, { nullptr }, { nullptr }, { nullptr },
		{ "SWORD_REST" },
	};
	return (w >= 0 && w < (int)countof(list) && list[w][0]) ? list[w] : nullptr;
}

// CHEAT: the fortune cookie (ICON_BOOSTER, 1810), the owner's pick, inset
// on a dark disc as it was, in the new look (IOSIconLook.cpp): off grey,
// on in its own colour with an amber glow, the rim crisp
static const char* const* CheatIcon()
{
	static const char* const list[] = { "ICON_BOOSTER", nullptr };
	return list;
}

static const IOSIconSignStyle* CheatSignStyle()
{
	static const IOSIconSignStyle cookie = { true, 0.0f, 0.0f, 0.0f, 0.84f, { 255, 180, 50 }, { 40, 32, 24 }, 1.0f };
	return &cookie;
}

// Lo Wang's line as the cheat comes on: "Who wants some Wang?" or "No mess
// with Wang"
static void CheatSound()
{
	static const int lines[] = { DIGI_WHOWANTSWANG, DIGI_NOMESSWITHWANG };
	PlaySound(lines[rand() % countof(lines)], v3df_none, CHAN_VOICE, CHANF_UI);
}

#ifndef RAZE_IOS
// The Linux test rig's: the player's items, for its log (ITEM)
CCMD(ios_riginv_sw)
{
	auto pp = getPlayer(myconnectindex);
	if (!pp || !pp->GetActor()) return;
	FString s;
	for (int i = 0; i < MAX_INVENTORY; i++) s.AppendFormat(" %d:%d/%d%s", i, pp->InventoryAmount[i], pp->InventoryPercent[i], pp->InventoryActive[i] ? "on" : "");
	Printf("riginv item %d health %d armor %d stars %d uzi %d pnum %d%s\n", pp->InventoryNum, pp->GetActor()->user.Health, (int)pp->Armor,
		(int)pp->WpnAmmo[WPN_STAR], (int)pp->WpnAmmo[WPN_UZI], (int)pp->pnum, s.GetChars());
}

// The Linux test rig's: the player put at x y in the sector there, on its
// floor, facing yaw (degrees), with pitch: the same spot for pictures before
// and after a change (as ios_rigwarp_duke)
static void RigWarp(DSWPlayer* pp, double x, double y, int argc, double yaw, double pitch)
{
	auto act = pp ? pp->GetActor() : nullptr;
	if (!act) return;
	const DVector2 pos(x, y);
	for (auto& sect : sector)
	{
		if (!inside(pos.X, pos.Y, &sect)) continue;
		act->spr.pos = DVector3(pos, sect.floorz - PLAYER_HEIGHTF);
		if (argc > 3) act->spr.Angles.Yaw = DAngle::fromDeg(yaw);
		if (argc > 4) act->spr.Angles.Pitch = DAngle::fromDeg(pitch);
		ChangeActorSect(act, &sect);
		pp->setcursector(&sect);
		act->backuploc();
		Printf("rigwarp player %d sector %d at %.1f %.1f %.1f\n", (int)pp->pnum, sectindex(&sect), pos.X, pos.Y, act->spr.pos.Z);
		return;
	}
	Printf("rigwarp: no sector there\n");
}

CCMD(ios_rigwarp_sw)
{
	if (argv.argc() < 3) return;
	RigWarp(getPlayer(myconnectindex), atof(argv[1]), atof(argv[2]), argv.argc(), argv.argc() > 3 ? atof(argv[3]) : 0, argv.argc() > 4 ? atof(argv[4]) : 0);
}

// The rig's LAN tests: player n warped at game tic t on every machine (as
// ios_rigwarpat_duke): ios_rigwarpat_sw <tic> <player> x y yaw
static struct { int tic, pnum; double x, y, yaw; } rigWarps[8];
static int rigWarpCount;

static struct { int tic, pnum, killer; } rigKills[8];
static int rigKillCount;
void PlayerUpdateHealth(DSWPlayer* pp, short value);
int PlayerCheckDeath(DSWPlayer* pp, DSWActor* weapActor);

static void RigTic()
{
	for (int i = 0; i < rigWarpCount; i++)
		if (rigWarps[i].tic == ::gametic && rigWarps[i].pnum < MAXPLAYERS && playeringame[rigWarps[i].pnum])
			RigWarp(getPlayer(rigWarps[i].pnum), rigWarps[i].x, rigWarps[i].y, 4, rigWarps[i].yaw, 0);
	for (int i = 0; i < rigKillCount; i++)
	{
		auto& k = rigKills[i];
		if (k.tic != ::gametic || k.pnum >= MAXPLAYERS || !playeringame[k.pnum] || k.killer >= MAXPLAYERS || !playeringame[k.killer]) continue;
		auto pp = getPlayer(k.pnum);
		if (!pp->GetActor() || (pp->Flags & PF_DEAD)) continue;
		// as if the killer's sword had struck
		Printf("rigkill at tic %d: player %d by player %d\n", ::gametic, k.pnum, k.killer);
		PlayerUpdateHealth(pp, -500);
		PlayerCheckDeath(pp, getPlayer(k.killer)->GetActor());
	}
}

// The rig's LAN tests: player n killed by player m at game tic t, on every
// machine: ios_rigkillat_sw <tic> <player> <killer>
CCMD(ios_rigkillat_sw)
{
	if (argv.argc() < 4 || rigKillCount >= 8) return;
	rigKills[rigKillCount++] = { atoi(argv[1]), atoi(argv[2]), atoi(argv[3]) };
#ifdef RAZE_GLES_RIG
	iosRigTicHook = RigTic;
#endif
}

CCMD(ios_rigwarpat_sw)
{
	if (argv.argc() < 6 || rigWarpCount >= 8) return;
	rigWarps[rigWarpCount++] = { atoi(argv[1]), atoi(argv[2]), atof(argv[3]), atof(argv[4]), atof(argv[5]) };
#ifdef RAZE_GLES_RIG
	iosRigTicHook = RigTic;
#endif
}
#endif

END_SW_NS

const IOSGamePart iosSWPart = { SW_NS::Weapons, SW_NS::Pick, nullptr, SW_NS::State, SW_NS::FillAmmo, false,
                                SW_NS::Alive, SW_NS::GodOn, nullptr, SW_NS::Icon, SW_NS::CheatIcon, SW_NS::CheatSound,
                                SW_NS::Items, SW_NS::ItemIcon, SW_NS::ItemPictures, SW_NS::CheatIcon,
                                SW_NS::CheatSignStyle, 0.f, SW_NS::Soar, SW_NS::CheatRows, SW_NS::CheatSwitchOn,
                                SW_NS::CheatSwitch,
                                (1u << SW_NS::SW_FLY) | (1u << SW_NS::SW_NOCLIP) | (1u << SW_NS::SW_MAP) };
