#ifndef NET_MINECRAFT_WORLD_LEVEL__MapStore_H__
#define NET_MINECRAFT_WORLD_LEVEL__MapStore_H__
class Level;
class Player;

/** What the maps show. Each is a file of its own beside the world; a few stay in memory. */
struct MapData {
	enum { SIZE = 128, SCALE = 4 }; // pixels along a side, blocks to a pixel
	int id, x, z, dimension;        // the corner, in blocks
	unsigned short px[SIZE * SIZE]; // 5:6:5, 0 where nobody has been
	int version;
	bool changed;
	int used;
};

namespace MapStore {
	/// The next free number, its map laid round the player
	int create(Level* level, Player* player);
	/// NULL when there is no such map
	MapData* get(Level* level, int id);
	/// Paints what is near the player; every tick while it is held
	void explore(Level* level, Player* player, int id);
	void save(Level* level);
	void forget();
}
#endif
