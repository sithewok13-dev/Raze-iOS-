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
	sectortype* big = nullptr; // ("big": the widest underwater sector, room to swim)
	if (argv.argc() > 1 && !stricmp(argv[1], "big"))
	{
		double best = 0;
		for (auto& sect : sector)
		{
			if (sect.lotag != ST_2_UNDERWATER) continue;
			DVector2 lo(1e9, 1e9), hi(-1e9, -1e9);
			for (auto& wal : sect.walls) { lo.X = min(lo.X, wal.pos.X); lo.Y = min(lo.Y, wal.pos.Y); hi.X = max(hi.X, wal.pos.X); hi.Y = max(hi.Y, wal.pos.Y); }
			const double a = (hi.X - lo.X) * (hi.Y - lo.Y) * min(sect.floorz - sect.ceilingz, 256.);
			if (a > best) { best = a; big = &sect; }
		}
		if (!big) { Printf("rigwater none\n"); return; }
	}
	for (auto& sect : sector)
	{
		if (big ? &sect != big : (sect.lotag != ST_2_UNDERWATER || k++ < want)) continue;
		DVector2 c(0, 0);
		for (auto& wal : sect.walls) c += wal.pos;
		c /= max(1, (int)sect.walls.Size());
		const double z = (sect.floorz + sect.ceilingz) * 0.5;
		act->spr.pos = DVector3(c, z);
		ChangeActorSect(act, &sect);
		p->cursector = &sect;
		act->backuploc();
		Printf("rigwater sector %d at %.1f %.1f %.1f (floor %.0f ceiling %.0f)\n", sectindex(&sect), c.X, c.Y, z, sect.floorz, sect.ceilingz);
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
	Printf("riginv cursector %d sector %d (lotag %d) action %s god %d icon %d health %d firstaid %d steroids %d holoduke %d (on %d) jetpack %d (on %d) heat %d (on %d) scuba %d boots %d drink %d view %d\n",
		p->insector() ? sectindex(p->cursector) : -1, p->GetActor()->insector() ? sectindex(p->GetActor()->sector()) : -1, p->GetActor()->insector() ? (int)p->GetActor()->sector()->lotag : 0,
		p->GetActor()->curAction ? p->GetActor()->curAction->name.GetChars() : "-", (int)ud.god, (int)p->inven_icon, (int)p->GetActor()->spr.extra, (int)p->firstaid_amount, (int)p->steroids_amount, (int)p->holoduke_amount,
		p->holoduke_on != nullptr, (int)p->jetpack_amount, (int)p->jetpack_on, (int)p->heat_amount, (int)p->heat_on, (int)p->scuba_amount,
		(int)p->boot_amount, (int)p->drink_amt, (int)p->over_shoulder_on);
	if (isRRRA()) // (Added: Rides Again's vehicles, the gut and the sea sickness)
		Printf("riginv ra moto %d boat %d speed %.1f onground %d gut %d seasick %d sector lotag %d\n", (int)p->OnMotorcycle, (int)p->OnBoat,
			p->MotoSpeed, (int)p->MotoOnGround, (int)p->eat, (int)p->sea_sick_stat, p->cursector ? (int)p->cursector->lotag : -1);
	int monsters = 0, hidden = 0;
	DukeStatIterator it(STAT_ACTOR);
	while (auto act = it.Next())
	{
		if (!badguy(act)) continue;
		monsters++;
		if (act->spr.cstat == CSTAT_SPRITE_INVISIBLE)
		{
			hidden++;
			Printf("riginv hidden %s extra %d ai %s action %s\n", act->GetClass()->TypeName.GetChars(), (int)act->spr.extra, act->curAI.GetChars(),
				act->curAction ? act->curAction->name.GetChars() : "-");
		}
	}
	Printf("riginv monsters %d hidden %d actor_tog %d pnum %d weapon %d ammo %d %d\n", monsters, hidden, actor_tog,
		(int)p->pnum, (int)p->curr_weapon, (int)p->ammo_amount[1], (int)p->ammo_amount[p->curr_weapon]);
}

// The Linux test rig's level tour (the QA pass): what a level holds, and the
// player put in front of one of them, facing it, to press USE or look.
// ios_rigtour_duke list: counts of switches, exits, secrets, keys, locks,
// monsters, items, and each switch's / exit's place
// ios_rigtour_duke go <switch|exit|secret|key|monster|item> <n>
namespace {
struct RigThing { walltype* wal; DDukeActor* act; sectortype* sect; };
}
static bool RigIsSwitchTex(FTextureID t) { return ::switches[GetExtInfo(t).switchindex].type != SwitchDef::None; }
static bool RigClassHas(DDukeActor* a, const char* s) { return strcasestr(a->GetClass()->TypeName.GetChars(), s) != nullptr; } // (any case: RedneckBubbaelvis)

