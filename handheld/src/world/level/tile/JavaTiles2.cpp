#include "JavaTiles.h"
#include "Redstone.h"
#include "ChestTile.h"
#include "EntityTile.h"
#include "Bush.h"
#include "entity/JavaTileEntity.h"
#include "../Level.h"
#include "../../Facing.h"
#include "../../entity/JavaMobs.h"
#include "../../entity/MobFactory.h"
#include "../../entity/player/Player.h"
#include "../../entity/player/Inventory.h"
#include "../../entity/item/ItemEntity.h"
#include "../../item/AuxDataTileItem.h"
#include "../../item/ItemCategory.h"

using namespace JavaId;
using namespace JavaTex;

#define SX Facing::STEP_X
#define SY Facing::STEP_Y
#define SZ Facing::STEP_Z

static int lookWay(Mob* by) { return Mth::floor(by->yRot * 4 / 360 + 0.5f) & 3; }
static JavaTileEntity* entity(Level* level, int x, int y, int z, int id) {
	JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
	if (!e) level->setTileEntity(x, y, z, e = new JavaTileEntity(id));
	return e;
}

class SpawnerTile: public Tile
{
public:
	SpawnerTile(): Tile(SPAWNER, 65, Material::stone) {}
	bool isSolidRender() { return false; }
	int getRenderLayer() { return RENDERLAYER_ALPHATEST; }
	int getResourceCount(Random*) { return 0; }
	void onPlace(Level* level, int x, int y, int z) { entity(level, x, y, z, id); }
	void onRemove(Level* level, int x, int y, int z) { level->removeTileEntity(x, y, z); }
	void playerDestroy(Level* level, Player* player, int x, int y, int z, int data) { ExperienceOrbs(level, x, y, z); }
	bool use(Level* level, int x, int y, int z, Player* player) {
		ItemInstance* it = player->inventory->getSelected();
		if (!it || it->id != SPAWN_EGG) return false;
		entity(level, x, y, z, id)->v[0] = it->getAuxValue();
		return true;
	}
private:
	void ExperienceOrbs(Level* level, int x, int y, int z);
};
#include "../../entity/ExperienceOrb.h"
void SpawnerTile::ExperienceOrbs(Level* level, int x, int y, int z) { ExperienceOrb::spawn(level, x + 0.5f, y + 0.5f, z + 0.5f, 15 + level->random.nextInt(15) + level->random.nextInt(15)); }

/// Looks like stone until you hit it
class InfestedTile: public Tile
{
public:
	InfestedTile(): Tile(INFESTED, 1, Material::clay) {}
	int getTexture(int face, int data) { static const short T[] = { 1, 16, 101, 100, 101, T_stonebrick_carved }; static const short S[] = { 1, 16, 101, 100, 101, T_stonebrick_carved }; (void)S; return data == 2 ? Tile::stoneBrickSmooth->getTexture(face, 0) : data == 3 ? Tile::stoneBrickSmooth->getTexture(face, 1) : data == 4 ? Tile::stoneBrickSmooth->getTexture(face, 2) : T[data < 6 ? data : 0]; }
	int getResourceCount(Random*) { return 0; }
	void playerDestroy(Level* level, Player*, int x, int y, int z, int) { out(level, x, y, z); }
	void wasExploded(Level* level, int x, int y, int z) { out(level, x, y, z); }
private:
	void out(Level* level, int x, int y, int z) { if (level->isClientSide) return; Mob* m = MobFactory::CreateMob(MobTypes::Silverfish, level); m->moveTo(x + 0.5f, (float)y, z + 0.5f, 0, 0); level->addEntity(m); }
};

class BrewingTile: public BoxTile
{
public:
	BrewingTile(): BoxTile(BREWING_STAND, 156, Material::metal) {}
	int getTexture(int, int) { return box == 0 ? 157 : 156; }
	int cross(LevelSource*, int, int, int, int) { return 157; }
	bool select(LevelSource*, int, int, int, int, int i) {
		static const char P[4][6] = { { 7, 0, 7, 9, 14, 9 }, { 9, 0, 5, 15, 2, 11 }, { 2, 0, 1, 8, 2, 7 }, { 2, 0, 9, 8, 2, 15 } };
		if (i > 3) return false;
		part(i, P[i][0], P[i][1], P[i][2], P[i][3], P[i][4], P[i][5]);
		return true;
	}
	int getResource(int, Random*) { return BREWING_ITEM; }
	void onPlace(Level* level, int x, int y, int z) { entity(level, x, y, z, id); }
	void onRemove(Level* level, int x, int y, int z) {
		if (JavaTileEntity* e = JavaBoxes::java(level, x, y, z)) for (int i = 0; i < 5; ++i) { ItemInstance* it = e->getItem(i); if (it && !it->isNull()) { level->addEntity(new ItemEntity(level, x + 0.5f, y + 0.5f, z + 0.5f, *it)); e->clearSlot(i); } }
		level->removeTileEntity(x, y, z);
	}
	bool use(Level* level, int x, int y, int z, Player* player) { player->openBrewing(entity(level, x, y, z, id)); return true; }
	void animateTick(Level* level, int x, int y, int z, Random* r) { level->addParticle(PARTICLETYPE(smoke), x + 0.4f + r->nextFloat() * 0.2f, y + 0.7f + r->nextFloat() * 0.3f, z + 0.4f + r->nextFloat() * 0.2f, 0, 0, 0); }
};

