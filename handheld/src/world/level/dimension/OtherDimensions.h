#ifndef NET_MINECRAFT_WORLD_LEVEL_DIMENSION__OtherDimensions_H__
#define NET_MINECRAFT_WORLD_LEVEL_DIMENSION__OtherDimensions_H__

#include "Dimension.h"
#include "../LevelConstants.h"

/** Lava seas under a bedrock roof. No sky, no day. */
class NetherDimension: public Dimension
{
public:
	NetherDimension();
	ChunkSource* createRandomLevelSource();
	bool isValidSpawn(int x, int z) { return false; }
	float getTimeOfDay(long time, float a) { return 0.5f; }
	float* getSunriseColor(float td, float a) { return 0; }
	Vec3 getFogColor(float td, float a) { return Vec3(0.20f, 0.03f, 0.03f); }
	bool mayRespawn() { return false; }
protected:
	void updateLightRamp();
};

/** One island in the void, home of the dragon. */
class EndDimension: public Dimension
{
public:
	EndDimension();
	ChunkSource* createRandomLevelSource();
	bool isValidSpawn(int x, int z) { return false; }
	float getTimeOfDay(long time, float a) { return 0.5f; }
	float* getSunriseColor(float td, float a) { return 0; }
	Vec3 getFogColor(float td, float a) { return Vec3(0.055f, 0.045f, 0.075f); }
	bool mayRespawn() { return false; }

	/// The dragon's island is in the middle of the map; players arrive off its edge
	static int center() { return LEVEL_WIDTH / 2; }
	static int arriveX() { return center() + 78; }
	static int arriveZ() { return center(); }
	static const int ARRIVE_Y = 49;
protected:
	void updateLightRamp();
};

#endif
