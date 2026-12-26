#include "JavaTiles.h"
#include "Redstone.h"
#include "BedTile.h"
#include "entity/JavaTileEntity.h"
#include "../Level.h"
#include "../Commands.h"
#include "../../Facing.h"
#include "../../entity/player/Player.h"
#include "../../entity/player/Inventory.h"
#include "../../item/ItemCategory.h"

using namespace JavaId;
using namespace JavaTex;

#define SX Facing::STEP_X
#define SY Facing::STEP_Y
#define SZ Facing::STEP_Z

static const int WAY[4] = { 3, 4, 2, 5 };
static JavaTileEntity* entity(Level* level, int x, int y, int z, int id) {
	JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
	if (!e) level->setTileEntity(x, y, z, e = new JavaTileEntity(id));
	return e;
}
static void redraw(Level* level, int x, int y, int z) { level->setTilesDirty(x, y, z, x, y, z); }

//
// tripwire
//
class TripwireHookTile: public BoxTile
{
public:
	TripwireHookTile(): BoxTile(TRIPWIRE_HOOK, T_trip_wire_source, Material::decoration) {}
	int getTexture(int, int) { return box == 0 ? 4 : tex; }
	bool isSignalSource() { return true; }
	AABB* getAABB(Level*, int, int, int) { return NULL; }
	void addAABBs(Level*, int, int, int, const AABB*, std::vector<AABB>&) {}
	int getPlacedOnFaceDataValue(Level*, int, int, int, int face, float, float, float, int) { return face < 2 ? 2 : face; }
	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) { return face > 1 && Tile::mayPlace(level, x, y, z) && level->isSolidBlockingTile(x - SX[face], y, z - SZ[face]); }
	void neighborChanged(Level* level, int x, int y, int z, int) {
		const int f = level->getData(x, y, z) & 7;
		if (level->isSolidBlockingTile(x - SX[f], y, z - SZ[f])) return;
		spawnResources(level, x, y, z, 0);
		level->setTile(x, y, z, 0);
	}
	bool select(LevelSource* level, int, int, int, int data, int i) {
		// the plate, the arm, and the ring at its end: how far from the wall, across, up
		static const float P[3][6] = { { 0, 6, 1, 2, 10, 9 }, { 2, 7.2f, 5, 6, 8.8f, 6.6f }, { 6, 6, 4.5f, 9, 10, 6 } };
		if (i > 2) return false;
		const float* p = P[i];
		switch (level ? data & 7 : 3) {
			case 2: part(i, p[1], p[2], 16 - p[3], p[4], p[5], 16 - p[0]); break;
			case 3: part(i, p[1], p[2], p[0], p[4], p[5], p[3]); break;
			case 4: part(i, 16 - p[3], p[2], p[1], 16 - p[0], p[5], p[4]); break;
			default: part(i, p[0], p[2], p[1], p[3], p[5], p[4]);
		}
		return true;
	}
	int model(int data, int& over, int& around) { static const char AROUND[] = { 0, 0, 0, 2, 3, 1, 0, 0 }; over = 0; around = AROUND[data & 7]; return MODEL_HOOK + (data >> 3 & 1); }
	void setPlacedBy(Level* level, int x, int y, int z, Mob*) { check(level, x, y, z); }
	void destroy(Level* level, int x, int y, int z, int data) { if (data & 8) around(level, x, y, z, data & 7); }
	int getSpawnResourcesAuxValue(int) { return 0; }
	static void around(Level* level, int x, int y, int z, int f) { level->updateNeighborsAt(x, y, z, TRIPWIRE_HOOK); level->updateNeighborsAt(x - SX[f], y, z - SZ[f], TRIPWIRE_HOOK); }
	/// Follows the wire to the other hook; both are on while something touches it
	static void check(Level* level, int x, int y, int z) {
		const int d = level->getData(x, y, z), f = d & 7;
		if (f < 2 || f > 5) return;
		bool on = false, whole = false;
		int n = 1;
		for (; n < 42; ++n) {
			const int nx = x + SX[f] * n, nz = z + SZ[f] * n, t = level->getTile(nx, y, nz);
			if (t == TRIPWIRE_HOOK) { whole = n > 1 && (level->getData(nx, y, nz) & 7) == (f ^ 1); break; }
			if (t != TRIPWIRE) break;
			if (level->getData(nx, y, nz) & 1) on = true;
		}
		on = on && whole;
		for (int e = 0; e < (whole ? 2 : 1); ++e) {
			const int hx = e ? x + SX[f] * n : x, hz = e ? z + SZ[f] * n : z, was = level->getData(hx, y, hz), now = (was & 7) | (on ? 8 : 0);
			if (was == now) continue;
			level->setData(hx, y, hz, now);
			redraw(level, hx, y, hz);
			around(level, hx, y, hz, was & 7);
			level->playSound(hx + 0.5f, y + 0.5f, hz + 0.5f, on ? "block.tripwire.click_on" : "block.tripwire.click_off", 0.4f, on ? 0.6f : 0.5f);
		}
	}
	/// Every hook that a piece of wire at this place could belong to
	static void checkFrom(Level* level, int x, int y, int z) {
		for (int f = 2; f < 6; ++f) for (int n = 1; n < 42; ++n) {
			const int nx = x + SX[f] * n, nz = z + SZ[f] * n, t = level->getTile(nx, y, nz);
			if (t == TRIPWIRE_HOOK) { if ((level->getData(nx, y, nz) & 7) == (f ^ 1)) check(level, nx, y, nz); break; }
			if (t != TRIPWIRE) break;
		}
	}
};