/// Data: bits 0 and 1 the log's side, 2 and 3 the age
class CocoaTile: public BoxTile
{
public:
	CocoaTile(): BoxTile(COCOA, T_cocoa_stage_2, Material::plant) { setTicking(true); }
	int getTexture(int, int data) { return T_cocoa_stage_0 + (data >> 2 & 3); }
	bool select(LevelSource*, int, int, int, int data, int i) {
		if (i) return false;
		const int age = data >> 2 & 3, w = 4 + age * 2, h = 5 + age * 2;
		const float a = 8 - w / 2.0f, b = 8 + w / 2.0f, lo = 12.0f - h;
		switch (data & 3) {
			case 0: part(0, a, lo, 15 - w, b, 12, 15); break;
			case 1: part(0, 1, lo, a, 1 + w, 12, b); break;
			case 2: part(0, a, lo, 1, b, 12, 1 + w); break;
			default: part(0, 15 - w, lo, a, 15, 12, b);
		}
		return true;
	}
	static bool log(Level* level, int x, int y, int z, int d) { static const int F[] = { 3, 4, 2, 5 }; const int f = F[d & 3]; return level->getTile(x + SX[f], y, z + SZ[f]) == 17 && (level->getData(x + SX[f], y, z + SZ[f]) & 3) == 3; }
	void neighborChanged(Level* level, int x, int y, int z, int) { if (!log(level, x, y, z, level->getData(x, y, z))) { spawnResources(level, x, y, z, level->getData(x, y, z), 1); level->setTile(x, y, z, 0); } }
	void tick(Level* level, int x, int y, int z, Random* r) { neighborChanged(level, x, y, z, 0); if (level->getTile(x, y, z) != id || r->nextInt(5)) return; const int d = level->getData(x, y, z); if (d < 8) { level->setData(x, y, z, d + 4); level->setTilesDirty(x, y, z, x, y, z); } }
	void spawnResources(Level* level, int x, int y, int z, int data, float) { for (int i = data >= 8 ? 3 : 1; i > 0; --i) popResource(level, x, y, z, ItemInstance(351, 1, 3)); }
};

class EnderChestTile: public BoxTile
{
public:
	EnderChestTile(): BoxTile(ENDER_CHEST, T_ender_chest_side, Material::stone) {}
	int getTexture(int face) { return getTexture(face, 3); }
	int getTexture(int face, int data) { return face < 2 ? T_ender_chest_top : face == data ? T_ender_chest_front : tex; }
	bool select(LevelSource*, int, int, int, int, int i) { if (i) return false; part(0, 1, 0, 1, 15, 14, 15); return true; }
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { static const int F[] = { 2, 5, 3, 4 }; level->setData(x, y, z, F[lookWay(by)]); }
	int getResource(int, Random*) { return Tile::obsidian->id; }
	int getResourceCount(Random*) { return 8; }
	bool use(Level* level, int x, int y, int z, Player* player) { if (level->isSolidBlockingTile(x, y + 1, z)) return true; entity(level, x, y, z, id); ChestTileEntity* c = player->enderBox(); c->lidX = x; c->lidY = y; c->lidZ = z; player->openContainer(c); return true; }
	void animateTick(Level* level, int x, int y, int z, Random* r) {
		for (int i = 0; i < 3; ++i) {
			const int sx = r->nextInt(2) * 2 - 1, sz = r->nextInt(2) * 2 - 1;
			level->addParticle(PARTICLETYPE(portal), x + 0.5f + 0.25f * sx, y + r->nextFloat(), z + 0.5f + 0.25f * sz, r->nextFloat() * sx, (r->nextFloat() - 0.5f) * 0.125f, r->nextFloat() * sz);
		}
	}
};

class TrappedChestTile: public ChestTile
{
public:
	TrappedChestTile(): ChestTile(TRAPPED_CHEST) {}
	bool isSignalSource() { return true; }
};

