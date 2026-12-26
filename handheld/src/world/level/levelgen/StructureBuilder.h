#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__StructureBuilder_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__StructureBuilder_H__

#include "../../Pos.h"
#include "../../../util/Random.h"

class Level;
class Entity;

/**
 * Structures that span chunks. The whole 256x256 map is in memory once a level
 * is ready, so they are built in one go afterwards rather than chunk by chunk.
 * Worlds from before the port get theirs the first time they are opened.
 */
class StructureBuilder
{
public:
	/// Adds whatever this dimension is still missing. Call with the map loaded.
	static void buildMissing(Level* level);

	/// Centre of the overworld portal room (same place for a given seed)
	static Pos getPortalRoom(Level* level);

	/// Moves someone who just changed dimension to a safe place near x,z,
	/// making the portal on this side if there isn't one yet
	static void arrive(Level* level, Entity* e, int fromDimension);

	/// The bedrock basin in the End. Closed until the dragon is dead.
	static void buildExitPortal(Level* level, bool open);
	static void openExitPortal(Level* level);
	/// Four crystals round the open basin bring the dragon back
	static void callDragon(Level* level);

private:
	StructureBuilder(Level* level, long salt);
	void set(int x, int y, int z, int tile, int data = 0);
	void box(int x0, int y0, int z0, int x1, int y1, int z1, int tile);
	int groundY(int x, int z);
	void chest(int x, int y, int z, const int (*loot)[3], int count);

	void bonusChest();
	void portalRoom();
	void ruinedPortal();
	void fortress();
	void endTowers();
	void endCity();
	void endCrystal(int i);
	Pos buildPortal(int x, int z);

	Level* level;
	Random random;
};

#endif
