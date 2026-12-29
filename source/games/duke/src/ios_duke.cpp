// Added: the iOS touch controls' part for Duke Nukem 3D and Redneck Rampage
// (ios/IOSGame.h): the player's weapons for the weapon wheel, a pick from
// it, the item buttons, the cheat menu's switches, the cheat's ammo kept
// full, and flying and swimming by the view.

#include "ns.h"
#include "duke3d.h"
#include "gameinput.h"
#include "automap.h"
#include "gamefuncs.h"
#include "../../../../ios/IOSGame.h"

extern int gametic; // Added: the rig's LAN tests
BEGIN_DUKE_NS

// A weapon's alternate shares its slot with it (Duke's shrinker and
// expander, freezethrower and incinerator; Redneck Rampage's ripsaw and
// buzzsaw, powder keg and bowling ball, and in Rides Again the crowbar and
// the sling blade, the crossbow and the chicken bow): the base of each, or
// the weapon itself
static int BaseOf(int w)
{
	if (!isRR())
	{
		if (w == GROW_WEAPON) return SHRINKER_WEAPON;
		if (w == FLAMETHROWER_WEAPON) return FREEZE_WEAPON;
		return w;
	}
	if (w == BUZZSAW_WEAPON) return THROWSAW_WEAPON;
	if (w == BOWLING_WEAPON) return POWDERKEG_WEAPON;
	if (w == SLINGBLADE_WEAPON) return KNEE_WEAPON;
	if (w == CHICKEN_WEAPON) return CROSSBOW_WEAPON;
	return w;
}

static bool IsMelee(int w)
{
	return w == KNEE_WEAPON || (isRR() && w == SLINGBLADE_WEAPON);
}

// The weapon in hand as the wheel names it (the pipe bomb's detonator is the
// pipe bomb, Redneck Rampage's lit dynamite the dynamite)
static int InHand(DDukePlayer* p)
{
	int w = p->curr_weapon;
	if (!isRR() && w == HANDREMOTE_WEAPON) w = HANDBOMB_WEAPON;
	if (isRR() && w == THROWINGDYNAMITE_WEAPON) w = DYNAMITE_WEAPON;
	return w;
}

static void Weapons(IOSTouchWeapons* pw)
{
	auto p = getPlayer(myconnectindex);
	auto act = p ? p->GetActor() : nullptr;
	if (!act) return;
	pw->bValid = 1;
	pw->bCanSelect = act->spr.extra > 0 && p->newOwner == nullptr && !(isRR() && (p->OnMotorcycle || p->OnBoat));
	pw->iMap = isRR() ? (isRRRA() ? IOSTOUCH_WHEEL_RRRA : IOSTOUCH_WHEEL_RR)
	                  : (isWorldTour() ? IOSTOUCH_WHEEL_DUKEWT : IOSTOUCH_WHEEL_DUKE);
	pw->iWanted = InHand(p);
	for (int w = 0; w < IOSTOUCH_WPN_MAX && w < MAX_WEAPONS; w++)
	{
		pw->aiAmmo[w] = pw->aiMaxAmmo[w] = -1;
		if (!p->gotweapon[w]) continue;
		pw->ulOwned |= 1u << w;
		if (IsMelee(w))
		{
			pw->ulReady |= 1u << w;
			continue;
		}
		pw->aiAmmo[w] = p->ammo_amount[w];
		pw->aiMaxAmmo[w] = gs.max_ammo_amount[w];
		if (p->ammo_amount[w] > 0) pw->ulReady |= 1u << w;
	}
	// (the expander shows only with the Atomic Edition's weapons, the
	// incinerator with World Tour's: their maps)
}

// A pick that needs a second step: the alternate, once its base is in hand
static int pending = -1, pendingFrames = 0, pendingWait = 0;

static void Pick(int w)
{
	auto p = getPlayer(myconnectindex);
	if (!p || !p->GetActor() || w < 0 || w >= MAX_WEAPONS) return;
	const int cur = InHand(p);
	const int base = BaseOf(w);
	pending = -1;
	if (cur == w) return;
	if (BaseOf(cur) == base)
	{
		// the other one of the pair is in hand: its alternate
		gameInput.SendWeapon(WeaponSel_Alt);
		return;
	}
	// the pair's slot (the game may come up with either of the two: the
	// one wanted is put in hand next, PickTick)
	gameInput.SendWeapon(base + 1);
	pending = w;
	pendingFrames = 0;
	pendingWait = 0;
}

