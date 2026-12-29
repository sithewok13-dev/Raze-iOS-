// Added: memory counters (IOSMem.cpp)
#pragma once
#include <stdint.h>

struct IOSMemSample
{
	int64_t iResident;	// iOS: phys_footprint; Linux: VmRSS
	int64_t iPeak;		// iOS: the footprint's peak; Linux: VmHWM
	int64_t iAvailable;	// iOS: os_proc_available_memory; -1 elsewhere
	int64_t iHeap;		// the C heap in use
	int64_t iGC;		// the bytes M_Malloc and the ZScript objects report to the GC (GC::AllocBytes)
	int ctTextures, ctHWTextures, ctBuffers, ctSoundsLoaded;
	int64_t iGLESTextureBytes, iGLESBufferBytes;
	bool bVulkan;		// the Vulkan allocator's: bytes allocated, its blocks' bytes, allocations
	int64_t iVkAllocBytes, iVkBlockBytes;
	int ctVkAllocs;
	int64_t iTextureBytes;	// the hardware textures' bytes, either backend
};

void IOS_MemSample(IOSMemSample* p);
// The hardware textures' bytes (Vulkan or OpenGL ES)
int64_t IOS_TextureBytes();
// The line for the log: "memory 512.3 MB (1800 MB left), peak ..."
void IOS_MemLine(char* str, int cb);
// Each frame (IOSGame_Frame): iOS's memory warning acted on
void IOS_MemFrame();
