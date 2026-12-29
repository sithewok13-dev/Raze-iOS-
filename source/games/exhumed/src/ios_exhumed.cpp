// Added: the iOS touch controls' part for Exhumed / PowerSlave
// (ios/IOSGame.h): the player's weapons for the weapon wheel, a pick from
// it, the item buttons, the cheat menu's switches and swimming by the view.

#include "ns.h"
#include "build.h"
#include "exhumed.h"
#include "names.h"
#include "engine.h"
#include "player.h"
#include "aistuff.h"
#include "gameinput.h"
#include "sound.h"
#include "sequence.h"
#include "texturemanager.h"
#include "automap.h"
#include "../../../../ios/IOSGame.h"

BEGIN_PS_NS

static void Weapons(IOSTouchWeapons* pw)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor()) return;
	pw->bValid = 1;
	pw->bCanSelect = pPlayer->nHealth > 0 && !pPlayer->bIsMummified;
	pw->iMap = IOSTOUCH_WHEEL_EXHUMED;
	pw->iWanted = pPlayer->nCurrentWeapon;
	for (int w = 0; w < IOSTOUCH_WPN_MAX; w++)
	{
		pw->aiAmmo[w] = pw->aiMaxAmmo[w] = -1;
		if (w >= kMaxWeapons || !(pPlayer->nPlayerWeapons & (1 << w))) continue;
		pw->ulOwned |= 1u << w;
		if (w == kWeaponSword)
		{
			pw->ulReady |= 1u << w;
			continue;
		}
		pw->aiAmmo[w] = pPlayer->nAmmo[w];
		if (pPlayer->nAmmo[w] > 0) pw->ulReady |= 1u << w;
	}
}

static void Pick(int w)
{
	// Exhumed's weapon slots are its weapon numbers + 1
	if (w >= 0 && w < kMaxWeapons) gameInput.SendWeapon(w + 1);
}

static void State(IOSTouchHud* pHud)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor()) return;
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

// The item buttons: the heart (dimmed at full health), scarab, torch, hand,
// eye and Sobek mask, each a count (up to 5), dimmed without the mana it
// takes, glowing while its effect runs
static void Items(IOSTouchItems* pi)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor()) return;
	const bool running[6] = { false, pPlayer->invincibility > 0, pPlayer->nTorch > 0, pPlayer->nDouble > 0, pPlayer->nInvisible > 0,
	                          pPlayer->nMaskAmount > 0 };
	for (int i = 0; i < 6; i++)
	{
		if (pPlayer->items[i] <= 0) continue;
		bool dim = nItemMagic[i] > pPlayer->nMagic;
		if (i == 0 && pPlayer->nHealth >= kMaxHealth) dim = true;
		AddItem(pi, i + 1, IOSTOUCH_ITEM_COUNT, 0, pPlayer->items[i], running[i], dim);
	}
}

// ...their pictures: the status bar's (the item shown on the magic pool:
// the same art as the world pickups), made into larger, cleaner pictures
static bool ItemPictures()
{
	return true;
}

static const char* const* ItemIcon(int iUse)
{
	static const int seqOf[] = { 91, 72, 76, 79, 68, 87 };
	static FString names[6];
	static const char* list[2] = { nullptr, nullptr };
	if (iUse < 1 || iUse > 6) return nullptr;
	auto seq = getSequence("status", seqOf[iUse - 1]);
	if (!seq || seq->frames.Size() == 0) return nullptr;
	auto tex = TexMan.GetGameTexture(seq->getFirstFrameTexture());
	if (!tex) return nullptr;
	names[iUse - 1] = tex->GetName();
	list[0] = names[iUse - 1].GetChars();
	return list;
}

// The cheat's ammo kept full: as the game's own weapons cheat fills it (300)
static void FillAmmo()
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor() || pPlayer->nHealth <= 0) return;
	for (int w = 0; w < kMaxWeapons; w++)
	{
		if ((pPlayer->nPlayerWeapons & (1 << w)) && WeaponInfo[w].d && pPlayer->nAmmo[w] < 300) pPlayer->nAmmo[w] = 300;
	}
}