static void PickTick()
{
	if (pending < 0) return;
	auto p = getPlayer(myconnectindex);
	if (!p || !p->GetActor() || ++pendingFrames > 240)
	{
		pending = -1;
		return;
	}
	const int cur = InHand(p);
	if (cur == pending)
	{
		pending = -1;
		return;
	}
	if (pendingWait > 0)
	{
		pendingWait--;
		return;
	}
	// the other one of the pair came up, raised and still: its alternate
	if (BaseOf(cur) == BaseOf(pending) && p->weapon_pos == 0 && p->kickback_pic == 0)
	{
		gameInput.SendWeapon(WeaponSel_Alt);
		pendingWait = 20; // (frames, for the switch to start)
	}
}

static void State(IOSTouchHud* pHud)
{
	auto p = getPlayer(myconnectindex);
	if (!p || !p->GetActor()) return;
	pHud->iSecondary = isRR() ? IOSTOUCH_SEC_NONE : IOSTOUCH_SEC_KICK;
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

// The item buttons: Duke's medkit, steroids (only whole: then they run),
// HoloDuke, jetpack and night vision (switched on and off); Redneck
// Rampage's whiskey, moonshine (as the steroids), beer and cow pies (counts:
// a can of beer is 400 of it, a pie 100). The scuba gear and boots, the
// snorkel and hip waders, work by themselves: no button; nor Redneck
// Rampage's slot 5, its "Yeehaa".
static void Items(IOSTouchItems* pi)
{
	auto p = getPlayer(myconnectindex);
	auto act = p ? p->GetActor() : nullptr;
	if (!act) return;
	const bool full = act->spr.extra >= gs.max_player_health;
	const bool steroidsOn = p->steroids_amount > 0 && p->steroids_amount < 400;
	if (!isRR())
	{
		if (p->firstaid_amount > 0) AddItem(pi, ICON_FIRSTAID, IOSTOUCH_ITEM_CHARGE, p->firstaid_amount / 100.0, 0, false, full);
		if (p->steroids_amount > 0) AddItem(pi, ICON_STEROIDS, IOSTOUCH_ITEM_CHARGE, p->steroids_amount / 400.0, 0, steroidsOn, false);
		if (p->holoduke_amount > 0) AddItem(pi, ICON_HOLODUKE, IOSTOUCH_ITEM_CHARGE, p->holoduke_amount / 2400.0, 0, p->holoduke_on != nullptr, false);
		if (p->jetpack_amount > 0) AddItem(pi, ICON_JETPACK, IOSTOUCH_ITEM_CHARGE, p->jetpack_amount / 1600.0, 0, p->jetpack_on != 0, false);
		if (p->heat_amount > 0) AddItem(pi, ICON_HEATS, IOSTOUCH_ITEM_CHARGE, p->heat_amount / 1200.0, 0, p->heat_on != 0, false);
	}
	else
	{
		if (p->firstaid_amount > 0) AddItem(pi, ICON_FIRSTAID, IOSTOUCH_ITEM_CHARGE, p->firstaid_amount / 100.0, 0, false, full);
		if (p->steroids_amount > 0) AddItem(pi, ICON_STEROIDS, IOSTOUCH_ITEM_CHARGE, p->steroids_amount / 400.0, 0, steroidsOn, false);
		if (p->holoduke_amount > 0) AddItem(pi, ICON_HOLODUKE, IOSTOUCH_ITEM_COUNT, 0, (p->holoduke_amount + 399) / 400, false, full);
		if (p->jetpack_amount > 0) AddItem(pi, ICON_JETPACK, IOSTOUCH_ITEM_COUNT, 0, (p->jetpack_amount + 99) / 100, false, full);
	}
}

// ...their pictures: the world pickups, made into larger, cleaner
// pictures (ItemPictures): Duke's FIRSTAID, STEROIDS, HOLODUKE, JETPACK,
// HEATSENSOR (tiles 53, 55, 1348, 57, 59); Redneck's whiskey, moonshine,
// beer and cow pie (53, 55, 51, 57: its FIRSTAID, STEROIDS, BEER, COWPIE);
// else the status bar's own icons
static bool ItemPictures()
{
	return !isNamWW2GI();
}

static const char* const* ItemIcon(int iUse)
{
	static const char* const pick[][3] = { { "#53", "FIRSTAID_ICON" }, { "#55", "STEROIDS_ICON" }, { "#1348", "HOLODUKE_ICON" },
	                                       { "#57", "JETPACK_ICON" }, { "#59", "HEAT_ICON" } };
	static const char* const rrpick[][3] = { { "#53", "WHISKEY_ICON" }, { "#55", "MOONSHINE_ICON" }, { "#51", "HOLODUKE_ICON" },
	                                         { "#57", "COWPIE_ICON" } };
	static const char* const duke[][2] = { { "FIRSTAID_ICON" }, { "STEROIDS_ICON" }, { "HOLODUKE_ICON" }, { "JETPACK_ICON" }, { "HEAT_ICON" } };
	if (isRR()) return (iUse >= 1 && iUse <= 4) ? rrpick[iUse - 1] : nullptr;
	if (ItemPictures()) return (iUse >= 1 && iUse <= 5) ? pick[iUse - 1] : nullptr;
	return (iUse >= 1 && iUse <= 5) ? duke[iUse - 1] : nullptr;
}

static void FillAmmo()
{
	auto p = getPlayer(myconnectindex);
	if (!p || !p->GetActor() || p->GetActor()->spr.extra <= 0) return;
	for (int w = 0; w < MAX_WEAPONS; w++)
	{
		// (not the detonator / lit dynamite, nor Rides Again's motorcycle and boat)
		if (w == HANDREMOTE_WEAPON || (isRR() && (w == MOTORCYCLE_WEAPON || w == BOAT_WEAPON))) continue;
		if (p->gotweapon[w] && !IsMelee(w) && p->ammo_amount[w] < gs.max_ammo_amount[w]) p->ammo_amount[w] = gs.max_ammo_amount[w];
	}
}

static void Reset()
{
	pending = -1;
}

static bool Alive()
{
	auto p = getPlayer(myconnectindex);
	return p && p->GetActor() && p->GetActor()->spr.extra > 0;
}

static bool GodOn()
{
	return ud.god != 0;
}

// The wheel's pictures: the pickup sprites (the alternate HUD's weapon
// icons; the buzzsaw's its saw blades, the chicken bow's its chicken
// arrows), the HUD's own picture where a weapon has no pickup (the foot,
// the crowbar, the sling blade)
static const char* const* Icon(int w)
{
	static const char* const duke[][3] = {
		{ "KNEE" }, { "FIRSTGUNSPRITE" }, { "SHOTGUNSPRITE" }, { "CHAINGUNSPRITE" }, { "RPGSPRITE" }, { "HEAVYHBOMB" },
		{ "SHRINKERSPRITE" }, { "DEVISTATORSPRITE" }, { "TRIPBOMBSPRITE" }, { "FREEZESPRITE" }, { nullptr },
		{ "GROWSPRITEICON" }, { "FLAMETHROWERSPRITE" },
	};
	static const char* const rr[][3] = {
		{ "CROWBAR" }, { "FIRSTGUNSPRITE" }, { "SHOTGUNSPRITE" }, { "RIFLEGUNSPRITE" }, { "DYNAMITE" }, { "CROSSBOWSPRITE" },
		{ "RIPSAWSPRITE" }, { "ALIENBLASTERSPRITE" }, { "POWDERKEG" }, { "TITSPRITE" }, { nullptr },
		{ "SAWAMMO" }, { "BOWLINGBALLSPRITE" }, { nullptr }, { nullptr }, { "SLINGBLADE" }, { "RPG2SPRITE", "CBOW2GUN" },
	};
	if (isRR()) return (w >= 0 && w < (int)countof(rr) && rr[w][0]) ? rr[w] : nullptr;
	return (w >= 0 && w < (int)countof(duke) && duke[w][0]) ? duke[w] : nullptr;
}

// CHEAT: Duke's nuke button (the radiation sign), Redneck Rampage's
// moonshine
static const char* const* CheatIcon()
{
	static const char* const duke[] = { "NUKEBUTTON", "ATOMICHEALTH", nullptr };
	static const char* const rr[] = { "MOONSHINE_ICON", "WHISKEY_ICON", nullptr };
	return isRR() ? rr : duke;
}

// ...Duke's own worn radiation sign (tile 3392), made into the whole
// button (IOSIconLook.cpp; CheatIcon's if it isn't there or isn't that);
// Redneck's the Dairy Air Farm sign's cow (2700), Rides Again's the No. 20
// pig sign (7910), with an amber glow (else the moonshine in that style)
static const char* const* CheatSign()
{
	static const char* const duke[] = { "#3392", nullptr };
	static const char* const rr[] = { "#2700", nullptr };
	static const char* const rra[] = { "#7910", nullptr };
	if (isNamWW2GI()) return nullptr;
	return isRR() ? (isRRRA() ? rra : rr) : duke;
}

static const IOSIconSignStyle* CheatSignStyle()
{
	static const IOSIconSignStyle cow = { false, 0.68f, 0.0f, 0.02f, 0.0f, { 255, 150, 40 }, { 70, 40, 15 } };
	static const IOSIconSignStyle pig = { false, 1.0f, 0.0f, 0.0f, 0.0f, { 255, 150, 40 }, { 70, 40, 15 } };
	return isRR() ? (isRRRA() ? &pig : &cow) : nullptr;
}

// The hero's line as the cheat comes on (the game's own sounds, by their
// numbers in the game's DEFS.CON): Duke's "Hail to the king, baby",
// "Come get some", "Groovy", "Let's rock"; Leonard's "Yeehaw" and "Hot
// damn"
static void CheatSound()
{
	// (Duke's "Hail to the king, baby", "Come get some", "Groovy", "Let's rock";
	// and the Assault Commander's "Suck it down", the owner's pick)
	static const int duke[] = { DUKE_GETWEAPON6, DUKE_GETWEAPON2, DUKE_GETWEAPON3, BONUS_SPEECH1, COMM_ATTACK };
	static const int rr[] = { 390 /* YEHAA16 */, 78 /* LN_HOTDM */ };
	const int id = isRR() ? rr[rand() % countof(rr)] : duke[rand() % countof(duke)];
	S_PlaySound(id, CHAN_VOICE, CHANF_UI, 1.f);
}

#ifndef RAZE_IOS
// The Linux test rig's: the player put in the middle of the level's n-th
// underwater sector (lotag 2), half way up, for swimming by the view
CCMD(ios_rigwater_duke)
{
	auto p = getPlayer(myconnectindex);
	auto act = p ? p->GetActor() : nullptr;
	if (!act) return;
	int want = argv.argc() > 1 ? atoi(argv[1]) : 0, k = 0;
	for (auto& sect : sector)
	{
		if (sect.lotag != ST_2_UNDERWATER || k++ < want) continue;
		DVector2 c(0, 0);
		for (auto& wal : sect.walls) c += wal.pos;
		c /= max(1, (int)sect.walls.Size());
		const double z = (sect.floorz + sect.ceilingz) * 0.5;
		act->spr.pos = DVector3(c, z);
		ChangeActorSect(act, &sect);
		p->cursector = &sect;
		act->backuploc();
		Printf("rigwater sector %d at %.1f %.1f %.1f\n", sectindex(&sect), c.X, c.Y, z);
		return;
	}
	Printf("rigwater none\n");
}

// The Linux test rig's: the player put at x y (map units / 16) in whatever
// sector is there, standing on its floor, facing yaw (degrees), with pitch:
// the same spot for pictures before and after a change (warptocoords keeps
// the old sector, and the view is drawn from it)
static bool RigWarp(DDukePlayer* p, double x, double y, double yaw, double pitch, bool angles)
{
	auto act = p ? p->GetActor() : nullptr;
	if (!act) return false;
	const DVector2 pos(x, y);
	for (auto& sect : sector)
	{
		if (!inside(pos.X, pos.Y, &sect)) continue;
		act->spr.pos = DVector3(pos, sect.floorz - gs.playerheight);
		if (angles) act->spr.Angles.Yaw = DAngle::fromDeg(yaw), act->spr.Angles.Pitch = DAngle::fromDeg(pitch);
		ChangeActorSect(act, &sect);
		p->cursector = &sect;
		act->backuploc();
		Printf("rigwarp player %d sector %d at %.1f %.1f %.1f\n", (int)p->pnum, sectindex(&sect), pos.X, pos.Y, act->spr.pos.Z);
		return true;
	}
	Printf("rigwarp: no sector there\n");
	return false;
}

CCMD(ios_rigwarp_duke)
{
	if (argv.argc() < 3) return;
	auto p = getPlayer(myconnectindex);
	RigWarp(p, atof(argv[1]), atof(argv[2]), argv.argc() > 3 ? atof(argv[3]) : 0, argv.argc() > 4 ? atof(argv[4]) : 0, argv.argc() > 3);
}

// The rig's LAN tests: player n warped at game tic t (given on every
// machine, so all of them warp the same player in the same tic and stay in
// sync): ios_rigwarpat_duke <tic> <player> x y yaw
static struct { int tic, pnum; double x, y, yaw; } rigWarps[8];
static int rigWarpCount;

int iosRigSpotNearOther; // (premap.cpp, pickrandomspot)
// The rig's LAN tests: deathmatch respawns on the start nearest another
// player (ios_rigspot_duke 1), to try a respawn on top of them
CCMD(ios_rigspot_duke)
{
	if (argv.argc() > 1) iosRigSpotNearOther = atoi(argv[1]);
}

CCMD(ios_rigwarpat_duke)
{
	if (argv.argc() < 6 || rigWarpCount >= 8) return;
	rigWarps[rigWarpCount++] = { atoi(argv[1]), atoi(argv[2]), atof(argv[3]), atof(argv[4]), atof(argv[5]) };
}

void IOSDuke_RigTic()
{
	for (int i = 0; i < rigWarpCount; i++)
	{
		if (rigWarps[i].tic != gametic) continue;
		if (rigWarps[i].pnum < MAXPLAYERS && playeringame[rigWarps[i].pnum])
		{
			Printf("rigwarp at tic %d: ", gametic);
			RigWarp(getPlayer(rigWarps[i].pnum), rigWarps[i].x, rigWarps[i].y, rigWarps[i].yaw, 0, true);
		}
	}
}

// The Linux test rig's: health and the ammo in hand set (the HUD's warnings)
CCMD(ios_rigset_duke)
{
	auto p = getPlayer(myconnectindex);
	if (!p || !p->GetActor() || argv.argc() < 3) return;
	const int v = atoi(argv[2]);
	if (!stricmp(argv[1], "health")) p->GetActor()->spr.extra = p->last_extra = v;
	else if (!stricmp(argv[1], "ammo")) p->ammo_amount[p->curr_weapon] = v;
	else if (!stricmp(argv[1], "drink")) p->drink_amt = v;
}

// The Linux test rig's: the player's items, for its log
CCMD(ios_riginv_duke)
{
	auto p = getPlayer(myconnectindex);
	if (!p || !p->GetActor()) return;
	Printf("riginv icon %d health %d firstaid %d steroids %d holoduke %d (on %d) jetpack %d (on %d) heat %d (on %d) scuba %d boots %d drink %d view %d\n",
		(int)p->inven_icon, (int)p->GetActor()->spr.extra, (int)p->firstaid_amount, (int)p->steroids_amount, (int)p->holoduke_amount,
		p->holoduke_on != nullptr, (int)p->jetpack_amount, (int)p->jetpack_on, (int)p->heat_amount, (int)p->heat_on, (int)p->scuba_amount,
		(int)p->boot_amount, (int)p->drink_amt, (int)p->over_shoulder_on);
	int monsters = 0, hidden = 0;
	DukeStatIterator it(STAT_ACTOR);
	while (auto act = it.Next())
	{
		if (!badguy(act)) continue;
		monsters++;
		if (act->spr.cstat == CSTAT_SPRITE_INVISIBLE) hidden++;
	}
	Printf("riginv monsters %d hidden %d actor_tog %d pnum %d weapon %d ammo %d %d\n", monsters, hidden, actor_tog,
		(int)p->pnum, (int)p->curr_weapon, (int)p->ammo_amount[1], (int)p->ammo_amount[p->curr_weapon]);
}
#endif

// Flying the jetpack, and swimming under water, by the view (IOSGame_SoarBy):
// forward looking up rises, looking down sinks; not on Rides Again's
// motorcycle or boat
static float Soar(float fForward)
{
	auto p = getPlayer(myconnectindex);
	auto act = p ? p->GetActor() : nullptr;
	if (!act || act->spr.extra <= 0 || p->OnMotorcycle || p->OnBoat) return 0.f;
	if (!p->jetpack_on && p->psectlotag != ST_2_UNDERWATER) return 0.f;
	return IOSGame_SoarBy(fForward, act->spr.Angles.Pitch.Degrees());
}

// The cheat menu's switches (ios/IOSGame.h: CheatRows). Duke (and NAM,
// WW2GI): noclip, the full map, monsters off, cashman, the third-person
// view; Redneck Rampage the same as its own cheats name them (critters,
// cluck), Rides Again adding drug mode, instadrunk and seasick. Monsters
// off is the game's actor_tog 1 (hidden and harmless); back on, the ones
// it hid are made solid again (as the game's 2 does in a tic) and actor_tog
// is 0 again (2 kept would go on setting every monster's cstat, the new ones
// too, until the app closed). A save keeps the monsters hidden (not
// actor_tog): all of them hidden as the switch hides them reads as on, so a
// save loaded shows the row ON (uCheatSwitchesSaved). Instadrunk off puts back
// the drink Leonard had before it. Forgotten (3: a new level or a loaded
// save), noclip, monsters off and cashman are turned off (the game keeps
// them across levels and loads: not the save's); the full map, the view and
// Leonard's state are the level's or the save's.
enum { SW_NOCLIP, SW_MAP, SW_MONSTERS, SW_CASHMAN, SW_VIEW, SW_DRUGS, SW_DRUNK, SW_SEASICK };

static const IOSTouchCheatRow dukeRows[] = {
	{ "Noclip", "Walk through walls" },
	{ "Full map", "The map shows every area" },
	{ "Monsters off", "Every monster gone (back when off)" },
	{ "Cashman", "USE throws mail about" },
	{ "Third-person view", "See Duke from behind" },
};
static const IOSTouchCheatRow rrRows[] = {
	{ "Noclip", "Walk through walls" },
	{ "Full map", "The map shows every area" },
	{ "Critters off", "Every critter gone (back when off)" },
	{ "Cluck", "USE throws feathers about" },
	{ "Third-person view", "See Leonard from behind" },
	{ "Drug mode", "The world goes strange" },
	{ "Instadrunk", "Leonard stays good and drunk" },
	{ "Seasick", "The view rocks like a boat" },
};

static int CheatRows(const IOSTouchCheatRow** ppRows)
{
	if (!isRR())
	{
		*ppRows = dukeRows;
		return (int)countof(dukeRows);
	}
	*ppRows = rrRows;
	return isRRRA() ? (int)countof(rrRows) : (int)SW_DRUGS;
}

// (every monster about hidden as actor_tog 1 hides it: cstat just
// CSTAT_SPRITE_INVISIBLE; a save keeps that, not actor_tog)
static bool MonstersHidden()
{
	int n = 0;
	DukeStatIterator it(STAT_ACTOR);
	while (auto act = it.Next())
	{
		if (!badguy(act)) continue;
		if (act->spr.cstat != CSTAT_SPRITE_INVISIBLE) return false;
		n++;
	}
	return n > 0;
}

// (back on: the ones hidden made solid again, as actor_tog 2 does in a tic)
static void MonstersBack()
{
	DukeStatIterator it(STAT_ACTOR);
	while (auto act = it.Next())
		if (badguy(act) && act->spr.cstat == CSTAT_SPRITE_INVISIBLE) act->spr.cstat = CSTAT_SPRITE_BLOCK_ALL;
}

static bool CheatSwitchOn(int i)
{
	auto p = getPlayer(myconnectindex);
	if (!p || !p->GetActor()) return false;
	switch (i)
	{
	case SW_NOCLIP: return ud.clipping != 0;
	case SW_MAP: return gFullMap;
	case SW_MONSTERS: return actor_tog == 1 || MonstersHidden();
	case SW_CASHMAN: return ud.cashman != 0;
	case SW_VIEW: return p->over_shoulder_on != 0;
	case SW_DRUGS: return isRRRA() && p->DrugMode != 0;
	case SW_DRUNK: return isRRRA() && p->drink_amt >= 66;
	case SW_SEASICK: return isRRRA() && p->sea_sick_stat != 0;
	}
	return false;
}

static int ownDrink = 0; // (Leonard's own drink before instadrunk)
static bool drunkBySwitch = false; // (ownDrink taken: the switch has him drunk)

static void CheatSwitch(int i, int how)
{
	auto p = getPlayer(myconnectindex);
	if (!p || !p->GetActor()) return;
	if (how == 4) how = 3; // (a level finished or left: as forgotten here)
	if (how == 3)
	{
		if (i == SW_DRUNK) drunkBySwitch = false;
		// (the monsters: the game's state is the new level's or the save's)
		if (i == SW_MONSTERS && actor_tog == 1) actor_tog = 0;
		if (i == SW_NOCLIP || i == SW_CASHMAN) how = 0;
		else return;
	}
	const bool on = how != 0;
	switch (i)
	{
	case SW_NOCLIP: ud.clipping = on; break;
	case SW_MAP: gFullMap = on; break;
	case SW_MONSTERS:
		if (on) actor_tog = 1;
		else if (actor_tog == 1 || MonstersHidden())
		{
			if (actor_tog == 1) actor_tog = 0;
			MonstersBack();
		}
		break;
	case SW_CASHMAN: ud.cashman = on; break;
	case SW_VIEW:
		// (as third_person_view; not on Rides Again's vehicles, which have
		// their own view)
		if (on && !p->over_shoulder_on && !p->OnMotorcycle && !p->OnBoat)
		{
			p->over_shoulder_on = 1;
			cameradist = 0;
			cameraclock = INT_MIN;
		}
		else if (!on) p->over_shoulder_on = 0;
		break;
	case SW_DRUGS: if (isRRRA()) p->DrugMode = on; break;
	case SW_DRUNK:
		// (kept in the drunk range: topped up before it wears off)
		if (!isRRRA()) break;
		// (his own drink kept only the first time: asked again while on,
		// the drink is the switch's, not his)
		if (how == 1 && !drunkBySwitch) { ownDrink = p->drink_amt; drunkBySwitch = true; }
		if (how == 1 || (how == 2 && p->drink_amt < 80)) p->drink_amt = 90;
		else if (!on)
		{
			if (drunkBySwitch) p->drink_amt = ownDrink;
			drunkBySwitch = false;
		}
		break;
	case SW_SEASICK: if (isRRRA()) p->sea_sick_stat = on; break;
	}
}

END_DUKE_NS

const IOSGamePart iosDukePart = { DUKE_NS::Weapons, DUKE_NS::Pick, DUKE_NS::PickTick, DUKE_NS::State, DUKE_NS::FillAmmo, false,
                                  DUKE_NS::Alive, DUKE_NS::GodOn, DUKE_NS::Reset, DUKE_NS::Icon, DUKE_NS::CheatIcon, DUKE_NS::CheatSound,
                                  DUKE_NS::Items, DUKE_NS::ItemIcon, DUKE_NS::ItemPictures, DUKE_NS::CheatSign,
                                  DUKE_NS::CheatSignStyle, 0.f, DUKE_NS::Soar, DUKE_NS::CheatRows,
                                  DUKE_NS::CheatSwitchOn, DUKE_NS::CheatSwitch,
                                  (1u << DUKE_NS::SW_MAP) | (1u << DUKE_NS::SW_MONSTERS) };