/// Data: 1 while touched
class TripwireTile: public BoxTile
{
public:
	TripwireTile(): BoxTile(TRIPWIRE, T_trip_wire, Material::decoration) {}
	int getTexture(int, int) { return tex; }
	AABB* getAABB(Level*, int, int, int) { return NULL; }
	void addAABBs(Level*, int, int, int, const AABB*, std::vector<AABB>&) {}
	int getResource(int, Random*) { return 287; }
	int getSpawnResourcesAuxValue(int) { return 0; }
	static bool joins(LevelSource* l, int x, int y, int z) { const int t = l->getTile(x, y, z); return t == TRIPWIRE || t == TRIPWIRE_HOOK; }
	bool select(LevelSource* level, int x, int y, int z, int, int i) {
		const bool ns = level && (joins(level, x, y, z - 1) || joins(level, x, y, z + 1)), ew = level && (joins(level, x - 1, y, z) || joins(level, x + 1, y, z));
		if (i == 0) { if (ns || !ew) part(0, 7.75f, 1, 0, 8.25f, 1.5f, 16); else part(0, 0, 1, 7.75f, 16, 1.5f, 8.25f); return true; }
		if (i == 1 && ns && ew) { part(1, 0, 1, 7.75f, 16, 1.5f, 8.25f); return true; }
		return false;
	}
	void onPlace(Level* level, int x, int y, int z) { TripwireHookTile::checkFrom(level, x, y, z); }
	void entityInside(Level* level, int x, int y, int z, Entity*) { if (!level->isClientSide && !(level->getData(x, y, z) & 1)) set(level, x, y, z, 1); }
	void tick(Level* level, int x, int y, int z, Random*) {
		if (level->isClientSide || !(level->getData(x, y, z) & 1)) return;
		if (!level->getEntities(NULL, AABB((float)x, (float)y, (float)z, x + 1.0f, y + 0.25f, z + 1.0f)).empty()) { level->addToTickNextTick(x, y, z, id, 10); return; }
		set(level, x, y, z, 0);
	}
	void playerDestroy(Level* level, Player* player, int x, int y, int z, int data) {
		Tile::playerDestroy(level, player, x, y, z, data);
	}
	void destroy(Level* level, int x, int y, int z, int) { TripwireHookTile::checkFrom(level, x, y, z); }
private:
	void set(Level* level, int x, int y, int z, int on) {
		level->setData(x, y, z, on);
		TripwireHookTile::checkFrom(level, x, y, z);
		if (on) level->addToTickNextTick(x, y, z, id, 10);
	}
};

