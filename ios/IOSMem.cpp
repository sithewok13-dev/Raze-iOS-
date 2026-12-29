// Added: memory counters for the app and the Linux rig.
//
// ios_mem [label]: one line with the process's memory (on iOS its
// phys_footprint, what iOS kills apps by, and what it says is left; on
// Linux the resident size and its peak), the C heap in use, the ZScript
// objects (the GC's bytes) and the engine's own counts: textures known,
// hardware textures alive (any backend), buffers alive, the OpenGL ES
// textures' and buffers' bytes, the sounds loaded. IOS_MemLine gives the
// same line to the log (each level start, and the 5 s perf log).

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <atomic>
#include <SDL.h>
#ifdef __linux__
#include <malloc.h>
#endif
#ifdef __APPLE__
#include <malloc/malloc.h>
#endif

#include "c_dispatch.h"
#include "c_cvars.h"
#include "printf.h"
#include "texturemanager.h"
#include "hw_ihwtexture.h"
#include "buffers.h"
#include "dobjgc.h"
#include "s_soundinternal.h"
#include "i_time.h"
#include "IOSMem.h"

int64_t IOS_GLESTextureBytes();	// (gles_hwtexture.cpp)
int64_t IOS_GLESBufferBytes();	// (gles_buffers.cpp)
int64_t IOS_VulkanTextureBytes();	// (vk_hwtexture.cpp)
bool IOS_VulkanMemory(int64_t* pAllocBytes, int64_t* pBlockBytes, int* pAllocs);	// (vk_renderdevice.cpp)

#ifdef RAZE_IOS
extern "C" void IOS_MemFootprint(int64_t* pFootprint, int64_t* pAvailable, int64_t* pPeak);	// (i_ios.mm)
#endif

static const double MB = 1024.0 * 1024.0;

int64_t IOS_TextureBytes()
{
	return IOS_GLESTextureBytes() + IOS_VulkanTextureBytes();	// (one of them is 0)
}

void IOS_MemSample(IOSMemSample* p)
{
	memset(p, 0, sizeof(*p));
#ifdef RAZE_IOS
	IOS_MemFootprint(&p->iResident, &p->iAvailable, &p->iPeak);
#elif defined(__linux__)
	FILE* f = fopen("/proc/self/status", "r");
	if (f)
	{
		char line[256];
		long kb;
		while (fgets(line, sizeof(line), f))
		{
			if (sscanf(line, "VmRSS: %ld", &kb) == 1) p->iResident = (int64_t)kb * 1024;
			else if (sscanf(line, "VmHWM: %ld", &kb) == 1) p->iPeak = (int64_t)kb * 1024;
		}
		fclose(f);
	}
	p->iAvailable = -1;
#endif
#if defined(__linux__) && defined(__GLIBC__) && (__GLIBC__ > 2 || __GLIBC_MINOR__ >= 33)
	struct mallinfo2 mi = mallinfo2();
	p->iHeap = (int64_t)mi.uordblks + (int64_t)mi.hblkhd;	// (in use: the arenas' and the mmapped blocks)
#elif defined(__APPLE__)
	malloc_statistics_t st;
	malloc_zone_statistics(nullptr, &st);
	p->iHeap = (int64_t)st.size_in_use;
#endif
	p->iGC = (int64_t)GC::AllocBytes;
	p->ctTextures = TexMan.NumTextures();
	p->ctHWTextures = IHardwareTexture::iosLiveCount;
	p->ctBuffers = IBuffer::iosLiveCount;
	p->iGLESTextureBytes = IOS_GLESTextureBytes();
	p->iGLESBufferBytes = IOS_GLESBufferBytes();
	p->bVulkan = IOS_VulkanMemory(&p->iVkAllocBytes, &p->iVkBlockBytes, &p->ctVkAllocs);
	p->iTextureBytes = IOS_TextureBytes();
	if (soundEngine)
	{
		const unsigned n = soundEngine->GetNumSounds();
		for (unsigned i = 0; i < n; i++)
		{
			auto sfx = soundEngine->GetSfx(FSoundID::fromInt(i));
			if (sfx && sfx->data.isValid()) p->ctSoundsLoaded++;
		}
	}
}

void IOS_MemLine(char* str, int cb)
{
	IOSMemSample s;
	IOS_MemSample(&s);
	char avail[32] = "";
	if (s.iAvailable >= 0) snprintf(avail, sizeof(avail), " (%.0f MB left)", s.iAvailable / MB);
	char gpu[96];
	if (s.bVulkan) snprintf(gpu, sizeof(gpu), "vulkan %.1f MB in %d (blocks %.1f MB; textures %.1f MB)", s.iVkAllocBytes / MB, s.ctVkAllocs, s.iVkBlockBytes / MB, s.iTextureBytes / MB);
	else snprintf(gpu, sizeof(gpu), "gles textures %.1f MB, buffers %.1f MB", s.iGLESTextureBytes / MB, s.iGLESBufferBytes / MB);
	snprintf(str, cb, "memory %.1f MB%s, peak %.1f, heap %.1f, m_alloc %.1f, textures %d, hw %d, buffers %d, %s, sounds %d",
		s.iResident / MB, avail, s.iPeak / MB, s.iHeap / MB, s.iGC / MB, s.ctTextures, s.ctHWTextures,
		s.ctBuffers, gpu, s.ctSoundsLoaded);
}

