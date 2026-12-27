#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__BigStructures_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__BigStructures_H__
#include <vector>
#include "../../../util/Random.h"
class Level;
class RandomLevelSource;
class NetherLevelSource;
class ChestTileEntity;
class BiomeSource;
class Entity;

/**
 * Java 1.12.2's three large ones. End cities and woodland mansions are put together from the game's own
 * room templates (data/structures.bin), ocean monuments box by box. Each is planned in full from the seed
 * and then set down a chunk at a time, so nothing about it needs saving.
 */
namespace BigStructures {
	struct Clip { int x0, z0, x1, z1; }; // both ends count

	/// The part of a monument or mansion in the 16x16 blocks from (xt * 16 + 8, zt * 16 + 8) on; false if there is none
	bool place(Level* level, RandomLevelSource* land, int xt, int zt);
	/// Where they stand in this world: kind 0 a monument, 1 a mansion. False when there is no such one
	/// Tens: how good a place this world has for a monument, ones: for a mansion, 0 to 4
	int worth(BiomeSource* b);
	bool find(Level* level, int kind, int n, int& x, int& z);
	/// Islands out in the corners of the End with a city on each, and the gateways there and back
	void endCities(Level* level);
	/// The fortresses of the Nether, a chunk's worth at a time: Fortress.cpp
	void fortress(Level* level, NetherLevelSource* land, int xt, int zt);
	bool findFortress(Level* level, int n, int& x, int& z);

	/// The islands around the dragon's, in an End of the full size
	struct Isle { int x, z, radius, top, city; }; // city: which one, or -1
	const std::vector<Isle>& isles(long seed);
	/// Cities, chorus and the gateways back, a chunk's worth at a time
	void endLand(Level* level, int xt, int zt, Random& random);
	/// Guardians keep coming in the waters of a monument
	void guard(Level* level);
	void gateway(Level* level, bool open);
	/// Out of the other end of the gateway at x, z
	void through(Level* level, int x, int z, Entity* who);

	enum Table { CITY, MANSION };
	void fill(ChestTileEntity* chest, Random& random, Table table);

	/// Ocean monuments: Monument.cpp
	void monument(Level* level, int x, int z, unsigned seed, const Clip& clip);
}
#endif