//
// banners: the cloth is drawn by the entity
//
class BannerTile: public Tile
{
public:
	BannerTile(int id): Tile(id, 4, Material::wood), color(0), words(0) { setShape(0.25f, 0, 0.25f, 0.75f, 1, 0.75f); }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderShape() { return SHAPE_INVISIBLE; }
	AABB* getAABB(Level*, int, int, int) { return NULL; }
	void addAABBs(Level*, int, int, int, const AABB*, std::vector<AABB>&) {}
	void updateShape(LevelSource* level, int x, int y, int z) {
		if (id == BANNER) { setShape(0.25f, 0, 0.25f, 0.75f, 1, 0.75f); return; }
		switch (level->getData(x, y, z) & 7) {
			case 2: setShape(0, 0, 0.875f, 1, 0.78f, 1); break; case 3: setShape(0, 0, 0, 1, 0.78f, 0.125f); break;
			case 4: setShape(0.875f, 0, 0, 1, 0.78f, 1); break; default: setShape(0, 0, 0, 0.125f, 0.78f, 1);
		}
	}
	void onPlace(Level* level, int x, int y, int z) { entity(level, x, y, z, id); }
	void onRemove(Level* level, int x, int y, int z) { if (JavaTileEntity* e = JavaBoxes::java(level, x, y, z)) { color = e->v[0]; words = e->words; } level->removeTileEntity(x, y, z); }
	void neighborChanged(Level* level, int x, int y, int z, int) {
		const int f = level->getData(x, y, z) & 7;
		if (id == BANNER ? level->getMaterial(x, y - 1, z)->isSolid() : level->getMaterial(x - SX[f], y, z - SZ[f])->isSolid()) return;
		spawnResources(level, x, y, z, 0, 1);
		level->setTile(x, y, z, 0);
	}
	void spawnResources(Level* level, int x, int y, int z, int, float) {
		JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
		ItemInstance it(425, 1, e ? e->v[0] : color);
		it.text = e ? e->words : words;
		popResource(level, x, y, z, it);
	}
private:
	int color; unsigned short words;
};

//
// command and structure blocks. Data: the way it points, 8 when it asks the one before it
//
class CommandTile: public Tile
{
public:
	CommandTile(int id, int tex): Tile(id, tex, Material::metal) {}
	int getTexture(int face) { return getTexture(face, 3); }
	int getTexture(int face, int data) { const int f = data & 7; return face == f ? tex : face == (f ^ 1) ? tex + 1 : data & 8 ? tex + 3 : tex + 2; }
	int getResourceCount(Random*) { return 0; }
	void onPlace(Level* level, int x, int y, int z) { entity(level, x, y, z, id); }
	void onRemove(Level* level, int x, int y, int z) { level->removeTileEntity(x, y, z); }
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) {
		level->setData(x, y, z, by->xRot > 50 ? 1 : by->xRot < -50 ? 0 : WAY[Mth::floor(by->yRot * 4 / 360 + 0.5f) & 3] ^ 1);
		redraw(level, x, y, z);
	}
	bool use(Level* level, int x, int y, int z, Player* player) {
		if (!player->abilities.instabuild) return false;
		entity(level, x, y, z, id);
		player->openCommand(x, y, z);
		return true;
	}
	void neighborChanged(Level* level, int x, int y, int z, int) {
		JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
		if (!e || level->isClientSide) return;
		const bool on = Redstone::power(level, x, y, z) > 0;
		if (on == (e->v[0] != 0)) return;
		e->v[0] = on; e->setChanged();
		if (on && id == COMMAND) level->addToTickNextTick(x, y, z, id, 1);
	}
	void tick(Level* level, int x, int y, int z, Random*) { if (id == COMMAND && !level->isClientSide) JavaBoxes::command(level, x, y, z); }
};

void JavaBoxes::command(Level* level, int x, int y, int z) {
	static bool busy = false;
	if (busy) return; // a command that sets off another waits for its turn
	busy = true;
	int last = 1;
	for (int n = 0; n < 128; ++n) {
		JavaTileEntity* e = java(level, x, y, z);
		const int t = level->getTile(x, y, z), d = level->getData(x, y, z);
		if (!e || (n ? t != COMMAND_CHAIN : t != COMMAND && t != COMMAND_REPEAT && t != COMMAND_CHAIN)) break;
		if (n && !e->v[0] && !e->v[2]) break;
		if ((d & 8) && !last) e->v[1] = 0;
		else {
			std::string said;
			const std::string line = ItemInstance::words(e->words);
			const int went = line.empty() ? 1 : Commands::run(level, x + 0.5f, (float)y, z + 0.5f, line, said);
			if (java(level, x, y, z) != e) break; // it took itself away
			e->v[1] = Mth::Min(went, 15);
		}
		last = e->v[1];
		x += SX[d & 7]; y += SY[d & 7]; z += SZ[d & 7];
	}
	busy = false;
}

