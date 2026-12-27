#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__NetherLevelSource_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__NetherLevelSource_H__

#include "../chunk/ChunkSource.h"
#include "synth/PerlinNoise.h"

class Level;

class NetherLevelSource: public ChunkSource
{
public:
	static const int LAVA_LEVEL = 32;

	NetherLevelSource(Level* level, long seed);
	~NetherLevelSource();

	bool hasChunk(int x, int y) { return true; }
	LevelChunk* getChunk(int x, int z);
	/// How much of this chunk is open cavern where a fortress would stand, 0 to 1
	float openness(int xc, int zc);
	LevelChunk* beginChunk(int x, int z);
	LevelChunk* finishChunk(LevelChunk* chunk);
	LevelChunk* create(int x, int z) { return getChunk(x, z); }
	void postProcess(ChunkSource* parent, int x, int z);
	bool tick() { return false; }
	bool shouldSave() { return true; }
	std::string gatherStats() { return "NetherLevelSource"; }
	Biome::MobList getMobsAt(const MobCategory& mobCategory, int x, int y, int z);

private:
	void shape(int xc, int zc, unsigned char* blocks);
	void surface(int xc, int zc, unsigned char* blocks);
	void placeGlowstone(int x, int y, int z);
	void placeVein(int tile, int x, int y, int z, int count);

	Level* level;
	Random random;
	PerlinNoise noiseA, noiseB, noiseMix, patchNoise;
	float *bufA, *bufB, *bufMix;
};

#endif