// ios_mem [label]: the line, in the console (and stdout on the rig)
CCMD(ios_mem)
{
	char line[400];
	IOS_MemLine(line, sizeof(line));
	Printf("ios_mem %s: %s\n", argv.argc() > 1 ? argv[1] : "-", line);
}

// The hardware textures' budget, in MB (0: none): over it, every texture is
// dropped as a level is set up (precache.cpp) and made again as drawn. On
// the phone also when iOS says less than ios_memlow MB is left for the app,
// whatever the textures take.
CVAR(Int, ios_texbudget, 256, CVAR_ARCHIVE | CVAR_GLOBALCONFIG)
CVAR(Int, ios_memlow, 768, CVAR_ARCHIVE | CVAR_GLOBALCONFIG)
// textures past this in a level (made as drawn, after the precache stopped
// at the budget) are all dropped; 0: never
CVAR(Int, ios_texmax, 1024, CVAR_ARCHIVE | CVAR_GLOBALCONFIG)

// Every hardware texture dropped: TexMan.FlushAll drops each texture's own
// (its Base layer), not its other layers' (the brightmaps, made in memory,
// not in TexMan), which stayed for the run, more with each level: all of them
static void IOS_FlushTextures()
{
	TexMan.FlushAll();
	TArray<FTexture*> layers;
	for (int i = TexMan.NumTextures() - 1; i >= 0; i--)
	{
		auto g = TexMan.GameByIndex(i);
		if (!g) continue;
		g->GetLayers(layers);
		for (auto t : layers) t->CleanHardwareTextures();
	}
}

void IOS_TexturesOverBudget(const char* why)
{
	if (ios_texbudget <= 0) return;
	const int64_t bytes = IOS_TextureBytes();
	const bool bOver = bytes > (int64_t)ios_texbudget * 1024 * 1024;
	int64_t avail = -1;
#ifdef RAZE_IOS
	int64_t foot, peak;
	IOS_MemFootprint(&foot, &avail, &peak);
#endif
	const bool bLow = avail >= 0 && avail < (int64_t)ios_memlow * 1024 * 1024;
	if (!bOver && !(bLow && bytes > 16 * 1024 * 1024)) return;
	const int before = IHardwareTexture::iosLiveCount;
	IOS_FlushTextures();
	Printf(PRINT_NONOTIFY, "iOS: textures %s at %s (%.1f MB, budget %d MB, %.0f MB left): all dropped, %d -> %d hardware textures, %.1f MB\n",
		bOver ? "over the budget" : "dropped, memory low", why, bytes / MB, (int)ios_texbudget, avail >= 0 ? avail / MB : -1.0,
		before, IHardwareTexture::iosLiveCount, IOS_TextureBytes() / MB);
}

// The precache stops making textures past the budget (core/precache.cpp)
bool IOS_PrecacheFull()
{
	return ios_texbudget > 0 && IOS_TextureBytes() > (int64_t)ios_texbudget * 1024 * 1024;
}

// ios_memflush: drop every texture now (as over the budget), to try it at
// any moment on the rig
CCMD(ios_memflush)
{
	const int64_t bytes = IOS_TextureBytes();
	const int before = IHardwareTexture::iosLiveCount;
	IOS_FlushTextures();
	Printf("ios_memflush: %d -> %d hardware textures, %.1f -> %.1f MB\n", before, IHardwareTexture::iosLiveCount, bytes / MB, IOS_TextureBytes() / MB);
}

// iOS's memory warning (SDL_APP_LOWMEMORY, from applicationDidReceiveMemory-
// Warning): taken note of as it comes (it can come inside a wait or a load),
// acted on at the next frame, between the tics and the drawing: every
// hardware texture dropped (made again as drawn), the ZScript garbage
// collected and, on iOS, the freed heap handed back to the system. At most
// once in 10 s (each costs the textures' making again).
static std::atomic<int> iosLowMemory { 0 };

static int SDLCALL IOS_LowMemoryWatch(void*, SDL_Event* ev)
{
	if (ev->type == SDL_APP_LOWMEMORY) iosLowMemory = 1;
	return 0;
}

// After a drop in a level: the next 5 s of frames (the textures made again
// as they're drawn): the longest frame, the frames over 50 ms and their time
static uint64_t iosRefillEnd, iosRefillPrev, iosRefillMax, iosRefillSlowMs;
static int iosRefillSlow, iosDrops;
static uint64_t iosLastDrop;

static void IOS_RefillStart(uint64_t now)
{
	iosRefillEnd = now + 5000;
	iosRefillPrev = now;
	iosRefillMax = iosRefillSlowMs = 0;
	iosRefillSlow = 0;
}