static bool Alive()
{
	auto pPlayer = getPlayer(myconnectindex);
	return pPlayer && pPlayer->GetActor() && pPlayer->nHealth > 0;
}

// Swimming by the view (IOSGame_SoarBy): forward looking up rises, looking
// down sinks; only under water (on land an up is a jump), not as a mummy
static float Soar(float fForward)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!Alive() || !pPlayer->bUnderwater || pPlayer->bIsMummified) return 0.f;
	return IOSGame_SoarBy(fForward, pPlayer->GetActor()->spr.Angles.Pitch.Degrees());
}

// The cheat menu's switches (ios/IOSGame.h: CheatRows): noclip (slip mode),
// the full map (with the towers, as the sphere cheat), the snake cam, and
// lobolite's lights: the flashes off and the levels lit (the game's
// visibility halved; a loaded game puts it back to normal itself).
// Forgotten (3: a new level or a loaded save), the flashes come back (not
// kept in a save); noclip, the map, the snake cam and the light are the
// level's or the save's.
enum { SW_NOCLIP, SW_MAP, SW_SNAKE, SW_LIGHTS, SW_COUNT };
static const IOSTouchCheatRow psRows[SW_COUNT] = {
	{ "Noclip", "Walk through walls" },
	{ "Full map", "The map shows every area" },
	{ "Snake cam", "Ride along with the cobra staff's snakes" },
	{ "Lights", "The levels lit up, no flashes" },
};

static int CheatRows(const IOSTouchCheatRow** ppRows)
{
	*ppRows = psRows;
	return SW_COUNT;
}

static bool CheatSwitchOn(int i)
{
	switch (i)
	{
	case SW_NOCLIP: return bSlipMode;
	case SW_MAP: return gFullMap;
	case SW_SNAKE: return bSnakeCam;
	case SW_LIGHTS: return !bDoFlashes;
	}
	return false;
}

static void CheatSwitch(int i, int how)
{
	if (how == 4) how = 3; // (a level finished or left: as forgotten here)
	if (how == 3)
	{
		if (i == SW_LIGHTS) bDoFlashes = true;
		return;
	}
	const bool on = how != 0;
	switch (i)
	{
	case SW_NOCLIP: bSlipMode = on; break;
	case SW_MAP:
		gFullMap = on;
		bShowTowers = on;
		break;
	case SW_SNAKE: bSnakeCam = on; break;
	case SW_LIGHTS:
		bDoFlashes = !on;
		g_visibility = on ? 512 : 1024;
		break;
	}
}

static bool GodOn()
{
	auto pPlayer = getPlayer(myconnectindex);
	return pPlayer && pPlayer->invincibility < 0;
}

// The wheel's pictures: the weapon pickups (the alternate HUD's weapon
// icons), the grenades' their ammo's; the machete and the ring of Ra have
// none (their names show)
static const char* const* Icon(int w)
{
	static const char* const list[][2] = {
		{ nullptr }, { "WeaponSpriteMagnum" }, { "WeaponSpriteM60" }, { "WeaponSpriteFlamethrower" }, { "AmmoSpriteGrenade" },
		{ "WeaponSpriteCobra" }, { nullptr },
	};
	return (w >= 0 && w < (int)countof(list) && list[w][0]) ? list[w] : nullptr;
}

// CHEAT: the gold pharaoh mask (tile 590) on a lapis disc, made into the
// whole button with a gold glow (IOSIconLook.cpp); else the drawn ankh
static const char* const* CheatIcon()
{
	return nullptr;
}

static const char* const* CheatSign()
{
	static const char* const list[] = { "#590", nullptr };
	return list;
}

static const IOSIconSignStyle* CheatSignStyle()
{
	static const IOSIconSignStyle mask = { true, 0.0f, 0.0f, 0.0f, 0.86f, { 255, 195, 70 }, { 20, 40, 110 }, 1.0f };
	return &mask;
}

