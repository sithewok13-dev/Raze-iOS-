// Added: the Linux test rig's level tour for Duke Nukem 3D (and Redneck
// Rampage, which shares this code): what a level holds and a way round it
// without playing it by hand. Rig only (not in the app).
//
//   ios_rigtour_duke info              the level, its counts, the memory
//   ios_rigtour_duke list <kind>       every key / exit / secret / enemy / item / spawner
//   ios_rigtour_duke goto <kind> <n> [distance]
//                                      the player put at the n-th of them
//                                      (onto a key or an item: it is picked
//                                      up; before an exit switch, facing it,
//                                      so a USE presses it; into a sector)
//   ios_rigtour_duke trigger <lotag>   what a switch or touchplate of that lotag does
//   ios_rigtour_duke count <class>     how many of a class, and where
//   ios_rigtour_duke killall           every enemy dies (the game's own damage)
//   ios_rigtour_duke exit              the level's normal exit taken now

#ifndef RAZE_IOS
#include <stdio.h>

BEGIN_DUKE_NS

static long RigRssKb()
{
	FILE* f = fopen("/proc/self/status", "r");
	if (!f) return -1;
	char line[256];
	long kb = -1;
	while (fgets(line, sizeof(line), f))
		if (!strncmp(line, "VmRSS:", 6)) { kb = atol(line + 6); break; }
	fclose(f);
	return kb;
}

enum { TOUR_KEY, TOUR_EXIT, TOUR_SECRET, TOUR_ENEMY, TOUR_ITEM, TOUR_SPAWNER, TOUR_KINDS };
static const char* const tourKinds[TOUR_KINDS] = { "key", "exit", "secret", "enemy", "item", "spawner" };

struct TourThing
{
	DDukeActor* act;     // a sprite, or
	sectortype* sect;    // a sector, or
	walltype* wal;       // a wall
	FString what;
};

static bool IsClass(DDukeActor* act, const char* name)
{
	auto cls = PClass::FindActor(name);
	return cls && act->IsKindOf(cls);
}

static TArray<int> tourSecrets;

static void TourCollect(int kind, TArray<TourThing>& out)
{
	out.Clear();
	if (kind == TOUR_SECRET)
	{
		// (a found secret's lotag is cleared: the ones seen by info or list
		// stay in the list, so its numbers don't move)
		for (auto& sect : sector)
			if (sect.lotag == 32767 && tourSecrets.Find(sectindex(&sect)) == tourSecrets.Size()) tourSecrets.Push(sectindex(&sect));
		for (auto i : tourSecrets)
			if (i < (int)sector.Size())
				out.Push({ nullptr, &sector[i], nullptr, FStringf("secret sector %d%s", i, sector[i].lotag == 32767 ? "" : " (found)") });
	}
	if (kind == TOUR_EXIT)
	{
		for (auto& sect : sector)
		{
			if (kind == TOUR_EXIT && (sect.lotag == -1 || sect.lotag == -2))
				out.Push({ nullptr, &sect, nullptr, FStringf("exit sector %d (lotag %d)", sectindex(&sect), sect.lotag) });
		}
	}
	if (kind == TOUR_EXIT)
		for (auto& wal : wall)
			if (wal.lotag == -1) out.Push({ nullptr, nullptr, &wal, FStringf("exit wall %d", wallindex(&wal)) });
	DukeSpriteIterator it;
	while (auto act = it.Next())
	{
		if (act->spr.statnum >= MAXSTATUS) continue;
		const char* cls = act->GetClass()->TypeName.GetChars();
		switch (kind)
		{
		case TOUR_KEY:
			if (IsClass(act, "DukeAccessCard") || IsClass(act, "RedneckKey"))
				out.Push({ act, nullptr, nullptr, FStringf("%s pal %d stat %d z %.0f", cls, act->spr.pal, act->spr.statnum, act->spr.pos.Z) });
			break;
		case TOUR_EXIT:
			if (IsClass(act, "DukeNukeButton"))
				out.Push({ act, nullptr, nullptr, FStringf("%s pal %d lotag %d%s", cls, act->spr.pal, act->spr.lotag, act->spr.pal ? " (secret exit)" : "") });
			else if (act->spr.lotag == -1 && (act->spr.cstat & CSTAT_SPRITE_ALIGNMENT_WALL) && act->spr.statnum != STAT_PLAYER)
				out.Push({ act, nullptr, nullptr, FStringf("exit switch %s", cls) });
			break;
		case TOUR_ENEMY:
			if (badguy(act) && (act->spr.statnum == STAT_ACTOR || act->spr.statnum == STAT_ZOMBIEACTOR) && act->spr.extra > 0)
				out.Push({ act, nullptr, nullptr, FStringf("%s hp %d scale %.2f", cls, act->spr.extra, act->spr.scale.X) });
			break;
		case TOUR_SPAWNER:
			// (what comes later: monsters, a boss, made by a switch or a touchplate of its lotag)
			if (IsClass(act, "DukeRespawnController"))
			{
				auto tex = TexMan.GetGameTexture(tileGetTextureID(act->spr.hitag));
				out.Push({ act, nullptr, nullptr, FStringf("spawner lotag %d makes %s (tile %d)", act->spr.lotag, tex ? tex->GetName().GetChars() : "-", act->spr.hitag) });
			}
			break;
		case TOUR_ITEM:
			if (IsClass(act, "DukeItemBase") && !IsClass(act, "DukeAccessCard"))
				out.Push({ act, nullptr, nullptr, FString(cls) });
			break;
		}
	}
}

