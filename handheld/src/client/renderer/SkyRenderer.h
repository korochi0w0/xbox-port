#ifndef NET_MINECRAFT_CLIENT_RENDERER__SkyRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__SkyRenderer_H__

class Minecraft;
class Level;
class Textures;
class Mob;

/** Sun, moon, stars, sunsets, the End's sky, rain, snow and lightning, drawn as Java 1.12.2 does. */
class SkyRenderer
{
public:
	SkyRenderer();
	void sky(Level* level, Textures* textures, float a);
	void endSky(Textures* textures);
	void weather(Level* level, Textures* textures, Mob* camera, float a);
	void tick(Level* level, Mob* camera);
	/// The graphics device lost what was stored in it
	void reset() { stars = 0; starVertices = 0; }
private:
	void makeStars();
	enum { R = 5, W = R * 2 + 1 };
	unsigned stars;
	int starVertices, ticks, at, dripTime, drip;
	Level* roofsOf;
	struct Column { short x, z; signed char y, kind; } roofs[W * W];
	float side[32 * 32][2];
};
#endif