class BeaconTile: public BoxTile
{
public:
	BeaconTile(): BoxTile(BEACON, T_beacon, Material::glass) {}
	int getTexture(int, int) { return box == 0 ? 37 : box == 1 ? T_beacon : 49; }
	bool select(LevelSource*, int, int, int, int, int i) { if (i == 0) part(0, 2, 0.1f, 2, 14, 3, 14); else if (i == 1) part(1, 3, 3, 3, 13, 14, 13); else if (i == 2) part(2, 0, 0, 0, 16, 16, 16); else return false; return true; }
	void onPlace(Level* level, int x, int y, int z) { entity(level, x, y, z, id); }
	void onRemove(Level* level, int x, int y, int z) { level->removeTileEntity(x, y, z); }
	/// Every press takes the next effect the pyramid is high enough for
	bool use(Level* level, int x, int y, int z, Player* player) {
		JavaTileEntity* e = entity(level, x, y, z, id);
		static const char* const N[] = { "Speed", "Haste", "Resistance", "Jump Boost", "Strength", "Regeneration" };
		static const int NEEDS[] = { 1, 1, 2, 2, 3, 4 };
		if (e->v[0] < 1) { player->displayClientMessage("The beacon needs a pyramid of iron, gold, diamond or emerald blocks"); return true; }
		do e->v[1] = (e->v[1] + 1) % 6; while (NEEDS[e->v[1]] > e->v[0]);
		player->displayClientMessage(std::string("Beacon: ") + N[e->v[1]]);
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.note.pling", 1, 1);
		e->setChanged();
		return true;
	}
};

class FlowerPotTile: public BoxTile
{
public:
	FlowerPotTile(): BoxTile(FLOWER_POT, T_flower_pot, Material::decoration) {}
	int getTexture(int face, int) { return box == 4 ? 2 : tex; }
	bool select(LevelSource*, int, int, int, int, int i) {
		static const char P[5][6] = { { 5, 0, 5, 6, 6, 11 }, { 10, 0, 5, 11, 6, 11 }, { 6, 0, 5, 10, 6, 6 }, { 6, 0, 10, 10, 6, 11 }, { 6, 0, 6, 10, 4, 10 } };
		if (i > 4) return false;
		part(i, P[i][0], P[i][1], P[i][2], P[i][3], P[i][4], P[i][5]);
		return true;
	}
	/// Data says what grows in it
	static int plant(int item, int aux) {
		if (item == 38) return 1 + (aux < 9 ? aux : 0);
		if (item == 37) return 10;
		if (item == 40) return 11;
		if (item == 39) return 12;
		if (item == 32) return 13;
		if (item == 81) return 14;
		if (item == 6) return 15;
		return 0;
	}
	static ItemInstance inside(int d) { static const short ID[] = { 37, 40, 39, 32, 81, 6 }; return d < 10 ? ItemInstance(38, 1, d - 1) : ItemInstance(ID[d - 10], 1, 0); }
	int cross(LevelSource*, int, int, int, int data) { return data == 0 ? -1 : data == 14 ? 70 : Tile::tiles[inside(data).id]->getTexture(2, inside(data).getAuxValue()); }
	int getResource(int, Random*) { return FLOWER_POT_ITEM; }
	void spawnResources(Level* level, int x, int y, int z, int data, float) { popResource(level, x, y, z, ItemInstance(FLOWER_POT_ITEM, 1, 0)); if (data) popResource(level, x, y, z, inside(data)); }
	void neighborChanged(Level* level, int x, int y, int z, int) { if (!level->isSolidBlockingTile(x, y - 1, z)) { spawnResources(level, x, y, z, level->getData(x, y, z), 1); level->setTile(x, y, z, 0); } }
	bool use(Level* level, int x, int y, int z, Player* player) {
		ItemInstance* it = player->inventory->getSelected();
		const int d = level->getData(x, y, z), p = it && !it->isNull() ? plant(it->id, it->getAuxValue()) : 0;
		if (d) { popResource(level, x, y, z, inside(d)); level->setData(x, y, z, 0); }
		else if (p) { level->setData(x, y, z, p); if (!player->abilities.instabuild && --it->count <= 0) player->inventory->clearSlot(player->inventory->selected); }
		else return false;
		level->setTilesDirty(x, y, z, x, y, z);
		return true;
	}
};