// The game's own fanfare for a special item as the cheat comes on (its
// title screen's sound)
static void CheatSound()
{
	PlayLocalSound(StaticSound[kSoundItemSpecial], 0, false, CHANF_UI);
}

// Ramses' head talking (nFreeze 1: he comes, 2: he talks; the game hides
// its own HUD then): the touch controls hidden, so a tap is the game's
// "any key" that ends his speech and the level, as on the PC (the overlay's
// buttons make no key presses: the player had to wait for the end of the
// text and of the CD track)
static bool InCutscene()
{
	return nFreeze != 0;
}

#ifndef RAZE_IOS
// The Linux test rig's: the player's items, for its log (ITEM)
CCMD(ios_riginv_exhumed)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor()) return;
	FString s;
	for (int i = 0; i < 8; i++) s.AppendFormat(" %d:%d", i, pPlayer->items[i]);
	Printf("riginv item %d health %d%s\n", pPlayer->nItem, pPlayer->nHealth, s.GetChars());
}

// The QA pass's: the player's state in one line (the level, place, health,
// lives, mana, keys, weapons and ammo, the items, the effects running, the
// level's kills and secrets) and the process's memory (VmRSS)
static long RigRSS()
{
	long kb = -1;
	FILE* f = fopen("/proc/self/status", "r");
	if (!f) return -1;
	char line[256];
	while (fgets(line, sizeof(line), f))
		if (!strncmp(line, "VmRSS:", 6)) { kb = atol(line + 6); break; }
	fclose(f);
	return kb;
}

CCMD(ios_rigstate_exhumed)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor())
	{
		Printf("rigstate no player rss %ld kB\n", RigRSS());
		return;
	}
	auto pActor = pPlayer->GetActor();
	FString s;
	s.AppendFormat("rigstate %s pos %.1f %.1f %.1f yaw %.0f sect %d health %d lives %d magic %d keys 0x%x weapons 0x%x cur %d ammo",
	               currentLevel ? currentLevel->labelName.GetChars() : "-", pActor->spr.pos.X, pActor->spr.pos.Y, pActor->spr.pos.Z,
	               pActor->spr.Angles.Yaw.Degrees(), pActor->sector() ? sectindex(pActor->sector()) : -1, pPlayer->nHealth,
	               pPlayer->nLives, pPlayer->nMagic, pPlayer->keys, pPlayer->nPlayerWeapons, pPlayer->nCurrentWeapon);
	for (int w = 0; w < 7; w++) s.AppendFormat(" %d", pPlayer->nAmmo[w]);
	s.AppendFormat(" items");
	for (int i = 0; i < 6; i++) s.AppendFormat(" %d", pPlayer->items[i]);
	// in its sector or not (noclip can walk out of the map, the sector kept)
	s.AppendFormat(" inside %d", pActor->sector() ? inside(pActor->spr.pos.X, pActor->spr.pos.Y, pActor->sector()) : -1);
	s.AppendFormat(" inv %d double %d invis %d torch %d mask %d air %d water %d mummy %d snakecam %d kills %d/%d secrets %d/%d rss %ld kB\n",
	               pPlayer->invincibility, pPlayer->nDouble, pPlayer->nInvisible, pPlayer->nTorch, pPlayer->nMaskAmount, pPlayer->nAir,
	               pPlayer->bUnderwater, pPlayer->bIsMummified, nSnakeCam, Level.kills.got, Level.kills.max, Level.secrets.got, Level.secrets.max,
	               RigRSS());
	Printf("%s", s.GetChars());
}

