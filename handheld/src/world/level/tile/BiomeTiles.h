#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__BiomeTiles_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__BiomeTiles_H__

// Blocks the biomes are made of, with Java's ids and data values.

#include "Bush.h"
#include "JavaTextures.h"
#include "ClothTile.h"
#include "DirtTile.h"
#include "HeavyTile.h"
#include "LadderTile.h"
#include "LeafTile.h"
#include "TreeTile.h"
#include "../biome/Biome.h"

/// Sand; data 1 is the mesa's red sand
class SandTile: public HeavyTile
{
public:
	SandTile(int id, int tex): HeavyTile(id, tex) {}
	int getTexture(int face, int data) { return data == 1 ? 171 : tex; }
	int dustColor(int data) { return data == 1 ? 0xA95821 : 0xDBD3A0; }
protected:
	int getSpawnResourcesAuxValue(int data) { return data; }
};

/// 162: acacia, dark oak
class NewTreeTile: public TreeTile
{
public:
	NewTreeTile(int id): TreeTile(id) {}
	int getResource(int data, Random* random) { return id; }
	int getTexture(int face, int data) { return (data & 1 ? 215 : 201) + (face < 2 ? 1 : 0); }
};

class MyceliumTile: public Tile
{
public:
	MyceliumTile(int id): Tile(id, Material::dirt) { tex = 77; setTicking(true); }
	int getTexture(int face, int data) { return face == 1 ? 78 : face == 0 ? 2 : tex; }
	int getTexture(LevelSource* level, int x, int y, int z, int face) {
		if (face > 1) { const Material* m = level->getMaterial(x, y + 1, z); if (m == Material::topSnow || m == Material::snow) return 68; }
		return getTexture(face, 0);
	}
	int getResource(int data, Random* random) { return Tile::dirt->id; }
	/// Spores
	void animateTick(Level* level, int x, int y, int z, Random* random) {
		if (random->nextInt(10) == 0) level->addParticle(PARTICLETYPE(townaura), x + random->nextFloat(), y + 1.1f, z + random->nextFloat(), 0, 0, 0);
	}
	/// Java's: dies in the dark, else takes over dirt close by
	void tick(Level* level, int x, int y, int z, Random* random) {
		if (level->isClientSide) return;
		if (level->getRawBrightness(x, y + 1, z) < 4 && level->getMaterial(x, y + 1, z)->blocksLight()) level->setTile(x, y, z, Tile::dirt->id);
		else if (level->getRawBrightness(x, y + 1, z) >= 9) for (int i = 0; i < 4; ++i) {
			const int xt = x + random->nextInt(3) - 1, yt = y + random->nextInt(5) - 3, zt = z + random->nextInt(3) - 1;
			if (level->getTile(xt, yt, zt) == Tile::dirt->id && level->getData(xt, yt, zt) == 0 && level->getRawBrightness(xt, yt + 1, zt) >= 4 && !level->getMaterial(xt, yt + 1, zt)->blocksLight()) level->setTile(xt, yt, zt, id);
		}
	}
};

/// 159, in cloth's data values
class StainedClayTile: public Tile
{
public:
	enum { WHITE = 0, ORANGE = 1, YELLOW = 4, SILVER = 8, BROWN = 12, RED = 14 };
	StainedClayTile(int id): Tile(id, 172, Material::stone) {}
	int getTexture(int face, int data) {
		return JavaTex::T_hardened_clay_stained_white + (data & 15);
	}
protected:
	int getSpawnResourcesAuxValue(int data) { return data; }
};

/// Caps and stems. Data 1-9 is the place in the cap: skin only shows on the outside
class BigMushroomTile: public Tile
{
	int skin;
public:
	BigMushroomTile(int id, int skin): Tile(id, 142, Material::wood), skin(skin) {}
	int getTexture(int face, int data) {
		if (data == 10) return face > 1 ? 141 : 142;
		if (data >= 1 && data <= 9) {
			const int x = (data - 1) % 3, z = (data - 1) / 3;
			if (face == 1 || (face == 2 && z == 0) || (face == 3 && z == 2) || (face == 4 && x == 0) || (face == 5 && x == 2)) return skin;
		}
		return data >= 14 ? skin : 142;
	}
	int getResourceCount(Random* random) { const int n = random->nextInt(10) - 7; return n < 0 ? 0 : n; }
	int getResource(int data, Random* random) { return skin == 126 ? Tile::mushroom1->id : Tile::mushroom2->id; }
};

