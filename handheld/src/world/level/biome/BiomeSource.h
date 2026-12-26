#ifndef NET_MINECRAFT_WORLD_LEVEL_BIOME__BiomeSource_H__
#define NET_MINECRAFT_WORLD_LEVEL_BIOME__BiomeSource_H__

//package net.minecraft.world.level.biome;

#include <vector>
#include "../../Pos.h"
class Level;
class Biome;

/**
 * Where the biomes are. Java grows its map through a stack of layers (zoom, edges,
 * hills, shores, rivers), each doubling the detail; the same stack is used here.
 * As the world has an edge, the first layer is dealt out so that every climate and
 * as many biomes as possible fit in, and the outermost blocks are sea.
 */
class BiomeSource
{
public:
    BiomeSource(Level* level);
	/// Only the map, to see how many kinds a seed would give
	static int variety(long seed, int scale, int* worth = NULL);

    Biome* getBiome(int x, int z);
	/// Ids for the columns of a chunk, by z << 4 | x
	void getChunkBiomes(int xc, int zc, unsigned char* out);
	/// One id per 4x4 blocks: what the terrain is shaped by
	int getCoarse(int x4, int z4);
	/// Somewhere near the middle that is pleasant to start in
	Pos findSpawn();
private:
	BiomeSource(long seed, int scale): level(NULL), side(0), seed(seed), scale(scale) {}
	void build();
	int blockBiome(int x, int z);
	Level* level;
	std::vector<unsigned char> map; // empty in worlds from before there were biomes to speak of
	int side;
	long seed;
	int scale; // how many times the first cells are doubled
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_BIOME__BiomeSource_H__*/