// ...the actors by status (900 + n are the pickups of type n, as in
// doPlayerItemPickups: 45-48 the keys, 59 a checkpoint scarab, 60 the golden
// sarcophagus that ends the level): "ios_riglist_exhumed" counts each status
// in use, "ios_riglist_exhumed <stat>" lists where its actors are
CCMD(ios_riglist_exhumed)
{
	if (argv.argc() < 2)
	{
		FString s = "riglist";
		int total = 0;
		for (int st = 0; st < MAXSTATUS; st++)
		{
			int n = 0;
			ExhumedStatIterator it(st);
			while (it.Next()) n++;
			if (n) s.AppendFormat(" %d:%d", st, n);
			total += n;
		}
		Printf("%s total %d\n", s.GetChars(), total);
		return;
	}
	const int st = atoi(argv[1]);
	if (st < 0 || st >= MAXSTATUS) return;
	ExhumedStatIterator it(st);
	int k = 0;
	while (auto act = it.Next())
	{
		Printf("riglist %d #%d pos %.1f %.1f %.1f sect %d pic %d\n", st, k++, act->spr.pos.X, act->spr.pos.Y, act->spr.pos.Z,
		       act->sector() ? sectindex(act->sector()) : -1, act->spr.picnum);
	}
	if (!k) Printf("riglist %d none\n", st);
}

// ...and the player put onto the n-th actor of a status (default the
// first): "ios_riggo_exhumed 960" goes to the level's exit; a pickup is
// picked up as the game would at the next tic. With a third argument the
// player stands that many units short of it, facing it (to try a door or a
// switch by hand)
CCMD(ios_riggo_exhumed)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (argv.argc() < 2 || !pPlayer || !pPlayer->GetActor() || gamestate != GS_LEVEL) return;
	const int st = atoi(argv[1]);
	const int want = argv.argc() > 2 ? atoi(argv[2]) : 0;
	if (st < 0 || st >= MAXSTATUS) return;
	ExhumedStatIterator it(st);
	int k = 0;
	while (auto act = it.Next())
	{
		if (k++ != want) continue;
		auto pActor = pPlayer->GetActor();
		DVector3 pos = act->spr.pos;
		if (argv.argc() > 3)
		{
			const double back = atof(argv[3]);
			pos.XY() -= pActor->spr.Angles.Yaw.ToVector() * back;
		}
		pos.Z = act->sector()->floorz - pPlayer->nStandHeight;
		SetActor(pActor, pos);
		pActor->backuploc();
		pPlayer->pPlayerViewSect = pActor->sector();
		Printf("riggo %d #%d to %.1f %.1f %.1f sect %d\n", st, want, pos.X, pos.Y, pos.Z, sectindex(pActor->sector()));
		return;
	}
	Printf("riggo %d #%d: none\n", st, want);
}

// ...a fight by script: "ios_rigfoe_exhumed" counts the live monsters
// (statuses 98-125 with health, blocking) and turns the player to the
// nearest one he can see (the game's own aim does the rest), printing its
// status, health and distance; "ios_rigfoe_exhumed list" lists them all
int IOSRig_QueenHealth(DExhumedActor* act);
CCMD(ios_rigfoe_exhumed)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor() || gamestate != GS_LEVEL) return;
	auto pActor = pPlayer->GetActor();
	const bool list = argv.argc() > 1 && !stricmp(argv[1], "list");
	DVector3 eye = pActor->spr.pos.plusZ(pActor->viewzoffset);
	DExhumedActor* best = nullptr;
	double bestd = 1e30;
	int alive = 0, seen = 0;
	for (int st = 98; st <= 125; st++)
	{
		ExhumedStatIterator it(st);
		while (auto act = it.Next())
		{
			const int health = st == 121 ? IOSRig_QueenHealth(act) : act->nHealth;
			if (health <= 0 || !(act->spr.cstat & CSTAT_SPRITE_BLOCK_ALL) || !act->sector()) continue;
			alive++;
			const double d = (act->spr.pos.XY() - pActor->spr.pos.XY()).Length();
			const bool vis = cansee(eye, pActor->sector(), act->spr.pos.plusZ(-GetActorHeight(act) / 2), act->sector());
			if (vis) seen++;
			if (list) Printf("rigfoe stat %d health %d dist %.0f %s\n", st, health, d, vis ? "seen" : "hidden");
			if (vis && d < bestd) { bestd = d; best = act; }
		}
	}
	if (best)
	{
		pActor->spr.Angles.Yaw = (best->spr.pos.XY() - pActor->spr.pos.XY()).Angle();
		pActor->backupang();
		Printf("rigfoe alive %d seen %d: facing stat %d health %d dist %.0f; you %d\n", alive, seen, best->spr.statnum, best->spr.statnum == 121 ? IOSRig_QueenHealth(best) : best->nHealth, bestd, pPlayer->nHealth);
	}
	else Printf("rigfoe alive %d seen 0; you %d\n", alive, pPlayer->nHealth);
}

