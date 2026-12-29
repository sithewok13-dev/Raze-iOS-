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
#ifdef __linux__
#include <malloc.h>
#endif
#ifdef __APPLE__
#include <malloc/malloc.h>
#endif

#include "c_dispatch.h"
#include "printf.h"
#include "texturemanager.h"
#include "hw_ihwtexture.h"
#include "buffers.h"
#include "dobjgc.h"
#include "s_soundinternal.h"
#include "IOSMem.h"

int64_t IOS_GLESTextureBytes();	// (gles_hwtexture.cpp)
int64_t IOS_GLESBufferBytes();	// (gles_buffers.cpp)
bool IOS_VulkanMemory(int64_t* pAllocBytes, int64_t* pBlockBytes, int* pAllocs);	// (vk_renderdevice.cpp)

#ifdef RAZE_IOS
extern "C" void IOS_MemFootprint(int64_t* pFootprint, int64_t* pAvailable, int64_t* pPeak);	// (i_ios.mm)
#endif

static const double MB = 1024.0 * 1024.0;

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
	if (s.bVulkan) snprintf(gpu, sizeof(gpu), "vulkan %.1f MB in %d (blocks %.1f MB)", s.iVkAllocBytes / MB, s.ctVkAllocs, s.iVkBlockBytes / MB);
	else snprintf(gpu, sizeof(gpu), "gles textures %.1f MB, buffers %.1f MB", s.iGLESTextureBytes / MB, s.iGLESBufferBytes / MB);
	snprintf(str, cb, "memory %.1f MB%s, peak %.1f, heap %.1f, gc %.1f, textures %d, hw %d, buffers %d, %s, sounds %d",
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