class StructureTile: public Tile
{
public:
	StructureTile(): Tile(STRUCTURE, T_structure_block, Material::metal) {}
	int getResourceCount(Random*) { return 0; }
	void onPlace(Level* level, int x, int y, int z) { JavaTileEntity* e = entity(level, x, y, z, id); if (!e->v[0]) e->v[0] = e->v[1] = e->v[2] = 5; }
	void onRemove(Level* level, int x, int y, int z) { level->removeTileEntity(x, y, z); }
	bool use(Level* level, int x, int y, int z, Player* player) { if (!player->abilities.instabuild) return false; entity(level, x, y, z, id); player->openStructure(x, y, z); return true; }
};

/// Nothing to see: a wall nobody gets through, or a place a structure leaves alone
class UnseenTile: public Tile
{
public:
	UnseenTile(int id, int tex, const Material* m): Tile(id, tex, m) { if (id == STRUCTURE_VOID) setShape(0.3f, 0.3f, 0.3f, 0.7f, 0.7f, 0.7f); }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderShape() { return SHAPE_INVISIBLE; }
	int getResourceCount(Random*) { return 0; }
	AABB* getAABB(Level* level, int x, int y, int z) { return id == BARRIER ? Tile::getAABB(level, x, y, z) : NULL; }
	void addAABBs(Level* level, int x, int y, int z, const AABB* area, std::vector<AABB>& boxes) { if (id == BARRIER) Tile::addAABBs(level, x, y, z, area, boxes); }
};

static Tile* add(Tile* t, float hard, float blast, const Tile::SoundType& sound) {
	t->init()->setDestroyTime(hard)->setExplodeable(blast)->setSoundType(sound)->setCategory(ItemCategory::Decorations)->setDescriptionId("java");
	return t;
}

void JavaTiles::initLast() {
	add(new TripwireHookTile(), 0, 0, Tile::SOUND_WOOD);
	add(new TripwireTile(), 0, 0, Tile::SOUND_STONE);
	add(new BannerTile(BANNER), 1, 0, Tile::SOUND_WOOD);
	add(new BannerTile(WALL_BANNER), 1, 0, Tile::SOUND_WOOD);
	add(new CommandTile(COMMAND, T_command_block_front), -1, 6000000, Tile::SOUND_METAL);
	add(new CommandTile(COMMAND_REPEAT, T_repeating_command_block_front), -1, 6000000, Tile::SOUND_METAL);
	add(new CommandTile(COMMAND_CHAIN, T_chain_command_block_front), -1, 6000000, Tile::SOUND_METAL);
	add(new StructureTile(), -1, 6000000, Tile::SOUND_METAL);
	add(new UnseenTile(BARRIER, T_barrier_face, Material::stone), -1, 6000000, Tile::SOUND_STONE);
	add(new UnseenTile(STRUCTURE_VOID, T_structure_void_face, Material::decoration), 0, 0, Tile::SOUND_STONE);
	for (int c = 0; c < 16; ++c) if (c != 14) (new BedTile(BedTile::tileOf(c)))->init()->setDestroyTime(0.2f)->setCategory(ItemCategory::Structures)->setDescriptionId("bed");
	static const short KEEP[] = { BANNER, WALL_BANNER, COMMAND, COMMAND_REPEAT, COMMAND_CHAIN, STRUCTURE };
	for (unsigned i = 0; i < sizeof(KEEP) / sizeof(KEEP[0]); ++i) Tile::isEntityTile[KEEP[i]] = true;
}

void JavaTiles::creativeLast(std::vector<ItemInstance>& out) {
	static const short LIST[] = { TRIPWIRE_HOOK, COMMAND, COMMAND_REPEAT, COMMAND_CHAIN, STRUCTURE, BARRIER, STRUCTURE_VOID };
	for (unsigned i = 0; i < sizeof(LIST) / sizeof(LIST[0]); ++i) out.push_back(ItemInstance(LIST[i], 1, 0));
}