static void RigCollect(const char* kind, TArray<RigThing>& out)
{
	const bool sw = !strcmp(kind, "switch"), ex = !strcmp(kind, "exit");
	if (sw || ex)
	{
		for (auto& wal : wall)
		{
			if (wal.lotag == 0 || !(RigIsSwitchTex(wal.walltexture) || RigIsSwitchTex(wal.overtexture))) continue;
			if (ex && wal.lotag != -1 && !(isRRRA() && wal.hitag == 10001)) continue; // (10001: see the sprites' below)
			out.Push({ &wal, nullptr, wal.sectorp() });
		}
	}
	if (!strcmp(kind, "secret") || ex)
	{
		for (auto& sect : sector) if (sect.lotag == (ex ? -1 : 32767)) out.Push({ nullptr, nullptr, &sect });
	}
	DukeSpriteIterator it;
	while (auto a = it.Next())
	{
		if (!a->insector()) continue; // (gone)
		bool take = false;
		if (sw) take = a->spr.lotag != 0 && RigIsSwitchTex(a->spr.spritetexture());
		else if (ex)
		{
			// the exit switch or sprite; RR: Bubba, smacked with the crowbar
			// (BUBBA.CON's smackbubba), and the touch plates that bring him
			// (a respawn controller whose hitag is Bubba, the plate's lotag)
			// (not the piano's notes: lotag -1 too, but only a tune), the
			// nuke button (the hand that presses it: endoflevel)
			take = (a->spr.lotag == -1 && !RigClassHas(a, "MusicNotes") && (RigIsSwitchTex(a->spr.spritetexture()) || (a->spr.cstat & CSTAT_SPRITE_ALIGNMENT_WALL)))
				|| ((RigClassHas(a, "BubbaStand") || RigClassHas(a, "BubbaElvis")) && a->spr.pal != 105 /* FakeBubba (BUBBA.CON) */)
				|| RigClassHas(a, "NukeButton")
				|| (isRRRA() && a->spr.hitag == 10001 && RigIsSwitchTex(a->spr.spritetexture())); // (Rides Again's E2L2: the switch that brings Bubba, activators 668)
			if (!take && RigClassHas(a, "TouchPlate"))
			{
				DukeSpriteIterator it2;
				while (auto b = it2.Next())
					if (RigClassHas(b, "RespawnController") && b->spr.lotag == a->spr.lotag && (b->spr.hitag == 4504 /* BUBBASTAND */ || (isRRRA() && b->spr.hitag == 4770 /* BUBBAELVIS */))) take = true;
			}
		}
		else if (!strcmp(kind, "key")) take = (RigClassHas(a, "Doorkey") || RigClassHas(a, "AccessCard")) && a->spr.scale.X != 0;
		else if (!strcmp(kind, "monster")) take = (a->spr.statnum == STAT_ACTOR || a->spr.statnum == STAT_ZOMBIEACTOR) && badguy(a);
		else if (!strcmp(kind, "item")) take = a->spr.statnum != STAT_PLAYER && a->spr.scale.X != 0 && a->GetClass()->IsDescendantOf(PClass::FindClass("DukeItemBase"));
		else if (!strncmp(kind, "C:", 2)) take = RigClassHas(a, kind + 2) && a->spr.scale.X != 0 && (!badguy(a) || a->spr.extra > 0); // ("C:Name": by class, alive)
		else if (!strcmp(kind, "bubba")) take = (RigClassHas(a, "BubbaStand") || RigClassHas(a, "BubbaElvis")) && a->spr.pal != 105;
		else if (!strcmp(kind, "boss")) take = (RigClassHas(a, "Boss") || (RigClassHas(a, "Vixen") && a->spr.pal == 34 /* QUEEN: her death ends the game */)) && badguy(a) && a->spr.scale.X != 0;
		else if (!strcmp(kind, "vehicle")) take = (RigClassHas(a, "RedneckEmptyBike") || RigClassHas(a, "RedneckEmptyBoat")) && a->spr.scale.X != 0;
		if (take) out.Push({ nullptr, a, a->sector() });
	}
}

