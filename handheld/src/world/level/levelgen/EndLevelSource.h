#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__EndLevelSource_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__EndLevelSource_H__

#include "../chunk/ChunkSource.h"
#include "synth/PerlinNoise.h"

class Level;

class EndLevelSource: public ChunkSource
{
public:
	EndLevelSource(Level* level, long seed);

	bool hasChunk(int x, int y) { return true; }
	LevelChunk* getChunk(int x, int z);
	LevelChunk* create(int x, int z) { return getChunk(x, z); }
	void postProcess(ChunkSource* parent, int x, int z) {}
	bool tick() { return false; }
	bool shouldSave() { return true; }
	std::string gatherStats() { return "EndLevelSource"; }
	Biome::MobList getMobsAt(const MobCategory& mobCategory, int x, int y, int z);
private:
	Level* level;
	Random random;
	PerlinNoise top, bottom, edge;
};

#endif
