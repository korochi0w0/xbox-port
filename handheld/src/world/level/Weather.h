#ifndef NET_MINECRAFT_WORLD_LEVEL__Weather_H__
#define NET_MINECRAFT_WORLD_LEVEL__Weather_H__

class Level;
class Entity;
struct WeatherData;

/** Rain, snow and thunderstorms by the rules of Java 1.12.2. The world file keeps the times (WeatherData). */
class Weather
{
public:
	Weather();
	void tick(Level* level);
	/// Once for each chunk near a player: lightning, ice and fallen snow
	void tickChunk(Level* level, int x0, int z0);
	void clear(Level* level);
	void strike(Level* level, float x, float y, float z);

	float rain(float a) const { return rainO + (rainNow - rainO) * a; }
	float thunder(float a) const { return (thunderO + (thunderNow - thunderO) * a) * rain(a); }
	bool raining() const { return rainNow > 0.2f; }
	bool wet(Level* level, int x, int y, int z) const;
	bool wet(Level* level, Entity* e) const;
	/// Where drops land: the first thing from above that stops them
	static int roof(Level* level, int x, int z);

	struct Bolt { float x, y, z; long seed; int life; };
	enum { BOLTS = 4 };
	Bolt bolts[BOLTS];
	int flash;
private:
	float rainNow, rainO, thunderNow, thunderO;
};
#endif