CCMD(ios_rigtour_duke)
{
	auto p = getPlayer(myconnectindex);
	auto pact = p ? p->GetActor() : nullptr;
	if (!pact || argv.argc() < 2) return;
	if (!stricmp(argv[1], "list"))
	{
		static const char* const kinds[] = { "switch", "exit", "secret", "key", "monster", "item", "vehicle", "boss" };
		FString s;
		for (auto k : kinds) { TArray<RigThing> t; RigCollect(k, t); s.AppendFormat(" %s %d", k, t.Size()); }
		Printf("rigtour %s:%s secrets found %d of %d, kills %d of %d\n", currentLevel ? currentLevel->labelName.GetChars() : "-", s.GetChars(),
			Level.secrets.got, Level.secrets.max, Level.kills.got, Level.kills.max);
		if (argv.argc() > 2)
		{
			TArray<RigThing> t;
			RigCollect(argv[2], t);
			for (unsigned i = 0; i < t.Size(); i++)
			{
				auto& r = t[i];
				if (r.wal) Printf("rigtour %s %u: wall %d lotag %d hitag %d tex %s at %.0f %.0f\n", argv[2], i, wallindex(r.wal), r.wal->lotag, r.wal->hitag,
					TexMan.GetGameTexture(RigIsSwitchTex(r.wal->walltexture) ? r.wal->walltexture : r.wal->overtexture)->GetName().GetChars(), r.wal->pos.X, r.wal->pos.Y);
				else if (r.act) Printf("rigtour %s %u: %s lotag %d hitag %d pal %d at %.0f %.0f %.0f\n", argv[2], i, r.act->GetClass()->TypeName.GetChars(),
					r.act->spr.lotag, r.act->spr.hitag, r.act->spr.pal, r.act->spr.pos.X, r.act->spr.pos.Y, r.act->spr.pos.Z);
				else Printf("rigtour %s %u: sector %d\n", argv[2], i, sectindex(r.sect));
			}
		}
		return;
	}
	if (!stricmp(argv[1], "state"))
	{
		// a fingerprint of what switches and doors move: the sectors' heights
		// and the walls' and sprites' pictures, and how many animate now
		uint64_t h = 1469598103934665603ull;
		auto mix = [&](uint64_t v) { h = (h ^ v) * 1099511628211ull; };
		for (auto& sect : sector) { mix((int64_t)(sect.floorz * 16)); mix((int64_t)(sect.ceilingz * 16)); mix(sect.lotag); }
		for (auto& wal : wall) { mix(wal.walltexture.GetIndex()); mix(wal.overtexture.GetIndex()); mix((int64_t)(wal.pos.X * 16)); mix((int64_t)(wal.pos.Y * 16)); }
		int moving = 0;
		DukeStatIterator it(STAT_EFFECTOR);
		while (auto a = it.Next()) if (a->temp_data[0]) moving++;
		FString am;
		for (int w = 0; w < MAX_WEAPONS; w++) am.AppendFormat(" %d:%s%d", w, p->gotweapon[w] ? "" : "-", (int)p->ammo_amount[w]);
		Printf("rigtour ammo%s\n", am.GetChars());
		Printf("rigtour state %016llx animating %d effectors busy %d sector %d health %d weapon %d level %s\n", (unsigned long long)h, (int)animates.Size(), moving, p->insector() ? sectindex(p->cursector) : -1,
			pact->spr.extra, p->curr_weapon, currentLevel ? currentLevel->labelName.GetChars() : "-");
		return;
	}
	if (!stricmp(argv[1], "transports"))
	{
		// the sector teleporters (SE 7): place, partner, on-floor flag, hold, sector lotag
		DukeStatIterator it(STAT_TRANSPORT);
		while (auto a = it.Next())
		{
			auto o = a->GetOwner();
			if (argv.argc() > 2 && sectindex(a->sector()) != atoi(argv[2])) continue;
			Printf("rigtour transport sector %d lotag %d hitag %d z %.1f floor %.1f onfloor %d counter %d owner %s sector %d\n", sectindex(a->sector()), a->sector()->lotag,
				a->spr.hitag, a->spr.pos.Z, a->sector()->floorz, a->temp_data[4], a->counter, o == a ? "self" : o ? "other" : "none", o ? sectindex(o->sector()) : -1);
		}
		return;
	}
	if (!stricmp(argv[1], "walls"))
	{
		for (auto& wal : wall) if (wal.lotag) Printf("rigtour wall %d lotag %d hitag %d tex %s/%s sw %d/%d n %u\n", wallindex(&wal), wal.lotag, wal.hitag,
			TexMan.GetGameTexture(wal.walltexture)->GetName().GetChars(), TexMan.GetGameTexture(wal.overtexture)->GetName().GetChars(),
			GetExtInfo(wal.walltexture).switchindex, GetExtInfo(wal.overtexture).switchindex, ::switches.Size());
		for (auto& sect : sector) if (sect.lotag < 0 || sect.lotag > 40) Printf("rigtour sector %d lotag %d hitag %d\n", sectindex(&sect), sect.lotag, sect.hitag);
		DukeSpriteIterator it;
		while (auto a = it.Next()) if (a->spr.lotag < 0 || GetExtInfo(a->spr.spritetexture()).switchindex) Printf("rigtour sprite %s tex %s lotag %d hitag %d cstat %x stat %d sw %d\n", a->GetClass()->TypeName.GetChars(),
			TexMan.GetGameTexture(a->spr.spritetexture())->GetName().GetChars(), a->spr.lotag, a->spr.hitag, (int)a->spr.cstat, a->spr.statnum, GetExtInfo(a->spr.spritetexture()).switchindex);
		return;
	}
	if (!stricmp(argv[1], "look") && argv.argc() >= 4)
	{
		// the n-th thing's picture now (a switch flips its picture when used)
		// and the doors and lifts moving now (the game's animates)
		TArray<RigThing> t;
		RigCollect(argv[2], t);
		const unsigned n = atoi(argv[3]);
		if (n >= t.Size()) return;
		auto& r = t[n];
		FTextureID tex = r.wal ? (RigIsSwitchTex(r.wal->walltexture) ? r.wal->walltexture : r.wal->overtexture) : r.act ? r.act->spr.spritetexture() : FNullTextureID();
		Printf("rigtour look %s %u: tex %s animating %d", argv[2], n, tex.isValid() ? TexMan.GetGameTexture(tex)->GetName().GetChars() : "-", (int)animates.Size());
		if (r.act) Printf(" health %d stat %d cstat %x ang %.0f", (int)r.act->spr.extra, (int)r.act->spr.statnum, (int)r.act->spr.cstat, r.act->spr.Angles.Yaw.Degrees()); // (Added: a monster's health, to see a boss go down)
		Printf("\n");
		return;
	}
	if (!stricmp(argv[1], "sect") && argv.argc() >= 3)
	{
		// a sector's heights and tags, and whether the player's place is in it
		const int i = atoi(argv[2]);
		if (i < 0 || i >= (int)sector.Size()) return;
		auto sc = &sector[i];
		Printf("rigtour sect %d: floor %.1f ceil %.1f lotag %d hitag %d walls %d first %d player inside %d (player sector %d, z %.1f)\n", i,
			sc->floorz, sc->ceilingz, sc->lotag, sc->hitag, sc->walls.Size(), wallindex(&sc->walls[0]),
			inside(pact->spr.pos.X, pact->spr.pos.Y, sc), sectindex(p->cursector), pact->spr.pos.Z);
		return;
	}
	if (!stricmp(argv[1], "onto") && argv.argc() >= 4)
	{
		// onto <kind> <n>: the player put on the thing's own x and y, where it
		// is now (a shot at distance 0: the weapons' scripts divide by it)
		TArray<RigThing> t;
		RigCollect(argv[2], t);
		const unsigned n = atoi(argv[3]);
		if (n >= t.Size() || !t[n].act) { Printf("rigtour onto %s %u: none\n", argv[2], n); return; }
		auto a = t[n].act;
		if (p->newOwner) clearcamera(p);
		pact->spr.pos = DVector3(a->spr.pos.XY(), getflorzofslopeptr(a->sector(), a->spr.pos.X, a->spr.pos.Y));
		ChangeActorSect(pact, a->sector());
		p->cursector = a->sector();
		pact->backuploc();
		Printf("rigtour onto %s %u: %s at %.1f %.1f\n", argv[2], n, a->GetClass()->TypeName.GetChars(), a->spr.pos.X, a->spr.pos.Y);
		return;
	}
	if (!stricmp(argv[1], "goto") && argv.argc() >= 5)
	{
		// goto x y yaw [z]: a place by its numbers, facing yaw (degrees), in
		// the sector at height z if given: to open a door first
		const DVector2 at(atof(argv[2]), atof(argv[3]));
		sectortype* sc = p->cursector;
		if (argv.argc() >= 6) updatesectorz(DVector3(at, atof(argv[5])), &sc); // (a height: decks over decks)
		else updatesector(at, &sc);
		if (!sc) { Printf("rigtour goto: no sector there\n"); return; }
		if (p->newOwner) clearcamera(p);
		pact->spr.pos = DVector3(at, getflorzofslopeptr(sc, at.X, at.Y));
		pact->spr.Angles.Yaw = DAngle::fromDeg(atof(argv[4]));
		pact->spr.Angles.Pitch = nullAngle;
		ChangeActorSect(pact, sc);
		p->cursector = sc;
		pact->backuploc();
		Printf("rigtour goto %.0f %.0f: sector %d\n", at.X, at.Y, sectindex(sc));
		return;
	}
	if (stricmp(argv[1], "go") || argv.argc() < 4) return;
	TArray<RigThing> t;
	RigCollect(argv[2], t);
	const unsigned n = atoi(argv[3]);
	if (n >= t.Size()) { Printf("rigtour go %s %u: none (of %u)\n", argv[2], n, t.Size()); return; }
	auto& r = t[n];
	if (p->newOwner) clearcamera(p); // (looking through a security camera: the game puts the player back each tic)
	DVector2 target, at;
	sectortype* sect = r.sect;
	if (r.wal)
	{
		// in front of the wall's middle, on its own sector's side
		target = (r.wal->pos + r.wal->point2Wall()->pos) * 0.5;
		const DVector2 d = r.wal->point2Wall()->pos - r.wal->pos;
		DVector2 nrm = DVector2(d.Y, -d.X).Unit();
		at = target + nrm * 40;
		if (!inside(at.X, at.Y, sect)) at = target - nrm * 40;
	}
	else if (r.act)
	{
		// a place 64-160 units off (its own angle first: a wall sprite faces out
		// of its wall), in any sector whose floor is near the thing's (up to 24
		// above it, up to 64 below: a switch on a ledge is reached up to) and
		// that sees it, to walk up to it from there
		target = r.act->spr.pos.XY();
		at = target;
		const double tz = getflorzofslopeptr(sect, target.X, target.Y);
		bool found = RigClassHas(r.act, "TouchPlate"); // (a plate: stand on it)
		const double d0 = RigClassHas(r.act, "Bubba") ? 40 : 64; // (Bubba: in the crowbar's reach)
		// (a wall sprite's middle can lie just behind its wall: seen from 8 in front of it)
		DVector2 aim = target;
		sectortype* aimsect = sect;
		if (r.act->spr.cstat & CSTAT_SPRITE_ALIGNMENT_WALL)
		{
			aim = target + r.act->spr.Angles.Yaw.ToVector() * 8;
			updatesector(aim, &aimsect);
			if (!aimsect) { aim = target; aimsect = sect; }
		}
		for (double d = d0; d <= 160 && !found; d += 32)
			for (int k = 0; k < 8 && !found; k++)
			{
				const DVector2 a = target + (r.act->spr.Angles.Yaw + DAngle::fromDeg(45. * k)).ToVector() * d;
				sectortype* s2 = sect;
				updatesector(a, &s2);
				const bool v = argv.argc() > 4; // ("go <kind> <n> v": why each place was refused)
				if (!s2 || !inside(a.X, a.Y, s2)) { if (v) Printf("rigtour place %.0f %.0f: no sector\n", a.X, a.Y); continue; }
				const double fz = getflorzofslopeptr(s2, a.X, a.Y);
				if (tz - fz > 24 || fz - tz > 64 || s2->ceilingz > fz - 48) { if (v) Printf("rigtour place %.0f %.0f: sector %d floor %.0f (thing's %.0f) ceiling %.0f\n", a.X, a.Y, sectindex(s2), fz, tz, s2->ceilingz); continue; }
				if (!cansee(DVector3(a, fz - gs.playerheight), s2, DVector3(aim, min(tz, r.act->spr.pos.Z) - 16), aimsect)) { if (v) Printf("rigtour place %.0f %.0f: can't see it\n", a.X, a.Y); continue; }
				at = a; sect = s2; found = true;
			}
	}
	else
	{
		// the walls' middle if that's inside, else just inside one of its walls
		DVector2 c(0, 0);
		for (auto& wal : sect->walls) c += wal.pos;
		at = c / max(1, (int)sect->walls.Size());
		for (unsigned k = 0; k < sect->walls.Size() && !inside(at.X, at.Y, sect); k++)
		{
			auto& wal = sect->walls[k];
			const DVector2 mid = (wal.pos + wal.point2Wall()->pos) * 0.5, d = wal.point2Wall()->pos - wal.pos;
			for (double off : { 24., 12., 4. })
			{
				const DVector2 nrm = DVector2(d.Y, -d.X).Unit() * off;
				if (inside(mid.X + nrm.X, mid.Y + nrm.Y, sect)) { at = mid + nrm; break; }
				if (inside(mid.X - nrm.X, mid.Y - nrm.Y, sect)) { at = mid - nrm; break; }
			}
		}
		target = at;
		target.X += 16;
		if (!stricmp(argv[2], "exit"))
		{
			// an exit sector: just outside it, facing in, to walk in (as the
			// player does: the exit then comes in the same tic, before a sector
			// teleporter in it can move the player, gameloop.cpp's order)
			for (auto& wal : sect->walls)
			{
				auto ns = wal.nextSector();
				if (!ns) continue;
				const DVector2 mid = (wal.pos + wal.point2Wall()->pos) * 0.5, d = wal.point2Wall()->pos - wal.pos;
				const DVector2 nrm = DVector2(d.Y, -d.X).Unit() * 32;
				const DVector2 out = inside(mid.X + nrm.X, mid.Y + nrm.Y, ns) ? mid + nrm : mid - nrm, in = mid * 2 - out;
				if (!inside(out.X, out.Y, ns) || !inside(in.X, in.Y, sect)) continue;
				if (getflorzofslopeptr(sect, in.X, in.Y) < getflorzofslopeptr(ns, out.X, out.Y) - 16) continue; // (a step up the player can't walk)
				at = out; target = in; sect = ns;
				break;
			}
		}
	}
	// (standing on the floor: the actor's place is the feet)
	const double dz = 0;
	pact->spr.pos = DVector3(at, getflorzofslopeptr(sect, at.X, at.Y) + dz);
	pact->spr.Angles.Yaw = (target - at).Angle();
	pact->spr.Angles.Pitch = nullAngle;
	ChangeActorSect(pact, sect);
	p->cursector = sect;
	pact->backuploc();
	if (!stricmp(argv[2], "exit") && sect == r.sect && sect->lotag == -1)
	{
		// a sealed exit sector (a pit dropped into through a sector
		// teleporter, E1L6): the exit as the player's arrival there gives it,
		// in the same tic (gameloop.cpp: the teleporters move first)
		Printf("rigtour go %s %u: in the exit sector, checksectors now\n", argv[2], n);
		fi.checksectors(p);
	}
	if (!stricmp(argv[2], "secret") && sect == r.sect && sect->lotag == 32767)
	{
		// the arrival in the secret's sector, in the same tic: a narrow one
		// (a strip in a doorway, Route 66's Flea Market) is crossed while
		// walking, but a player put down in it is pushed out of its walls
		// into the next sector before the game looks
		Printf("rigtour go %s %u: in the secret's sector, checksectors now\n", argv[2], n);
		fi.checksectors(p);
	}
	Printf("rigtour go %s %u: at %.0f %.0f %.0f sector %d facing %.0f %.0f\n", argv[2], n, at.X, at.Y, pact->spr.pos.Z, sectindex(sect), target.X, target.Y);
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

// (the monsters the game hides by itself, which tell nothing: the dead,
// and LizTroopers hiding (AITROOPHIDE: invisible until the player is near))
static bool HiddenByGame(DDukeActor* act)
{
	static const FName hide("AITROOPHIDE");
	return act->spr.extra <= 0 || act->curAI == hide;
}

// (every other monster about hidden as actor_tog 1 hides it: cstat just
// CSTAT_SPRITE_INVISIBLE; a save keeps that, not actor_tog)
static bool MonstersHidden()
{
	int n = 0;
	DukeStatIterator it(STAT_ACTOR);
	while (auto act = it.Next())
	{
		if (!badguy(act) || HiddenByGame(act)) continue;
		if (act->spr.cstat != CSTAT_SPRITE_INVISIBLE) return false;
		n++;
	}
	return n > 0;
}

// (back on: the ones hidden made solid again, as actor_tog 2 does in a tic;
// the game's own hidden ones left as they are)
static void MonstersBack()
{
	DukeStatIterator it(STAT_ACTOR);
	while (auto act = it.Next())
		if (badguy(act) && !HiddenByGame(act) && act->spr.cstat == CSTAT_SPRITE_INVISIBLE) act->spr.cstat = CSTAT_SPRITE_BLOCK_ALL;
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