// ...the player hurt by script: "ios_righurt_exhumed <damage>" (as a hit
// from nobody); "ios_righurt_exhumed seq" prints the frame counts of the
// player's sequences in his current sequence file (an empty one crashes
// doPlayerActionSequence)
CCMD(ios_righurt_exhumed)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (argv.argc() < 2 || !pPlayer || !pPlayer->GetActor() || gamestate != GS_LEVEL) return;
	auto pActor = pPlayer->GetActor();
	if (!stricmp(argv[1], "seq"))
	{
		static const int ids[] = { 18, 0, 9, 27, 63, 72, 54, 45, 54, 81, 90, 99, 108, 8, 0, 139, 117, 119, 120, 121, 122 };
		FString str;
		for (int a = 0; a < 21; a++) str.AppendFormat(" %d:%u", a, getSequence(pActor->nSeqFile, ids[a])->frames.Size());
		Printf("righurt seqfile %s action %d frame %d mummy %d:%s\n", pActor->nSeqFile.GetChars(), pActor->nAction, pActor->nFrame, pPlayer->bIsMummified, str.GetChars());
		return;
	}
	if (!stricmp(argv[1], "heal"))
	{
		if (pPlayer->nHealth > 0) pPlayer->nHealth = 800;
		return;
	}
	runlist_DamageEnemy(pActor, nullptr, atoi(argv[1]));
	Printf("righurt %d: health %d action %d seqfile %s\n", atoi(argv[1]), pPlayer->nHealth, pActor->nAction, pActor->nSeqFile.GetChars());
}

// ...the level's exits: the sectors whose floor calls Ramses' head (flag
// 0x8000: stepping on it ends the level after his speech) and the golden
// sarcophagus (pickup status 960); "ios_rigexit_exhumed go [n]" puts the
// player in the n-th Ramses sector (its first wall's corner nudged in)
CCMD(ios_rigexit_exhumed)
{
	TArray<int> ramses;
	for (auto& sect : sector)
		if (sect.Flag & 0x8000) ramses.Push(sectindex(&sect));
	int sarc = 0;
	{
		ExhumedStatIterator it(960);
		while (it.Next()) sarc++;
	}
	FString s;
	for (auto i : ramses) s.AppendFormat(" %d", i);
	Printf("rigexit %s ramses %d:%s sarcophagus %d\n", currentLevel ? currentLevel->labelName.GetChars() : "-", ramses.Size(),
	       s.GetChars(), sarc);
	auto pPlayer = getPlayer(myconnectindex);
	if (argv.argc() < 2 || strcmp(argv[1], "go") || !pPlayer || !pPlayer->GetActor() || gamestate != GS_LEVEL) return;
	const unsigned n = argv.argc() > 2 ? atoi(argv[2]) : 0;
	if (n >= ramses.Size()) return;
	auto pSect = &sector[ramses[n]];
	// the middle of the sector's walls (a good guess for a plain room)
	DVector2 c(0, 0);
	for (auto& wal : pSect->walls) c += wal.pos;
	c /= (double)pSect->walls.Size();
	auto pActor = pPlayer->GetActor();
	SetActor(pActor, DVector3(c, pSect->floorz - pPlayer->nStandHeight));
	pActor->backuploc();
	pPlayer->pPlayerViewSect = pActor->sector();
	Printf("rigexit go sect %d -> in sect %d\n", ramses[n], sectindex(pActor->sector()));
}

