#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__Structures_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__Structures_H__
#include "../../../util/Random.h"
class Level;
class ChestTileEntity;
class Biome;

/**
 * Dungeons, mineshafts, villages, desert pyramids, igloos, witch huts and jungle temples. Each is
 * worked out from the seed alone, chunk by chunk, so nothing has to be remembered between chunks.
 */
class Structures
{
public:
	Structures(Level* level, Random& random): level(level), random(random) {}
	/// Everything that belongs in the 16x16 blocks from (xo + 8, zo + 8) on
	void place(int xt, int zt);
	/// What lies under it: after the springs, which would wash the rails away
	void placeBelow(int xt, int zt);
	void dungeon(int x, int y, int z);
	enum Loot { DUNGEON, MINE, SMITH, PYRAMID, TEMPLE, IGLOO };
	void chest(int x, int y, int z, Loot kind, int data = 2);
	void chestCart(int x, int y, int z, bool alongX);
	void fill(ChestTileEntity* c, Loot kind);
	/// Whether a village covers this chunk, and its middle
	bool villageAt(int xt, int zt, int& cx, int& cz);
private:
	void set(int x, int y, int z, int tile, int data = 0);
	void box(int x0, int y0, int z0, int x1, int y1, int z1, int tile, int data = 0);
	int at(int x, int y, int z);
	int ground(int x, int z);
	void spawner(int x, int y, int z, int mob);
	void creature(int type, float x, float y, float z, int variant = -1);

	void mine(int xt, int zt);
	void village(int xt, int zt, int cx, int cz);
	int level_(int x0, int z0, int x1, int z1, int base);
	void path(int x, int z, bool sand);
	void house(int x, int z, int kind, bool sand);
	void farm(int x, int z);
	void well(int x, int z, bool sand);
	void pyramid(int x, int z);
	void igloo(int x, int z);
	void hut(int x, int z);
	void temple(int x, int z);

	Level* level;
	Random& random;
};
#endif