/// The head itself is drawn by its entity
class SkullTile: public Tile
{
public:
	SkullTile(): Tile(SKULL, 104, Material::decoration) { setShape(0.25f, 0, 0.25f, 0.75f, 0.5f, 0.75f); }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderShape() { return SHAPE_INVISIBLE; }
	int getPlacedOnFaceDataValue(Level*, int, int, int, int face, float, float, float, int) { return face; }
	void updateShape(LevelSource* level, int x, int y, int z) {
		switch (level->getData(x, y, z) & 7) {
			case 2: setShape(0.25f, 0.25f, 0.5f, 0.75f, 0.75f, 1); break; case 3: setShape(0.25f, 0.25f, 0, 0.75f, 0.75f, 0.5f); break;
			case 4: setShape(0.5f, 0.25f, 0.25f, 1, 0.75f, 0.75f); break; case 5: setShape(0, 0.25f, 0.25f, 0.5f, 0.75f, 0.75f); break;
			default: setShape(0.25f, 0, 0.25f, 0.75f, 0.5f, 0.75f);
		}
	}
	AABB* getAABB(Level* level, int x, int y, int z) { updateShape(level, x, y, z); return Tile::getAABB(level, x, y, z); }
	void onPlace(Level* level, int x, int y, int z) { entity(level, x, y, z, id); }
	void onRemove(Level* level, int x, int y, int z) { kind = 0; if (JavaTileEntity* e = JavaBoxes::java(level, x, y, z)) kind = e->v[0]; level->removeTileEntity(x, y, z); }
	void spawnResources(Level* level, int x, int y, int z, int, float) { JavaTileEntity* e = JavaBoxes::java(level, x, y, z); popResource(level, x, y, z, ItemInstance(SKULL_ITEM, 1, e ? e->v[0] : kind)); }
private:
	int kind;
};

class EndRodTile: public BoxTile
{
public:
	EndRodTile(): BoxTile(END_ROD, T_end_rod, Material::decoration) {}
	int getTexture(int, int) { return tex; }
	int getPlacedOnFaceDataValue(Level*, int, int, int, int face, float, float, float, int) { return face; }
	bool select(LevelSource* level, int, int, int, int data, int i) {
		static const char P[6][2][6] = { { { 6, 15, 6, 10, 16, 10 }, { 7, 0, 7, 9, 15, 9 } }, { { 6, 0, 6, 10, 1, 10 }, { 7, 1, 7, 9, 16, 9 } }, { { 6, 6, 15, 10, 10, 16 }, { 7, 7, 0, 9, 9, 15 } },
			{ { 6, 6, 0, 10, 10, 1 }, { 7, 7, 1, 9, 9, 16 } }, { { 15, 6, 6, 16, 10, 10 }, { 0, 7, 7, 15, 9, 9 } }, { { 0, 6, 6, 1, 10, 10 }, { 1, 7, 7, 16, 9, 9 } } };
		if (i > 1) return false;
		const char* p = P[level ? Mth::Min(data & 7, 5) : 1][i];
		part(i, p[0], p[1], p[2], p[3], p[4], p[5]);
		return true;
	}
	void animateTick(Level* level, int x, int y, int z, Random* r) {
		if (r->nextInt(5)) return;
		const int f = Mth::Min(level->getData(x, y, z) & 7, 5);
		const float out = 0.4f - (r->nextFloat() + r->nextFloat()) * 0.4f;
		level->addParticle(PARTICLETYPE(endRod), x + 0.55f - r->nextFloat() * 0.1f + Facing::STEP_X[f] * out, y + 0.55f - r->nextFloat() * 0.1f + Facing::STEP_Y[f] * out, z + 0.55f - r->nextFloat() * 0.1f + Facing::STEP_Z[f] * out,
			level->random.nextGaussian() * 0.005f, level->random.nextGaussian() * 0.005f, level->random.nextGaussian() * 0.005f);
	}
	int getSpawnResourcesAuxValue(int) { return 0; }
};

class ChorusPlantTile: public BoxTile
{
public:
	ChorusPlantTile(): BoxTile(CHORUS_PLANT, T_chorus_plant, Material::vegetable) {}
	int getTexture(int, int) { return tex; }
	bool select(LevelSource* level, int x, int y, int z, int, int i) {
		if (i == 0) { part(0, 4, 4, 4, 12, 12, 12); return true; }
		for (int f = 0; f < 6; ++f) {
			const int t = level ? level->getTile(x + SX[f], y + SY[f], z + SZ[f]) : f < 2 ? id : 0;
			if (!(t == id || t == CHORUS_FLOWER || (f == 0 && t == Tile::whiteStone->id)) || --i) continue;
			switch (f) {
				case 0: part(1, 4, 0, 4, 12, 4, 12); break; case 1: part(2, 4, 12, 4, 12, 16, 12); break; case 2: part(3, 4, 4, 0, 12, 12, 4); break;
				case 3: part(4, 4, 4, 12, 12, 12, 16); break; case 4: part(5, 0, 4, 4, 4, 12, 12); break; default: part(6, 12, 4, 4, 16, 12, 12);
			}
			return true;
		}
		return false;
	}
	bool holds(Level* level, int x, int y, int z) {
		const int b = level->getTile(x, y - 1, z);
		if (b == id || b == Tile::whiteStone->id) return true;
		for (int f = 2; f < 6; ++f) if (level->getTile(x + SX[f], y, z + SZ[f]) == id) { const int u = level->getTile(x + SX[f], y - 1, z + SZ[f]); if (u == id || u == Tile::whiteStone->id) return true; }
		return false;
	}
	void neighborChanged(Level* level, int x, int y, int z, int) { if (!level->isGeneratingTerrain && !holds(level, x, y, z)) level->addToTickNextTick(x, y, z, id, 1); }
	void tick(Level* level, int x, int y, int z, Random*) { if (!holds(level, x, y, z)) { spawnResources(level, x, y, z, 0); level->setTile(x, y, z, 0); } }
	int getResource(int, Random*) { return CHORUS_FRUIT; }
	int getResourceCount(Random* r) { return r->nextInt(2); }
};