static double tourDist = 0; // (goto's own distance, 0 the default)

static sectortype* tourNear = nullptr; // (the sector to look from: the thing's own)

static DVector3 TourPlace(const TourThing& t, DAngle* face)
{
	*face = nullAngle;
	tourNear = t.sect ? t.sect : t.wal ? t.wal->sectorp() : t.act ? t.act->sector() : nullptr;
	if (t.sect)
	{
		DVector2 c(0, 0);
		for (auto& wal : t.sect->walls) c += wal.pos;
		c /= max(1, (int)t.sect->walls.Size());
		if (inside(c.X, c.Y, t.sect) != 1)
		{
			// (not convex: a point just inside one of its walls)
			for (auto& wal : t.sect->walls)
			{
				const DVector2 d = (wal.point2Wall()->pos - wal.pos);
				if (d.Length() < 40) continue;
				const DVector2 p = (wal.pos + wal.point2Wall()->pos) * 0.5 + DVector2(-d.Y, d.X).Unit() * 16;
				if (inside(p.X, p.Y, t.sect) == 1) { c = p; break; }
				const DVector2 q = (wal.pos + wal.point2Wall()->pos) * 0.5 - DVector2(-d.Y, d.X).Unit() * 16;
				if (inside(q.X, q.Y, t.sect) == 1) { c = q; break; }
			}
		}
		return DVector3(c, t.sect->floorz);
	}
	if (t.wal)
	{
		// in front of the wall's middle (walls run with their sector on the right)
		const DVector2 mid = (t.wal->pos + t.wal->point2Wall()->pos) * 0.5;
		const DVector2 d = (t.wal->point2Wall()->pos - t.wal->pos).Unit();
		const DVector2 in(d.Y, -d.X);
		const DVector2 at = mid + in * (tourDist > 0 ? tourDist : 32);
		*face = (mid - at).Angle();
		auto s = t.wal->sectorp();
		return DVector3(at, s->floorz);
	}
	auto act = t.act;
	if (act->spr.cstat & CSTAT_SPRITE_ALIGNMENT_WALL)
	{
		// a wall sprite: 32 units out from its face, looking at it
		const DVector2 out = act->spr.Angles.Yaw.ToVector();
		// (a negative distance: from behind it, for one that faces the other way)
		const DVector2 at = act->spr.pos.XY() + out * (tourDist != 0 ? tourDist : 32);
		*face = (act->spr.pos.XY() - at).Angle();
		return DVector3(at, act->sector()->floorz);
	}
	if (badguy(act))
	{
		// up to 256 units from it where it can be seen, looking at it: the
		// first of 16 directions round it, longest first
		const double want = tourDist > 0 ? tourDist : 256;
		const DVector3 eye = act->spr.pos.plusZ(-32);
		for (double d = want; d >= 48; d *= 0.5)
			for (int k = 0; k < 16; k++)
			{
				const DAngle a = act->spr.Angles.Yaw + DAngle::fromDeg(k * 22.5);
				const DVector2 at = act->spr.pos.XY() + a.ToVector() * d;
				auto s = act->sector();
				updatesector(at, &s);
				if (!s) continue;
				const DVector3 from(at, getflorzofslopeptr(s, at.X, at.Y) - 40);
				if (from.Z < getceilzofslopeptr(s, at.X, at.Y) + 8) continue;
				// not on a moving floor (lotag 31): the game crushes the
				// player there while it moves, god mode or not
				if (s->lotag == 31) continue;
				// room to stand: the game kills a player it can't push clear
				// of the walls (squeezed), god mode or not
				{
					DVector3 test(at, from.Z);
					auto ts = s;
					if (pushmove(test, &ts, 10.25, 4, 4, CLIPMASK0) < 0) continue;
				}
				if (!cansee(from, s, eye, act->sector())) continue;
				*face = (act->spr.pos.XY() - at).Angle();
				return DVector3(at, s->floorz);
			}
		*face = nullAngle;
		return DVector3(act->spr.pos.XY(), act->sector()->floorz);
	}
	return DVector3(act->spr.pos.XY(), act->sector()->floorz);
}

