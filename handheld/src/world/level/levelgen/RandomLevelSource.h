#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__RandomLevelSource_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__RandomLevelSource_H__

//package net.minecraft.world.level.levelgen;

class Biome;
class Level;
class LevelChunk;

#include "../chunk/ChunkSource.h"
#include "synth/PerlinNoise.h"

/**
 * The overworld, by Java 1.12.2's recipe: noise bent to each biome's height, then
 * the biome's own surface, then what grows on it. No caves, as ever in this version.
 */
class RandomLevelSource: public ChunkSource
{
public:
	RandomLevelSource(Level* level, long seed, int version, bool spawnMobs);
	~RandomLevelSource();

	bool hasChunk(int x, int y) { return true; }
    LevelChunk* create(int x, int z) { return getChunk(x, z); }
	LevelChunk* getChunk(int xOffs, int zOffs);
	LevelChunk* beginChunk(int xOffs, int zOffs);
	LevelChunk* finishChunk(LevelChunk* chunk);
	void postProcess(ChunkSource* parent, int xt, int zt);
    bool tick() { return false; }
    Biome::MobList getMobsAt(const MobCategory& mobCategory, int x, int y, int z);
	bool shouldSave() { return true; }
	/// The highest block of the bare land, water included, for places far from any chunk
	int groundOf(int xc, int zc, int x, int z);
	std::string gatherStats() { return "RandomLevelSource"; }
private:
	enum { NX = 5, NY = 17, NZ = 5, SEA = 63 };
	void getHeights(int xc, int zc);
	void prepareHeights(int xc, int zc, unsigned char* blocks);
	void buildSurface(LevelChunk* chunk, unsigned char* blocks, int x, int z, Biome* b);
	void buildMesa(LevelChunk* chunk, unsigned char* blocks, int x, int z, Biome* b);
	int clayBand(int x, int y);
	void setClay(LevelChunk* chunk, unsigned char* blocks, int offs, int band);
	void growTallPlants(Biome* b, int xo, int zo);
	void growPatch(int tile, int x, int z);
	void plantTrees(Biome* b, int xo, int zo);
	void snowAndIce(int xo, int zo);

	Random random;
	PerlinNoise lperlinNoise1, lperlinNoise2, perlinNoise1, surfaceNoise, depthNoise, forestNoise;
	Level* level;
	bool spawnMobs;
	float heights[NX * NY * NZ];
	float *pnr, *ar, *br, *dr;
    float surface[16 * 16];
	float weights[25];
	unsigned char bands[64];
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__RandomLevelSource_H__*/