class ChorusFlowerTile: public Tile
{
public:
	ChorusFlowerTile(): Tile(CHORUS_FLOWER, T_chorus_flower, Material::vegetable) { setTicking(true); }
	int getTexture(int, int data) { return data >= 5 ? T_chorus_flower_dead : tex; }
	bool isSolidRender() { return false; }
	int getRenderLayer() { return RENDERLAYER_ALPHATEST; }
	bool holds(Level* level, int x, int y, int z) {
		const int b = level->getTile(x, y - 1, z);
		if (b == CHORUS_PLANT || b == Tile::whiteStone->id) return true;
		int n = 0;
		for (int f = 2; f < 6; ++f) n += level->getTile(x + SX[f], y, z + SZ[f]) == CHORUS_PLANT;
		return b == 0 && n == 1;
	}
	bool mayPlace(Level* level, int x, int y, int z, unsigned char) { return Tile::mayPlace(level, x, y, z) && holds(level, x, y, z); }
	void neighborChanged(Level* level, int x, int y, int z, int) { if (!level->isGeneratingTerrain && !holds(level, x, y, z)) { spawnResources(level, x, y, z, 0); level->setTile(x, y, z, 0); } }
	void tick(Level* level, int x, int y, int z, Random* r) {
		const int age = level->getData(x, y, z);
		if (age >= 5 || y > 120 || !level->isEmptyTile(x, y + 1, z)) return;
		int tall = 0;
		while (tall < 5 && level->getTile(x, y - 1 - tall, z) == CHORUS_PLANT) ++tall;
		if (tall < 2 || (tall < 5 && r->nextInt(5) >= tall)) { level->setTile(x, y, z, CHORUS_PLANT); level->setTileAndData(x, y + 1, z, id, age); return; }
		int arms = 0;
		level->setTile(x, y, z, CHORUS_PLANT);
		for (int i = r->nextInt(4); i >= 0 && age < 4; --i) {
			const int f = 2 + r->nextInt(4), nx = x + SX[f], nz = z + SZ[f];
			if (!level->isEmptyTile(nx, y, nz) || !level->isEmptyTile(nx, y - 1, nz)) continue;
			level->setTileAndData(nx, y, nz, id, age + 1); ++arms;
		}
		if (!arms) level->setTileAndData(x, y, z, id, 5);
	}
};

class GrassPathTile: public BoxTile
{
public:
	GrassPathTile(): BoxTile(GRASS_PATH, T_grass_path_side, Material::dirt) {}
	int getTexture(int face, int) { return face == 0 ? 2 : face == 1 ? T_grass_path_top : tex; }
	bool select(LevelSource*, int, int, int, int, int i) { if (i) return false; part(0, 0, 0, 0, 16, 15, 16); return true; }
	int getResource(int, Random*) { return Tile::dirt->id; }
	void neighborChanged(Level* level, int x, int y, int z, int) { if (level->getMaterial(x, y + 1, z)->isSolid()) level->setTile(x, y, z, Tile::dirt->id); }
};

/** Throw an ender pearl at it: BigStructures::gateway says where they stand, ThrownEnderpearl where they lead. */
class EndGatewayTile: public Tile
{
public:
	EndGatewayTile(): Tile(END_GATEWAY, 8 + 12 * 16, Material::portal) {}
	bool isSolidRender() { return false; }
	int getResourceCount(Random*) { return 0; }
	void animateTick(Level* level, int x, int y, int z, Random* r) { for (int i = 0; i < 3; ++i) level->addParticle(PARTICLETYPE(portal), x + r->nextFloat(), y + r->nextFloat(), z + r->nextFloat(), (r->nextFloat() - 0.5f) * 2, (r->nextFloat() - 0.5f) * 2, (r->nextFloat() - 0.5f) * 2); }
};