class DeadBushTile: public Bush
{
public:
	DeadBushTile(int id, int tex): Bush(id, tex, Material::replaceable_plant) { setTicking(false); setShape(0.1f, 0, 0.1f, 0.9f, 0.8f, 0.9f); }
	bool canSurvive(Level* level, int x, int y, int z) { return mayPlaceOn(level->getTile(x, y - 1, z)); }
	int getResourceCount(Random* random) { return 0; }
protected:
	bool mayPlaceOn(int t) { return t == Tile::sand->id || t == Tile::hardenedClay->id || t == Tile::stainedClay->id || t == Tile::dirt->id; }
};

/// Lies on still water
class LilyPadTile: public Bush
{
public:
	LilyPadTile(int id, int tex): Bush(id, tex) { setTicking(false); setShape(0, 0, 0, 1, 1 / 64.0f, 1); }
	int getRenderShape() { return Tile::SHAPE_BLOCK; }
	int getColor(LevelSource* level, int x, int y, int z) { return 0x208030; }
	bool shouldRenderFace(LevelSource* level, int x, int y, int z, int face) { return face < 2; }
	bool canSurvive(Level* level, int x, int y, int z) { return level->getTile(x, y - 1, z) == Tile::calmWater->id; }
	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) { return canSurvive(level, x, y, z); }
	AABB* getAABB(Level* level, int x, int y, int z) { return Tile::getAABB(level, x, y, z); }
};

/// Hangs on one side, given as a ladder's data, or from the vine above
class VineTile: public LadderTile
{
public:
	VineTile(int id, int tex): LadderTile(id, tex) { setTicking(true); }
	/// Grows by Java's rules: one time in four, not with four others already around it.
	/// A vine here covers one side only, so it goes down, up, and along the wall it is on.
	void tick(Level* level, int x, int y, int z, Random* random) {
		if (level->isClientSide || random->nextInt(4) != 0) return;
		int others = 5;
		for (int xx = x - 4; xx <= x + 4; ++xx) for (int zz = z - 4; zz <= z + 4; ++zz) for (int yy = y - 1; yy <= y + 1; ++yy)
			if (level->getTile(xx, yy, zz) == id && --others <= 0) return;
		const int face = level->getData(x, y, z), way = random->nextInt(6);
		if (face < 2 || face > 5) return;
		if (way == 0) { if (y > 1 && level->isEmptyTile(x, y - 1, z)) level->setTileAndData(x, y - 1, z, id, face); return; }
		int xx = x, yy = y, zz = z;
		if (way == 1) ++yy; else if (face < 4) xx += way & 1 ? 1 : -1; else zz += way & 1 ? 1 : -1;
		if (yy < 126 && level->isEmptyTile(xx, yy, zz) && holds(level, xx, yy, zz, face)) level->setTileAndData(xx, yy, zz, id, face);
	}
	int getColor(LevelSource* level, int x, int y, int z) { return BiomeColors::leaves(level, x, z); }
	AABB* getAABB(Level* level, int x, int y, int z) { return NULL; }
	int getResourceCount(Random* random) { return 0; }
	void neighborChanged(Level* level, int x, int y, int z, int type) {
		const int face = level->getData(x, y, z);
		if (face >= 2 && face <= 5 && holds(level, x, y, z, face)) return;
		if (level->getTile(x, y + 1, z) != id) level->setTile(x, y, z, 0);
	}
private:
	static bool holds(Level* level, int x, int y, int z, int face) {
		static const int SIDE[4][2] = { { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 } };
		const int t = level->getTile(x + SIDE[face - 2][0], y, z + SIDE[face - 2][1]);
		return LeafTile::isLeaf(t) || (t && Tile::solid[t]);
	}
};

#endif
