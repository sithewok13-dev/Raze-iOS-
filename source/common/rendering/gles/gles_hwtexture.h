#pragma once
class FBitmap;
class FTexture;

#include "tarray.h"
#include "hw_ihwtexture.h"


#ifdef LoadImage
#undef LoadImage
#endif

#define SHADED_TEXTURE -1
#define DIRECT_PALETTE -2

#include "tarray.h"
#include "gles_system.h"
#include "hw_ihwtexture.h"

class FCanvasTexture;

namespace OpenGLESRenderer
{

class FHardwareTexture : public IHardwareTexture
{
public:

	static unsigned int lastbound[MAX_TEXTURES];

	static int GetTexDimension(int value)
	{
		if (value > gles.max_texturesize) return gles.max_texturesize;
		return value;
	}

	static void InitGlobalState() { for (int i = 0; i < MAX_TEXTURES; i++) lastbound[i] = 0; }

private:

	bool forcenofilter;

	unsigned int glTexID = 0;
	unsigned int glDepthID = 0;	// only used by camera textures
	uint8_t* texBuffer;

	int glTextureBytes;
	bool mipmapped = false;
#ifdef RAZE_TOUCH
	size_t iosBytes = 0;	// Added: this texture's GPU bytes (ios_mem)
public:
	static inline int64_t iosLiveBytes = 0;	// Added: all of them
#ifdef RAZE_GLES_RIG
	// Added (rig only): every one alive, with the name it was made with
	// (ios_memlist: what a flush leaves)
	static inline TArray<FHardwareTexture*> iosAll;
	FString iosName;
	FTexture* iosTex = nullptr;
	size_t IOSBytes() const { return iosBytes; }
#endif
private:
#endif

	int GetDepthBuffer(int w, int h);

public:
	FHardwareTexture(int numchannels = 4, bool disablefilter = false)
#ifdef RAZE_GLES_RIG
		: FHardwareTexture(numchannels, disablefilter, 0) { iosAll.Push(this); }
	FHardwareTexture(int numchannels, bool disablefilter, int)
#endif
	{
		forcenofilter = disablefilter;
		glTextureBytes = numchannels;

		texBuffer = nullptr;
	}

	~FHardwareTexture();

	static void Unbind(int texunit);
	static void UnbindAll();

	void BindToFrameBuffer(int w, int h);

	unsigned int Bind(int texunit, bool needmipmap);
	bool BindOrCreate(FTexture* tex, int texunit, int clampmode, int translation, int flags);

	void AllocateBuffer(int w, int h, int texelsize);
	uint8_t* MapBuffer();

	unsigned int CreateTexture(unsigned char* buffer, int w, int h, int texunit, bool mipmap, const char* name);
	unsigned int GetTextureHandle()
	{
		return glTexID;
	}

	int numChannels() { return glTextureBytes; }
};

}