static void TourGoto(DDukePlayer* p, const DVector3& at, DAngle face, bool turn)
{
	auto pact = p->GetActor();
	auto sect = tourNear ? tourNear : p->cursector;
	updatesector(at.XY(), &sect);
	if (!sect) { Printf("rigtour goto: no sector there\n"); return; }
	if (sect->lotag == 31 && ud.clipping == 0)
	{
		// (a moving floor: the game crushes the player there while it moves)
		Printf("rigtour goto: sector %d is a moving floor, not moved\n", sectindex(sect));
		return;
	}
	// room to stand (the game kills a player it can't push clear of the
	// walls, god mode or not): else the nearest place 8-32 units off that has it
	DVector2 xy = at.XY();
	auto Room = [&](DVector2 v, sectortype* s) {
		DVector3 test(v, getflorzofslopeptr(s, v.X, v.Y) - 1);
		return pushmove(test, test.Z + pact->viewzoffset, &s, 10.25, 4, 4, CLIPMASK0) >= 0;
	};
	if (ud.clipping == 0 && !Room(xy, sect))
	{
		bool found = false;
		for (double d = 8; d <= 32 && !found; d += 8)
			for (int k = 0; k < 8 && !found; k++)
			{
				DVector2 v = at.XY() + DAngle::fromDeg(k * 45.).ToVector() * d;
				auto s2 = sect;
				updatesector(v, &s2);
				if (s2 && s2->lotag != 31 && Room(v, s2)) { xy = v; sect = s2; found = true; }
			}
		Printf("rigtour goto: no room to stand there%s\n", found ? ", moved a little" : ", not moved");
		if (!found) return;
	}
	const double floorz2 = getflorzofslopeptr(sect, xy.X, xy.Y);
	pact->spr.pos = DVector3(xy, floorz2 - 1);
	ChangeActorSect(pact, sect);
	p->cursector = sect;
	if (turn) pact->spr.Angles.Yaw = face;
	pact->spr.Angles.Pitch = nullAngle;
	pact->backuploc();
	pact->backupang(); // (USE looks along the previous angle)
	p->vel.Zero();
	Printf("rigtour at %.1f %.1f %.1f sector %d (lotag %d) yaw %.1f\n", pact->spr.pos.X, pact->spr.pos.Y, pact->spr.pos.Z, sectindex(sect), (int)sect->lotag,
		pact->spr.Angles.Yaw.Degrees());
}

