#ifndef NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__DynamicTexture_H__
#define NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__DynamicTexture_H__

#include <vector>

class Textures;

class DynamicTexture
{
public:
    int tex;
	int replicate;
	int size;    // pixels on a side
	bool fresh;  // has a new picture since the last tick
    unsigned char pixels[16*16*4];

    DynamicTexture(int tex_);
	virtual ~DynamicTexture() {}

	virtual void tick() = 0;
	virtual const unsigned char* image() const { return pixels; }
    virtual void bindTexture(Textures* tex);
};

class WaterTexture: public DynamicTexture
{
    typedef DynamicTexture super;
    int _tick;
	int _frame;

	float* current;
	float* next;
	float* heat;
	float* heata;

public:
    WaterTexture();
	~WaterTexture();

    void tick();
};

class WaterSideTexture: public DynamicTexture
{
	typedef DynamicTexture super;
	int _tick;
	int _frame;
	int _tickCount;

	float* current;
	float* next;
	float* heat;
	float* heata;

public:
	WaterSideTexture();
	~WaterSideTexture();

	void tick();
};

/** Java's flames, one picture after the other. Two of them: slots 31 and 47. */
class FireTexture: public DynamicTexture
{
public:
	FireTexture(class AppPlatform* platform, int which);
	~FireTexture() { delete[] frames; }
	void tick();
private:
	unsigned char* frames; // 32 of 16 x 16
	int which, at;
};

/** The rest of what moves in Java: portal, lava, magma, sea lantern. Strips out of misc/animated.png, at Java's own speeds. */
class StripTexture: public DynamicTexture
{
public:
	enum Kind { PORTAL, LAVA, MAGMA, SEA_LANTERN, LAVA_FLOW, KINDS };
	/// sheet: the picture file as it was loaded
	StripTexture(const struct TextureData& sheet, Kind kind, int slot);
	~StripTexture() { delete[] frames; }
	void tick();
	const unsigned char* image() const { return shown; }
private:
	unsigned char* frames;
	const unsigned char* shown;
	Kind kind;
	int count, time;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_PTEXTURE__DynamicTexture_H__*/
