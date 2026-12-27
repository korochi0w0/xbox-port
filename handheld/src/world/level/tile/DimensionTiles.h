#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__DimensionTiles_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__DimensionTiles_H__

#include "../Level.h"
#include "Tile.h"
#include "FenceTile.h"
#include "OreTile.h"
#include "JavaTiles.h"
#include "../material/Material.h"

/** Slows whatever walks on it. */
class SoulSandTile: public Tile
{
public:
	SoulSandTile(int id, int tex): Tile(id, tex, Material::sand) {}
	AABB* getAABB(Level* level, int x, int y, int z) {
		// feet sink in a little, which is also what makes entityInside fire
		tmpBB.set((float)x, (float)y, (float)z, x + 1.0f, y + 1 - 2 / 16.0f, z + 1.0f);
		return &tmpBB;
	}
	void entityInside(Level* level, int x, int y, int z, Entity* e);
};

/** The purple sheet in an obsidian frame. */
class PortalTile: public Tile
{
public:
	PortalTile(int id, int tex);

	/// Lights the frame around an air block. False if there isn't a complete one.
	void tick(Level* level, int x, int y, int z, Random* random);
	static bool trySpawnPortal(Level* level, int x, int y, int z);

	AABB* getAABB(Level* level, int x, int y, int z) { return NULL; }
	void updateShape(LevelSource* level, int x, int y, int z);
	void updateDefaultShape() { setShape(0, 0, 0.375f, 1, 1, 0.625f); }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	bool mayPick() { return false; }
	bool shouldRenderFace(LevelSource* level, int x, int y, int z, int face);
	void neighborChanged(Level* level, int x, int y, int z, int type);
	int getResourceCount(Random* random) { return 0; }
	int getRenderLayer() { return RENDERLAYER_BLEND; }
	void entityInside(Level* level, int x, int y, int z, Entity* e);
	void animateTick(Level* level, int x, int y, int z, Random* random);
};

/** Black surface; leads to the End, or home again from inside it. */
class EndPortalTile: public Tile
{
public:
	EndPortalTile(int id, int tex): Tile(id, tex, Material::portal) { setShape(0, 0, 0, 1, 0.75f, 1); }
	AABB* getAABB(Level* level, int x, int y, int z) { return NULL; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	bool mayPick() { return false; }
	bool shouldRenderFace(LevelSource* level, int x, int y, int z, int face) { return face == 1; }
	int getResourceCount(Random* random) { return 0; }
	void entityInside(Level* level, int x, int y, int z, Entity* e);
	void animateTick(Level* level, int x, int y, int z, Random* random);
};

/** Takes an Eye of Ender. Twelve filled frames open the portal. */
class EndPortalFrameTile: public BoxTile
{
public:
	static const int EYE = 4;
	EndPortalFrameTile(int id): BoxTile(id, 9 * 16 + 14, Material::stone) {}
	int getTexture(int face) { return getTexture(face, 0); }
	int getTexture(int face, int data);
	/// The frame, and the eye that stands out of it
	bool select(LevelSource* level, int x, int y, int z, int data, int i) {
		if (i == 0) { part(0, 0, 0, 0, 16, 13, 16); return true; }
		if (i == 1 && (data & EYE)) { part(1, 4, 13, 4, 12, 16, 12); return true; }
		part(0, 0, 0, 0, 16, 13, 16);
		return false;
	}
	int getResourceCount(Random* random) { return 0; }
	bool use(Level* level, int x, int y, int z, Player* player);
	static bool tryOpenPortal(Level* level, int x, int y, int z);
};

/** Falls away when touched, reappearing nearby. */
class DragonEggTile: public Tile
{
public:
	DragonEggTile(int id, int tex): Tile(id, tex, Material::stone) { setShape(1 / 16.0f, 0, 1 / 16.0f, 15 / 16.0f, 1, 15 / 16.0f); }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	bool use(Level* level, int x, int y, int z, Player* player) { return teleport(level, x, y, z); }
	void attack(Level* level, int x, int y, int z, Player* player) { teleport(level, x, y, z); }
private:
	bool teleport(Level* level, int x, int y, int z);
};

class QuartzOreTile: public OreTile
{
public:
	QuartzOreTile(int id, int tex): OreTile(id, tex) {}
	int getResource(int data, Random* random) { return Item::netherQuartz->id; }
	int getResourceCount(Random* random) { return 1 + random->nextInt(2); }
};

#endif