class FrostedIceTile: public Tile
{
public:
	FrostedIceTile(): Tile(FROSTED_ICE, 67, Material::ice) { friction = 0.98f; }
	bool isSolidRender() { return false; }
	int getRenderLayer() { return RENDERLAYER_BLEND; }
	int getResourceCount(Random*) { return 0; }
	void onPlace(Level* level, int x, int y, int z) { level->addToTickNextTick(x, y, z, id, 60 + level->random.nextInt(60)); }
	void tick(Level* level, int x, int y, int z, Random* r) { const int d = level->getData(x, y, z); if (d < 3) { level->setDataNoUpdate(x, y, z, d + 1); level->addToTickNextTick(x, y, z, id, 20 + r->nextInt(20)); } else level->setTile(x, y, z, Tile::water->id); }
};

class ShulkerBoxTile: public Tile
{
public:
	ShulkerBoxTile(): Tile(SHULKER_BOX, T_shulker_top_white, Material::stone), clicked(1) {}
	static int dye(int d) { static const int C[] = { 0xF9FFFE, 0xF9801D, 0xC74EBD, 0x3AB3DA, 0xFED83D, 0x80C71F, 0xF38BAA, 0x474F52, 0x9D9D97, 0x169C9C, 0x8932B8, 0x3C44AA, 0x835432, 0x5E7C16, 0xB02E26, 0x1D1D21 }; return C[d & 15]; }
	int getColor(LevelSource* level, int x, int y, int z) { return dye(level->getData(x, y, z)); }
	void onPlace(Level* level, int x, int y, int z) { entity(level, x, y, z, id); }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getPlacedOnFaceDataValue(Level*, int, int, int, int face, float, float, float, int item) { clicked = face; return item; }
	void setPlacedBy(Level* level, int x, int y, int z, Mob*) { entity(level, x, y, z, id)->v[0] = clicked == 1 ? 0 : clicked == 0 ? 1 : clicked; }
	bool use(Level* level, int x, int y, int z, Player* player) {
		JavaTileEntity* e = entity(level, x, y, z, id);
		const int f = e->face();
		if (!level->isSolidBlockingTile(x + SX[f], y + SY[f], z + SZ[f])) player->openContainer(e); // the lid needs room
		return true;
	}
	/// Its things fall out: an item here can't carry them
	void onRemove(Level* level, int x, int y, int z) {
		if (JavaTileEntity* e = JavaBoxes::java(level, x, y, z)) for (int i = 0; i < 27; ++i) { ItemInstance* it = e->getItem(i); if (it && !it->isNull() && !level->isClientSide) { level->addEntity(new ItemEntity(level, x + 0.5f, y + 0.5f, z + 0.5f, *it)); e->clearSlot(i); } }
		level->removeTileEntity(x, y, z);
	}
protected:
	int getSpawnResourcesAuxValue(int data) { return data; }
	int clicked;
};

ItemInstance JavaTiles::itemOf(int tile, int data) {
	static const short OTHER[][2] = { { 26, 355 }, { 55, 331 }, { 59, 295 }, { 62, 61 }, { 63, 323 }, { 64, 324 }, { 68, 323 }, { 71, 330 }, { 74, 73 }, { 75, 76 }, { 83, 338 }, { 92, 354 }, { 93, 356 }, { 94, 356 }, { 104, 361 }, { 105, 362 },
		{ 115, 372 }, { 117, 379 }, { 118, 380 }, { 124, 123 }, { 132, 287 }, { 140, 390 }, { 141, 391 }, { 142, 392 }, { 144, 397 }, { 149, 404 }, { 150, 404 }, { 43, 44 }, { 125, 126 }, { 181, 182 }, { 176, 425 }, { 177, 425 }, { 178, 151 },
		{ 193, 427 }, { 194, 428 }, { 195, 429 }, { 196, 430 }, { 197, 431 }, { 207, 434 }, { 60, 3 },
		{ 8, 0 }, { 9, 0 }, { 10, 0 }, { 11, 0 }, { 34, 0 }, { 36, 0 }, { 51, 0 }, { 90, 0 }, { 119, 0 }, { 209, 0 }, { 95, -1 } };
	ItemInstance out;
	out.setNull();
	int id = tile, aux = 0;
	for (unsigned i = 0; i < sizeof(OTHER) / sizeof(OTHER[0]); ++i) if (OTHER[i][0] == tile && OTHER[i][1] >= 0) id = OTHER[i][1];
	if (tile == 127) { id = 351; aux = 3; }
	if (id <= 0 || !Item::items[id]) return out;
	if (id == tile || id == 44 || id == 126 || id == 182) {
		ItemInstance probe(id, 1, data);
		if (probe.isStackedByData()) aux = Tile::tiles[tile]->cloneData(data);
	}
	return ItemInstance(id, 1, aux);
}

int JavaTiles::shulkerDye(int data) { return ShulkerBoxTile::dye(data); }