static void IOS_RefillFrame(uint64_t now)
{
	if (!iosRefillEnd) return;
	const uint64_t dt = now - iosRefillPrev;
	iosRefillPrev = now;
	if (dt > iosRefillMax) iosRefillMax = dt;
	if (dt > 50) { iosRefillSlow++; iosRefillSlowMs += dt; }
	if (now < iosRefillEnd) return;
	iosRefillEnd = 0;
	Printf(PRINT_NONOTIFY, "iOS: after the drop: longest frame %d ms, %d frames over 50 ms (%d ms), textures %.1f MB\n",
		(int)iosRefillMax, iosRefillSlow, (int)iosRefillSlowMs, IOS_TextureBytes() / MB);
}

void IOS_MemFrame()
{
	static bool bWatching = false;
	if (!bWatching)
	{
		SDL_AddEventWatch(IOS_LowMemoryWatch, nullptr);
		bWatching = true;
	}
	static uint64_t tLast = 0;
	const uint64_t now = I_msTime();
	char line[400];
	IOS_RefillFrame(now);
	// In a level, every half second: textures past ios_texmax, or the phone
	// low (as at the precache), all dropped, at most once in 10 s
	static uint64_t tCheck = 0;
	if (now - tCheck >= 500)
	{
		tCheck = now;
		const int64_t bytes = IOS_TextureBytes();
		int64_t avail = -1;
#ifdef RAZE_IOS
		int64_t foot, peak;
		IOS_MemFootprint(&foot, &avail, &peak);
#endif
		const bool bMax = ios_texmax > 0 && bytes > (int64_t)ios_texmax * 1024 * 1024;
		const bool bLow = avail >= 0 && avail < (int64_t)ios_memlow * 1024 * 1024 && bytes > 16 * 1024 * 1024;
		if ((bMax || bLow) && (!tLast || now - tLast >= 10000))
		{
			tLast = now;
			const int before = IHardwareTexture::iosLiveCount;
			IOS_FlushTextures();
			iosDrops++;
			Printf(PRINT_NONOTIFY, "iOS: textures %s in the level (%.1f MB, max %d MB, %.0f MB left): all dropped, %d -> %d hardware textures (drop %d, %.0f s after the last)\n",
				bMax ? "over the max" : "dropped, memory low", bytes / MB, (int)ios_texmax, avail >= 0 ? avail / MB : -1.0,
				before, IHardwareTexture::iosLiveCount, iosDrops, iosLastDrop ? (now - iosLastDrop) / 1000.0 : -1.0);
			iosLastDrop = now;
			IOS_RefillStart(I_msTime());
		}
	}
	if (!iosLowMemory.exchange(0)) return;
	IOS_MemLine(line, sizeof(line));
	if (tLast && now - tLast < 10000)
	{
		Printf(PRINT_NONOTIFY, "iOS: memory warning (again within 10 s: left alone): %s\n", line);
		return;
	}
	tLast = now;
	Printf(PRINT_NONOTIFY, "iOS: memory warning: %s\n", line);
	IOS_FlushTextures();
	GC::FullGC();
#ifdef __APPLE__
	malloc_zone_pressure_relief(nullptr, 0);
#endif
	IOS_MemLine(line, sizeof(line));
	Printf(PRINT_NONOTIFY, "iOS: memory warning: textures dropped, garbage collected: %s\n", line);
	IOS_RefillStart(I_msTime());
}

// ios_memwarning: as iOS's memory warning (acted on at the next frame)
CCMD(ios_memwarning)
{
	iosLowMemory = 1;
}

#ifdef RAZE_GLES_RIG
// ios_memlist [n]: (rig only) the n biggest OpenGL ES textures alive, by name
void IOS_GLESTextureList(int n);	// (gles_hwtexture.cpp)
CCMD(ios_memlist)
{
	IOS_GLESTextureList(argv.argc() > 1 ? atoi(argv[1]) : 30);
}
#endif

#ifdef RAZE_GLES_RIG
// ios_rigtour <n>: (rig only) the player to the middle of sector n * 37 (mod
// the sectors), 40 units over its floor: to see a level's every part in turn
// and test the texture max while moving
#include "coreplayer.h"
#include "gamestate.h"
#include "build.h"
CCMD(ios_rigtour)
{
	if (gamestate != GS_LEVEL || sector.Size() == 0 || argv.argc() < 2) return;
	auto pl = PlayerArray[myconnectindex];
	auto act = pl ? pl->GetActor() : nullptr;
	if (!act) return;
	auto sect = &sector[(unsigned)(atoi(argv[1]) * 37) % sector.Size()];
	DVector2 c(0, 0);
	for (auto& wal : sect->walls) c += wal.pos;
	if (sect->walls.Size()) c /= sect->walls.Size();
	act->spr.pos = DVector3(c.X, c.Y, sect->floorz - 40);
	ChangeActorSect(act, sect);
	act->backuploc();
	Printf("rigtour %d: sector %d\n", atoi(argv[1]), sectindex(sect));
}
#endif