CCMD(ios_rigtour_duke)
{
	auto p = getPlayer(myconnectindex);
	if (!p || !p->GetActor() || argv.argc() < 2) return;
	const char* sub = argv[1];
	if (!stricmp(sub, "info") || !stricmp(sub, "list"))
	{
		static MapRecord* level = nullptr;
		static int loads = -1;
		if (level != currentLevel || sector.Size() != (unsigned)loads) tourSecrets.Clear();
		level = currentLevel;
		loads = sector.Size();
	}
	if (!stricmp(sub, "info"))
	{
		int counts[TOUR_KINDS];
		TArray<TourThing> things;
		for (int k = 0; k < TOUR_KINDS; k++) { TourCollect(k, things); counts[k] = things.Size(); }
		int sprites = 0;
		DukeSpriteIterator it;
		while (it.Next()) sprites++;
		Printf("rigtour info level %s sectors %d walls %d sprites %d keys %d exits %d secrets %d (found %d of %d) enemies %d (kills %d of %d) items %d health %d access %d rss %ld kB\n",
			currentLevel ? currentLevel->labelName.GetChars() : "-", (int)sector.Size(), (int)wall.Size(), sprites,
			counts[TOUR_KEY], counts[TOUR_EXIT], Level.secrets.max - Level.secrets.got, Level.secrets.got, Level.secrets.max, counts[TOUR_ENEMY],
			Level.kills.got, Level.kills.max, counts[TOUR_ITEM], p->GetActor()->spr.extra, p->got_access, RigRssKb());
		return;
	}
	if (!stricmp(sub, "probe"))
	{
		// what a USE would find now: the neartag as checksectors does it
		auto pact = p->GetActor();
		HitInfo near;
		neartag(pact->getPosWithOffsetZ(), pact->sector(), pact->PrevAngles.Yaw, near, 80., NT_Lotag);
		walltype* hw = nullptr;
		const double dist = hitawall(p, &hw);
		Printf("rigtour probe yaw %.1f prev %.1f sprite %s wall %d sector %d; hitawall %d at %.1f; blocking %d\n", pact->spr.Angles.Yaw.Degrees(),
			pact->PrevAngles.Yaw.Degrees(), near.actor() ? near.actor()->GetClass()->TypeName.GetChars() : "-",
			near.hitWall ? wallindex(near.hitWall) : -1, near.hitSector ? sectindex(near.hitSector) : -1, hw ? wallindex(hw) : -1, dist,
			(int)(hw && hw->overtexture.isValid()));
		return;
	}
	if (!stricmp(sub, "faceawall"))
	{
		// turned to the nearest plain wall in front (for a trip mine)
		auto pact = p->GetActor();
		double best = 1e9;
		DAngle bestA = pact->spr.Angles.Yaw;
		for (int k = 0; k < 32; k++)
		{
			pact->spr.Angles.Yaw = DAngle::fromDeg(k * 11.25);
			walltype* hw = nullptr;
			const double d = hitawall(p, &hw);
			if (hw && !(hw->cstat & CSTAT_WALL_MASKED) && d < best) { best = d; bestA = pact->spr.Angles.Yaw; }
		}
		pact->spr.Angles.Yaw = bestA;
		pact->backupang();
		Printf("rigtour faceawall yaw %.1f dist %.1f\n", bestA.Degrees(), best);
		return;
	}
	if (!stricmp(sub, "rss"))
	{
		Printf("rigtour rss %ld kB level %s\n", RigRssKb(), currentLevel ? currentLevel->labelName.GetChars() : "-");
		return;
	}
	if (!stricmp(sub, "killall"))
	{
		TArray<TourThing> things;
		TourCollect(TOUR_ENEMY, things);
		int n = 0;
		for (auto& t : things)
		{
			auto act = t.act;
			if (!act || act->ObjectFlags & OF_EuthanizeMe) continue;
			if (act->spr.statnum == STAT_ZOMBIEACTOR) ChangeActorStat(act, STAT_ACTOR); // (asleep: woken first, as seeing the player does)
			// the way a shot does it: the hit recorded, the CON's or ZScript's
			// own death runs at its next tic
			act->attackertype = PClass::FindActor("DukeRadiusExplosion");
			act->hitextra = act->spr.extra + 1000;
			act->SetHitOwner(p->GetActor());
			n++;
		}
		Printf("rigtour killall %d\n", n);
		return;
	}
	if (!stricmp(sub, "nudge") && argv.argc() >= 5)
	{
		// moved sideways (right of the view) and forward, and turned (degrees)
		auto pact = p->GetActor();
		const DAngle yaw = pact->spr.Angles.Yaw;
		const DVector2 fwd = yaw.ToVector(), right(-fwd.Y, fwd.X);
		const DVector2 xy = pact->spr.pos.XY() + right * -atof(argv[2]) + fwd * atof(argv[3]);
		auto sect = pact->sector();
		updatesector(xy, &sect);
		if (sect) { pact->spr.pos.SetXY(xy); ChangeActorSect(pact, sect); p->cursector = sect; }
		pact->spr.Angles.Yaw = yaw + DAngle::fromDeg(atof(argv[4]));
		pact->backuploc();
		pact->backupang();
		Printf("rigtour nudge to %.1f %.1f yaw %.1f\n", pact->spr.pos.X, pact->spr.pos.Y, pact->spr.Angles.Yaw.Degrees());
		return;
	}
	if ((!stricmp(sub, "door") || !stricmp(sub, "lift")) && argv.argc() >= 3)
	{
		// "door n": the player put 64 units in front of the n-th door (by its sector's lotag), on a
		// side whose floor is level with it, facing it: USE opens it, the stick walks through.
		// "lift n": the player put in the middle of the n-th lift. Lists how many there are.
		const bool bDoor = !stricmp(sub, "door");
		static const int doors[] = { 9, 20, 21, 22, 25, 26, 29 }, lifts[] = { 15, 16, 17, 18, 19 };
		TArray<sectortype*> list;
		for (auto& sec : sector)
		{
			const int lt = sec.lotag & 0x7fff;
			bool take = false;
			if (bDoor) { for (int d : doors) if (lt == d) take = true; }
			else { for (int d : lifts) if (lt == d) take = true; }
			if (take) list.Push(&sec);
		}
		const unsigned n = (unsigned)atoi(argv[2]);
		if (n >= list.Size()) { Printf("rigtour %s: %d in all, none %d\n", sub, list.Size(), n); return; }
		auto d = list[n];
		if (!bDoor)
		{
			DVector2 c(0, 0);
			for (auto& w : d->walls) c += w.pos;
			c /= max((int)d->walls.Size(), 1);
			Printf("rigtour lift %d of %d: sector %d lotag %d hitag %d floor %.1f\n", n, list.Size(), sectindex(d), (int)d->lotag, (int)d->hitag, d->floorz);
			TourGoto(p, DVector3(c, d->floorz), p->GetActor()->spr.Angles.Yaw, false);
			return;
		}
		for (auto& w : d->walls)
		{
			if (!w.twoSided()) continue;
			auto o = w.nextSector();
			if (fabs(o->floorz - d->floorz) > 24 && fabs(o->floorz - d->ceilingz) > 24) continue;
			const DVector2 mid = w.pos + w.delta() * 0.5;
			const DVector2 normal = DVector2(w.delta().Y, -w.delta().X).Unit();
			DVector2 at;
			sectortype* s2 = nullptr;
			for (double side : { 1., -1. })
			{
				at = mid + normal * (64 * side);
				s2 = o;
				updatesector(at, &s2);
				if (s2 && s2 != d && fabs(s2->floorz - o->floorz) < 24) break;
				s2 = nullptr;
			}
			if (!s2) continue;
			Printf("rigtour door %d of %d: sector %d lotag %d hitag %d, from sector %d\n", n, list.Size(), sectindex(d), (int)d->lotag, (int)d->hitag, sectindex(s2));
			TourGoto(p, DVector3(at, s2->floorz), (mid - at).Angle(), true);
			return;
		}
		Printf("rigtour door %d: no side to stand on (sector %d lotag %d floor %.0f ceiling %.0f:", n, sectindex(d), (int)d->lotag, d->floorz, d->ceilingz);
		for (auto& w : d->walls) if (w.twoSided()) Printf(" %d/%.0f", sectindex(w.nextSector()), w.nextSector()->floorz);
		Printf(")\n");
		return;
	}
	if (!stricmp(sub, "aim"))
	{
		// the player turned toward the nearest living enemy (within 3000 units), for a real fight
		TArray<TourThing> things;
		TourCollect(TOUR_ENEMY, things);
		auto pact = p->GetActor();
		DDukeActor* best = nullptr;
		double bestd = 3000;
		for (auto& t : things)
		{
			if (!t.act || t.act->spr.extra <= 0 || (t.act->ObjectFlags & OF_EuthanizeMe)) continue;
			const double d = (t.act->spr.pos.XY() - pact->spr.pos.XY()).Length();
			if (d < bestd) { bestd = d; best = t.act; }
		}
		if (!best) { Printf("rigtour aim: none near\n"); return; }
		const DVector2 dv = best->spr.pos.XY() - pact->spr.pos.XY();
		pact->spr.Angles.Yaw = dv.Angle();
		const double dz = (best->spr.pos.Z - 24) - pact->getOffsetZ();
		pact->spr.Angles.Pitch = DAngle::fromDeg(clamp(atan2(dz, max(bestd, 1.)) * (180. / pi::pi()), -45., 45.));
		pact->backupang();
		Printf("rigtour aim %s hp %d at %.0f units\n", best->GetClass()->TypeName.GetChars(), best->spr.extra, bestd);
		return;
	}
	if (!stricmp(sub, "onto") && argv.argc() >= 3)
	{
		// the player put exactly where the n-th enemy is (no checks): a
		// shooter at distance 0
		TArray<TourThing> things;
		TourCollect(TOUR_ENEMY, things);
		const unsigned n = (unsigned)atoi(argv[2]);
		if (n >= things.Size()) { Printf("rigtour onto: none\n"); return; }
		auto act = things[n].act;
		auto pact = p->GetActor();
		pact->spr.pos = DVector3(act->spr.pos.XY(), act->spr.pos.Z - 1);
		ChangeActorSect(pact, act->sector());
		p->cursector = act->sector();
		pact->backuploc();
		p->vel.Zero();
		Printf("rigtour onto %s at %.1f %.1f\n", act->GetClass()->TypeName.GetChars(), act->spr.pos.X, act->spr.pos.Y);
		return;
	}
	if (!stricmp(sub, "count") && argv.argc() >= 3)
	{
		// sprites of a class (and its subclasses) now: count, and the first few
		auto cls = PClass::FindActor(argv[2]);
		int n = 0;
		FString first;
		DukeSpriteIterator it;
		while (auto act = it.Next())
		{
			if (!cls || !act->IsKindOf(cls)) continue;
			if (n++ < (argv.argc() >= 4 ? 1000 : 4)) first.AppendFormat(" [%.0f %.0f %.0f scale %.2f stat %d extra %d sector %d lotag %d hitag %d]", act->spr.pos.X, act->spr.pos.Y, act->spr.pos.Z,
				act->spr.scale.X, act->spr.statnum, act->spr.extra, sectindex(act->sector()), act->spr.lotag, act->spr.hitag);
		}
		Printf("rigtour count %s %d%s\n", argv[2], n, first.GetChars());
		return;
	}
	if (!stricmp(sub, "trigger") && argv.argc() >= 3)
	{
		// what a switch or a touchplate of that lotag does (respawns, activators, master switches)
		const int lo = atoi(argv[2]);
		operaterespawns(lo);
		operateactivators(lo, p);
		operatemasterswitches(lo);
		Printf("rigtour trigger %d\n", lo);
		return;
	}
	if (!stricmp(sub, "exit"))
	{
		setnextmap(false);
		Printf("rigtour exit\n");
		return;
	}
	int kind = -1;
	if (argv.argc() >= 3)
		for (int k = 0; k < TOUR_KINDS; k++) if (!stricmp(argv[2], tourKinds[k])) kind = k;
	if (kind < 0) { Printf("rigtour: kind is key, exit, secret, enemy or item\n"); return; }
	TArray<TourThing> things;
	TourCollect(kind, things);
	if (!stricmp(sub, "list"))
	{
		for (unsigned i = 0; i < things.Size(); i++)
		{
			DAngle face;
			const DVector3 at = TourPlace(things[i], &face);
			Printf("rigtour %s %u: %s at %.0f %.0f %.0f\n", tourKinds[kind], i, things[i].what.GetChars(), at.X, at.Y, at.Z);
		}
		Printf("rigtour %s: %u\n", tourKinds[kind], things.Size());
		return;
	}
	if (!stricmp(sub, "goto"))
	{
		const unsigned n = argv.argc() >= 4 ? (unsigned)atoi(argv[3]) : 0;
		if (n >= things.Size()) { Printf("rigtour goto %s %u: none\n", tourKinds[kind], n); return; }
		tourDist = argv.argc() >= 5 ? atof(argv[4]) : 0;
		DAngle face;
		const DVector3 at = TourPlace(things[n], &face);
		tourDist = 0;
		Printf("rigtour goto %s %u: %s\n", tourKinds[kind], n, things[n].what.GetChars());
		TourGoto(p, at, face, kind == TOUR_EXIT || kind == TOUR_ENEMY);
		return;
	}
}

END_DUKE_NS
#endif