/// Four colours to an id: bits 2 and 3 which, 0 and 1 the way it is turned
class GlazedTile: public BoxTile
{
public:
	GlazedTile(int id): BoxTile(id, T_glazed_terracotta_white + (id - GLAZED) * 4, Material::stone) {}
	int getTexture(int, int data) { return tex + (data >> 2 & 3); }
	int getRenderLayer() { return RENDERLAYER_OPAQUE; }
	bool isSolidRender() { return true; }
	bool isCubeShaped() { return true; }
	bool select(LevelSource*, int, int, int, int data, int i) { if (i) return false; part(0, 0, 0, 0, 16, 16, 16); turn = data & 3; return true; }
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { level->setData(x, y, z, (level->getData(x, y, z) & 12) | ((lookWay(by) + 2) & 3)); }
protected:
	int getSpawnResourcesAuxValue(int data) { return data & 12; }
};

static Tile* add(Tile* t, float hard, float blast, const Tile::SoundType& sound) {
	t->init()->setDestroyTime(hard)->setExplodeable(blast)->setSoundType(sound)->setCategory(ItemCategory::Decorations)->setDescriptionId("java");
	return t;
}

void JavaTiles::initMore() {
	Redstone::initTiles();
	add(new SpawnerTile(), 5, 0, Tile::SOUND_METAL);
	add(new InfestedTile(), 0.75f, 0, Tile::SOUND_STONE);
	add(new BrewingTile(), 0.5f, 0, Tile::SOUND_STONE)->setLightEmission(0.125f);
	add(new CocoaTile(), 0.2f, 5, Tile::SOUND_WOOD);
	add(new EnderChestTile(), 22.5f, 1000, Tile::SOUND_STONE)->setLightEmission(0.5f);
	add(new TrappedChestTile(), 2.5f, 0, Tile::SOUND_WOOD);
	add(new BeaconTile(), 3, 0, Tile::SOUND_GLASS)->setLightEmission(1.0f);
	add(new FlowerPotTile(), 0, 0, Tile::SOUND_STONE);
	add(new SkullTile(), 1, 0, Tile::SOUND_STONE);
	add(new EndRodTile(), 0, 0, Tile::SOUND_WOOD)->setLightEmission(0.9375f);
	add(new ChorusPlantTile(), 0.4f, 0, Tile::SOUND_WOOD);
	add(new ChorusFlowerTile(), 0.4f, 0, Tile::SOUND_WOOD);
	add(new GrassPathTile(), 0.65f, 0, Tile::SOUND_GRASS);
	add(new FrostedIceTile(), 0.5f, 0, Tile::SOUND_GLASS);
	add(new EndGatewayTile(), -1, 6000000, Tile::SOUND_STONE);
	Tile::tiles[END_GATEWAY]->setLightEmission(1.0f);
	add(new ShulkerBoxTile(), 2, 0, Tile::SOUND_STONE);
	for (int i = 0; i < 4; ++i) add(new GlazedTile(GLAZED + i), 1.4f, 0, Tile::SOUND_STONE);
	static const short KEEP[] = { DISPENSER, DROPPER, HOPPER, NOTE_BLOCK, JUKEBOX, COMPARATOR, OBSERVER, SPAWNER, BREWING_STAND, BEACON, SKULL, SHULKER_BOX, ENDER_CHEST };
	for (unsigned i = 0; i < sizeof(KEEP) / sizeof(KEEP[0]); ++i) Tile::isEntityTile[KEEP[i]] = true;
	const int many[] = { INFESTED, SHULKER_BOX, GLAZED, GLAZED + 1, GLAZED + 2, GLAZED + 3 };
	for (unsigned i = 0; i < sizeof(many) / sizeof(many[0]); ++i) Item::items[many[i]] = (new AuxDataTileItem(many[i] - 256, Tile::tiles[many[i]]))->setCategory(ItemCategory::Decorations)->setDescriptionId("java");
}

//
// golems and the wither: built out of blocks, a pumpkin or a skull last
//
static bool clearShape(Level* level, const int (*p)[3], int n) {
	for (int i = 0; i < n; ++i) { level->setTileNoUpdate(p[i][0], p[i][1], p[i][2], 0); level->setTilesDirty(p[i][0], p[i][1], p[i][2], p[i][0], p[i][1], p[i][2]); }
	return true;
}