// ...the sectors with a flag (0x2000 under water, 0x4000 lava): "ios_rigsect_exhumed
// 2000" lists them, "ios_rigsect_exhumed 2000 go n" puts the player in the n-th
// (in the middle of its walls, half way up)
CCMD(ios_rigsect_exhumed)
{
	if (argv.argc() < 2) return;
	const int flag = (int)strtol(argv[1], nullptr, 16);
	TArray<int> found;
	for (auto& sect : sector)
		if (sect.Flag & flag) found.Push(sectindex(&sect));
	FString s;
	for (unsigned k = 0; k < found.Size() && k < 40; k++) s.AppendFormat(" %d", found[k]);
	Printf("rigsect 0x%x: %d:%s\n", flag, found.Size(), s.GetChars());
	auto pPlayer = getPlayer(myconnectindex);
	if (argv.argc() < 4 || strcmp(argv[2], "go") || !pPlayer || !pPlayer->GetActor() || gamestate != GS_LEVEL) return;
	const unsigned n = atoi(argv[3]);
	if (n >= found.Size()) return;
	auto pSect = &sector[found[n]];
	DVector2 c(0, 0);
	for (auto& wal : pSect->walls) c += wal.pos;
	c /= (double)pSect->walls.Size();
	auto pActor = pPlayer->GetActor();
	SetActor(pActor, DVector3(c, (pSect->floorz + pSect->ceilingz) * 0.5));
	pActor->backuploc();
	pPlayer->pPlayerViewSect = pActor->sector();
	Printf("rigsect go %d -> in sect %d\n", found[n], sectindex(pActor->sector()));
}

// ...the energy towers of the last level (status 406) damaged as a shot
// would, enough to blow each up: "ios_rigtowers_exhumed [n]" the first n
// still standing (default all); the last one starts the finale
CCMD(ios_rigtowers_exhumed)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor() || gamestate != GS_LEVEL) return;
	int n = argv.argc() > 1 ? atoi(argv[1]) : 1000;
	TArray<DExhumedActor*> towers;
	ExhumedStatIterator it(406);
	while (auto act = it.Next())
		if (act->spr.intangle > 0) towers.Push(act);
	Printf("rigtowers %d standing\n", towers.Size());
	for (auto act : towers)
	{
		if (n-- <= 0) break;
		lasthit = act->spr.pos;
		lasthitsect = act->sector();
		runlist_DamageEnemy(act, pPlayer->GetActor(), 4 * 1024);
	}
}

// ...the player made a mummy, as a mummy's spell does (its bullet hitting the
// player: SetNewWeapon(kWeaponMummified)); the game turns him back itself
CCMD(ios_rigmummy_exhumed)
{
	auto pPlayer = getPlayer(myconnectindex);
	if (!pPlayer || !pPlayer->GetActor() || gamestate != GS_LEVEL) return;
	// as the mummy's spell does (bullet.cpp): mummified at once, the
	// weapon change (and the mummy's sequences) following
	pPlayer->bIsMummified = true;
	SetNewWeapon(pPlayer, kWeaponMummified);
	Printf("rigmummy %d weapon %d\n", pPlayer->bIsMummified, pPlayer->nCurrentWeapon);
}
#endif

END_PS_NS

const IOSGamePart iosExhumedPart = { PS_NS::Weapons, PS_NS::Pick, nullptr, PS_NS::State, PS_NS::FillAmmo, true,
                                     PS_NS::Alive, PS_NS::GodOn, nullptr, PS_NS::Icon, PS_NS::CheatIcon, PS_NS::CheatSound,
                                     PS_NS::Items, PS_NS::ItemIcon, PS_NS::ItemPictures, PS_NS::CheatSign,
                                     PS_NS::CheatSignStyle, 0.35f, PS_NS::Soar, PS_NS::CheatRows, PS_NS::CheatSwitchOn,
                                     PS_NS::CheatSwitch, (1u << PS_NS::SW_NOCLIP) | (1u << PS_NS::SW_MAP) | (1u << PS_NS::SW_SNAKE),
                                     PS_NS::InCutscene };
