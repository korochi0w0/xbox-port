#ifndef NET_MINECRAFT_WORLD_LEVEL_BIOME__Biome_H__
#define NET_MINECRAFT_WORLD_LEVEL_BIOME__Biome_H__

//package net.minecraft.world.level.biome;

#include <string>
#include <vector>

#include "../../../util/WeighedRandom.h"

class Feature;
class MobCategory;

/** The biomes of Java 1.12.2, by its ids, with its heights, climates and decoration counts. */
class Biome
{
public:
	enum Id {
		OCEAN = 0, PLAINS, DESERT, EXTREME_HILLS, FOREST, TAIGA, SWAMPLAND, RIVER,
		FROZEN_OCEAN = 10, FROZEN_RIVER, ICE_PLAINS, ICE_MOUNTAINS, MUSHROOM_ISLAND, MUSHROOM_SHORE, BEACH,
		DESERT_HILLS, FOREST_HILLS, TAIGA_HILLS, EXTREME_HILLS_EDGE, JUNGLE, JUNGLE_HILLS, JUNGLE_EDGE, DEEP_OCEAN,
		STONE_BEACH, COLD_BEACH, BIRCH_FOREST, BIRCH_HILLS, ROOFED_FOREST, COLD_TAIGA, COLD_TAIGA_HILLS,
		MEGA_TAIGA, MEGA_TAIGA_HILLS, EXTREME_HILLS_PLUS, SAVANNA, SAVANNA_PLATEAU, MESA, MESA_PLATEAU_F, MESA_PLATEAU,
		COUNT
	};

    class MobSpawnerData: public WeighedRandom::WeighedRandomItem
	{
		typedef WeighedRandom::WeighedRandomItem super;
	public:
        int mobClassId;
        int minCount;
        int maxCount;

		MobSpawnerData()
		{}

        MobSpawnerData(int mobClassId, int probabilityWeight, int minCount, int maxCount)
		:	super(probabilityWeight),
            mobClassId(mobClassId),
            minCount(minCount),
            maxCount(maxCount)
		{}
    };
	typedef std::vector<MobSpawnerData> MobList;

	static int defaultTotalEnemyWeight;
	static int defaultTotalFriendlyWeight;

	static void initBiomes();
	static void teardownBiomes();
	/// Plains for ids that don't exist
	static Biome* get(int id);

	MobList& getMobs(const MobCategory& category);
	float getCreatureProbability() { return id == ICE_PLAINS || id == ICE_MOUNTAINS ? 0.07f : 0.1f; }

	/// As Java: it gets colder higher up
	float getTemperature(int y) const { return y > 64 ? temperature - (y - 64) * 0.05f / 30 : temperature; }

	int id;
	std::string name;
	float depth, scale;       // height above the sea and how much that varies
	float temperature, rain;
	int grassColor, leafColor;
	int grassSide;            // terrain.png slot of the grass block's side
	unsigned char topMaterial, material;

	// how much of what grows per chunk
	int trees, flowers, grass, deadBush, mushrooms, reeds, cacti, lilies, bigMushrooms;
private:
	Biome(int id, const char* name, float depth, float scale, float temperature, float rain, int grassColor, int leafColor);
	MobList _enemies, _friendlies, _waterFriendlies;
	static Biome* biomes[COUNT];
};

/** Grass and leaf colours, blended over the neighbours as in Java. */
class LevelSource;
class BiomeColors
{
public:
	static int grass(LevelSource* level, int x, int z);
	static int leaves(LevelSource* level, int x, int z);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_BIOME__Biome_H__*/