static void appear(Level* level, int type, float x, float y, float z) {
	JavaMob* m = (JavaMob*)MobFactory::CreateMob(type, level);
	m->passive = true;
	m->moveTo(x, y, z, 0, 0);
	if (type == MobTypes::Wither) m->startSpawning();
	level->addEntity(m);
	for (int i = 0; i < 120; ++i) {
		const float px = x + level->random.nextFloat() - 0.5f, pz = z + level->random.nextFloat() - 0.5f, h = level->random.nextFloat();
		if (type == MobTypes::SnowMan) level->addParticle(PARTICLETYPE(snowshovel), px, y + h * 2.5f, pz, 0, 0, 0);
		else level->addParticle(PARTICLETYPE(snowballpoof), px, y + h * 3.9f, pz, 0, 0, 0);
	}
}

void JavaTiles::buildGolem(Level* level, int x, int y, int z) {
	if (level->isClientSide || level->isGeneratingTerrain || y < 3) return;
	const int snow = Tile::snow->id, iron = Tile::ironBlock->id;
	if (level->getTile(x, y - 1, z) == snow && level->getTile(x, y - 2, z) == snow) {
		const int p[3][3] = { { x, y, z }, { x, y - 1, z }, { x, y - 2, z } };
		clearShape(level, p, 3);
		appear(level, MobTypes::SnowMan, x + 0.5f, y - 1.95f, z + 0.5f);
	} else if (level->getTile(x, y - 1, z) == iron && level->getTile(x, y - 2, z) == iron) for (int a = 0; a < 2; ++a) {
		const int dx = a, dz = 1 - a;
		if (level->getTile(x - dx, y - 1, z - dz) != iron || level->getTile(x + dx, y - 1, z + dz) != iron) continue;
		const int p[5][3] = { { x, y, z }, { x, y - 1, z }, { x, y - 2, z }, { x - dx, y - 1, z - dz }, { x + dx, y - 1, z + dz } };
		clearShape(level, p, 5);
		appear(level, MobTypes::IronGolem, x + 0.5f, y - 1.95f, z + 0.5f);
		return;
	}
}

static bool witherSkull(Level* level, int x, int y, int z) {
	JavaTileEntity* e = level->getTile(x, y, z) == SKULL ? JavaBoxes::java(level, x, y, z) : NULL;
	return e && e->v[0] == 1;
}

void JavaTiles::buildWither(Level* level, int x, int y, int z) {
	const int sand = Tile::hellSand->id;
	if (level->isClientSide || level->difficulty == 0 || y < 3) return;
	for (int a = 0; a < 2; ++a) for (int k = -1; k < 2; ++k) {
		const int dx = a, dz = 1 - a, cx = x + dx * k, cz = z + dz * k;
		bool ok = level->getTile(cx, y - 1, cz) == sand && level->getTile(cx, y - 2, cz) == sand;
		for (int i = -1; i < 2 && ok; ++i) ok = witherSkull(level, cx + dx * i, y, cz + dz * i) && level->getTile(cx + dx * i, y - 1, cz + dz * i) == sand;
		if (!ok) continue;
		const int p[7][3] = { { cx, y, cz }, { cx - dx, y, cz - dz }, { cx + dx, y, cz + dz }, { cx, y - 1, cz }, { cx - dx, y - 1, cz - dz }, { cx + dx, y - 1, cz + dz }, { cx, y - 2, cz } };
		for (int i = 0; i < 3; ++i) level->removeTileEntity(p[i][0], p[i][1], p[i][2]);
		clearShape(level, p, 7);
		appear(level, MobTypes::Wither, cx + 0.5f, y - 1.45f, cz + 0.5f);
		return;
	}
}

void JavaTiles::creativeMore(std::vector<ItemInstance>& out) {
	static const short LIST[] = { REDSTONE, TORCH_ON, REPEATER_ITEM, COMPARATOR_ITEM, LEVER, STONE_BUTTON, WOOD_BUTTON, STONE_PLATE, WOOD_PLATE, GOLD_PLATE, IRON_PLATE, PISTON, STICKY_PISTON, OBSERVER, DISPENSER, DROPPER, HOPPER,
		LAMP, DAYLIGHT, NOTE_BLOCK, JUKEBOX, TRAPPED_CHEST, IRON_TRAPDOOR, RAIL, POWERED_RAIL, DETECTOR_RAIL, ACTIVATOR_RAIL, ENDER_CHEST, BREWING_ITEM, BEACON, FLOWER_POT_ITEM, SPAWNER, END_ROD, CHORUS_PLANT, CHORUS_FLOWER, GRASS_PATH };
	for (unsigned i = 0; i < sizeof(LIST) / sizeof(LIST[0]); ++i) out.push_back(ItemInstance(LIST[i], 1, 0));
	for (int i = 0; i < 16; ++i) out.push_back(ItemInstance(SHULKER_BOX, 1, i));
	for (int i = 0; i < 16; ++i) out.push_back(ItemInstance(GLAZED + i / 4, 1, (i & 3) << 2));
	for (int i = 0; i < 6; ++i) out.push_back(ItemInstance(INFESTED, 1, i));
}
