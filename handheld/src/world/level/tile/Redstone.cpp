#include "Redstone.h"
#include "JavaTiles.h"
#include "TorchTile.h"
#include "TrapDoorTile.h"
#include "EntityTile.h"
#include "entity/JavaTileEntity.h"
#include "../Level.h"
#include "../../Facing.h"
#include "../../entity/player/Player.h"
#include "../../entity/player/Inventory.h"
#include "../../entity/item/PrimedTnt.h"
#include "../../entity/item/ItemEntity.h"
#include "../../entity/projectile/Arrow.h"
#include "../../entity/projectile/Snowball.h"
#include "../../entity/projectile/ThrownEgg.h"
#include "../../entity/projectile/Fireball.h"
#include "../../entity/projectile/ThrownPotion.h"
#include "../../entity/ExperienceOrb.h"
#include "../../entity/Vehicles.h"
#include "../../item/ItemCategory.h"
#include "../../item/JavaItems.h"
#include "../../item/DyePowderItem.h"
#include <map>

using namespace JavaId;
using namespace JavaTex;

#define SX Facing::STEP_X
#define SY Facing::STEP_Y
#define SZ Facing::STEP_Z

// The four ways a repeater can point, in Java's order: south, west, north, east
static const int WAY[4] = { 3, 4, 2, 5 };
static int lookWay(Mob* by) { return Mth::floor(by->yRot * 4 / 360 + 0.5f) & 3; }
static int lookFace(Mob* by) { return by->xRot > 50 ? 0 : by->xRot < -50 ? 1 : WAY[lookWay(by)]; }
static void around(Level* level, int x, int y, int z, int id) { level->updateNeighborsAt(x, y, z, id); }
/// The face a lever, button or hook was put on: 6 and 7 are levers on the floor and under a ceiling that lie the other way
static int stuckTo(int data) { const int f = data & 7; return f == 6 ? 1 : f == 7 ? 0 : f; }
/// The neighbours of the block it leans on hear about it as well
static void aroundBoth(Level* level, int x, int y, int z, int id, int face) {
	around(level, x, y, z, id);
	around(level, x + SX[face], y + SY[face], z + SZ[face], id);
}
static void redraw(Level* level, int x, int y, int z) { level->setTilesDirty(x, y, z, x, y, z); }
static bool dustGives = true;

//
// power
//
bool Redstone::isSource(int t) {
	switch (t) {
		case WIRE: case LEVER: case TORCH_OFF: case TORCH_ON: case STONE_BUTTON: case WOOD_BUTTON: case STONE_PLATE: case WOOD_PLATE: case GOLD_PLATE: case IRON_PLATE:
		case REPEATER_OFF: case REPEATER_ON: case COMPARATOR: case REDSTONE_BLOCK: case DETECTOR_RAIL: case TRAPPED_CHEST: case DAYLIGHT: case DAYLIGHT_INVERTED: case OBSERVER: case TRIPWIRE_HOOK: return true;
	}
	return false;
}

static int plate(int t, int data) { return t == STONE_PLATE || t == WOOD_PLATE ? (data ? 15 : 0) : data; }
static int torchSupport(int data) { static const int F[] = { 0, 4, 5, 2, 3, 0 }; return F[data > 5 ? 0 : data]; }

static int trapped(LevelSource* level, int x, int y, int z) {
	TileEntity* te = ((Level*)level)->getTileEntity(x, y, z);
	return TileEntity::isType(te, TileEntityType::Chest) ? Mth::Min(15, ((ChestTileEntity*)te)->openCount) : 0;
}

int Redstone::weak(LevelSource* level, int x, int y, int z, int f) {
	const int t = level->getTile(x, y, z);
	if (!isSource(t)) return 0;
	const int d = level->getData(x, y, z);
	switch (t) {
		case WIRE:
			if (!dustGives || f == 1) return 0;
			if (f == 0) return d;
			{ // sideways only where it leads
				bool c[4]; int n = 0;
				for (int i = 0; i < 4; ++i) { c[i] = joins(level, x, y, z, i + 2); n += c[i]; }
				if (n == 0) return d;
				if (c[f - 2]) return d;
				return n == 1 && c[(f - 2) ^ 1] ? d : 0; // the far end of a line
			}
		case LEVER: case STONE_BUTTON: case WOOD_BUTTON: case TRIPWIRE_HOOK: return d & 8 ? 15 : 0;
		case TORCH_ON: return f == torchSupport(d) ? 0 : 15;
		case STONE_PLATE: case WOOD_PLATE: case GOLD_PLATE: case IRON_PLATE: return plate(t, d);
		case REPEATER_ON: return f == WAY[(d + 2) & 3] ? 15 : 0;
		case COMPARATOR: { if (f != WAY[(d + 2) & 3]) return 0; JavaTileEntity* e = JavaBoxes::java((Level*)level, x, y, z); return e ? e->v[0] : 0; }
		case REDSTONE_BLOCK: return 15;
		case DETECTOR_RAIL: return d & 8 ? 15 : 0;
		case TRAPPED_CHEST: return trapped(level, x, y, z);
		case DAYLIGHT: case DAYLIGHT_INVERTED: return d;
		case OBSERVER: return (d & 8) && f == ((d & 7) ^ 1) ? 15 : 0;
	}
	return 0;
}

int Redstone::strong(LevelSource* level, int x, int y, int z, int f) {
	const int t = level->getTile(x, y, z);
	if (!isSource(t)) return 0;
	const int d = level->getData(x, y, z);
	switch (t) {
		case WIRE: return weak(level, x, y, z, f);
		case LEVER: case STONE_BUTTON: case WOOD_BUTTON: case TRIPWIRE_HOOK: return (d & 8) && f == (stuckTo(d) ^ 1) ? 15 : 0;
		case TORCH_ON: return f == 1 ? 15 : 0;
		case STONE_PLATE: case WOOD_PLATE: case GOLD_PLATE: case IRON_PLATE: return f == 0 ? plate(t, d) : 0;
		case REPEATER_ON: case COMPARATOR: case OBSERVER: return weak(level, x, y, z, f);
		case DETECTOR_RAIL: return f == 0 && (d & 8) ? 15 : 0;
		case TRAPPED_CHEST: return f == 0 ? trapped(level, x, y, z) : 0;
	}
	return 0;
}

int Redstone::from(Level* level, int x, int y, int z, int side) {
	const int nx = x + SX[side], ny = y + SY[side], nz = z + SZ[side];
	const int t = level->getTile(nx, ny, nz);
	if (!t) return 0;
	int p = weak(level, nx, ny, nz, side ^ 1);
	if (p == 15 || t == REDSTONE_BLOCK || t == OBSERVER || !level->isSolidBlockingTile(nx, ny, nz)) return p;
	for (int f = 0; f < 6; ++f) p = Mth::Max(p, strong(level, nx + SX[f], ny + SY[f], nz + SZ[f], f ^ 1));
	return p;
}

int Redstone::power(Level* level, int x, int y, int z) { return powerExcept(level, x, y, z, -1); }
int Redstone::powerExcept(Level* level, int x, int y, int z, int side) {
	int p = 0;
	for (int f = 0; f < 6 && p < 15; ++f) if (f != side) p = Mth::Max(p, from(level, x, y, z, f));
	return p;
}

static bool joinsBlock(LevelSource* level, int x, int y, int z, int side) {
	const int t = level->getTile(x, y, z);
	if (t == WIRE) return true;
	if (t == REPEATER_OFF || t == REPEATER_ON) { const int w = WAY[level->getData(x, y, z) & 3]; return w == side || w == (side ^ 1); }
	if (t == OBSERVER) return (level->getData(x, y, z) & 7) == side;
	return Redstone::isSource(t);
}

bool Redstone::joins(LevelSource* level, int x, int y, int z, int f) {
	const int nx = x + SX[f], nz = z + SZ[f];
	if (joinsBlock(level, nx, y, nz, f)) return true;
	const bool wall = level->isSolidBlockingTile(nx, y, nz);
	if (!wall && level->getTile(nx, y - 1, nz) == WIRE) return true;
	return wall && !level->isSolidBlockingTile(x, y + 1, z) && level->getTile(nx, y + 1, nz) == WIRE;
}

//
// dust
//
class WireTile: public Tile
{
public:
	WireTile(): Tile(WIRE, 164, Material::decoration) { setShape(0, 0, 0, 1, 1 / 16.0f, 1); }
	AABB* getAABB(Level*, int, int, int) { return NULL; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	bool isSignalSource() { return true; }
	int getRenderShape() { return SHAPE_RED_DUST; }
	int getRenderLayer() { return RENDERLAYER_ALPHATEST; }
	int getColor(LevelSource* level, int x, int y, int z) {
		const float p = level->getData(x, y, z) / 15.0f;
		const int r = (int)((p * 0.6f + (p > 0 ? 0.4f : 0.3f)) * 255), g = (int)(Mth::clamp(p * p * 0.7f - 0.5f, 0.0f, 1.0f) * 255), b = (int)(Mth::clamp(p * p * 0.6f - 0.7f, 0.0f, 1.0f) * 255);
		return r << 16 | g << 8 | b;
	}
	int getResource(int, Random*) { return REDSTONE; }
	bool canSurvive(Level* level, int x, int y, int z) { return level->isSolidBlockingTile(x, y - 1, z) || level->getTile(x, y - 1, z) == 89 || level->getTile(x, y - 1, z) == HOPPER; }
	bool mayPlace(Level* level, int x, int y, int z, unsigned char) { return Tile::mayPlace(level, x, y, z) && canSurvive(level, x, y, z); }
	void onPlace(Level* level, int x, int y, int z) { if (!level->isClientSide && !level->isGeneratingTerrain) { spread(level, x, y, z); far_(level, x, y, z); } }
	void onRemove(Level* level, int x, int y, int z) { if (!level->isClientSide) far_(level, x, y, z); }
	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->isClientSide || level->isGeneratingTerrain || busy) return;
		if (!canSurvive(level, x, y, z)) { spawnResources(level, x, y, z, 0); level->setTile(x, y, z, 0); return; }
		if (type != id) spread(level, x, y, z);
	}
	void animateTick(Level* level, int x, int y, int z, Random* r) {
		const int d = level->getData(x, y, z);
		if (d && r->nextInt(3) == 0) level->addParticle(PARTICLETYPE(reddust), x + 0.5f + (r->nextFloat() - 0.5f) * 0.2f, y + 0.1f, z + 0.5f + (r->nextFloat() - 0.5f) * 0.2f, d / 15.0f * 0.6f + 0.4f, 0, 0);
	}
private:
	struct P { short x, y, z; bool operator<(const P& b) const { return x != b.x ? x < b.x : y != b.y ? y < b.y : z < b.z; } };
	static bool busy;

	/// The dust it touches: beside it, and one step up or down
	static int links(Level* level, const P& p, P* out) {
		int n = 0;
		const bool open = !level->isSolidBlockingTile(p.x, p.y + 1, p.z);
		for (int f = 2; f < 6; ++f) {
			const P a = { (short)(p.x + SX[f]), p.y, (short)(p.z + SZ[f]) };
			if (level->getTile(a.x, a.y, a.z) == WIRE) out[n++] = a;
			const bool wall = level->isSolidBlockingTile(a.x, a.y, a.z);
			const P u = { a.x, (short)(a.y + 1), a.z }, d = { a.x, (short)(a.y - 1), a.z };
			if (wall && open && level->getTile(u.x, u.y, u.z) == WIRE) out[n++] = u;
			if (!wall && level->getTile(d.x, d.y, d.z) == WIRE) out[n++] = d;
		}
		return n;
	}

	/// Works out a whole patch of dust in one go, then tells the neighbours of what changed
	void spread(Level* level, int x, int y, int z) {
		std::map<P, int> net; // place, new strength
		std::vector<P> todo, level_[16];
		const P p0 = { (short)x, (short)y, (short)z };
		net[p0] = 0; todo.push_back(p0);
		P next[12];
		for (unsigned i = 0; i < todo.size() && todo.size() < 600; ++i)
			for (int k = links(level, todo[i], next) - 1; k >= 0; --k)
				if (net.insert(std::make_pair(next[k], 0)).second) todo.push_back(next[k]);
		dustGives = false;
		for (unsigned i = 0; i < todo.size(); ++i) {
			const int s = Redstone::power(level, todo[i].x, todo[i].y, todo[i].z);
			net[todo[i]] = s;
			if (s) level_[s].push_back(todo[i]);
		}
		dustGives = true;
		for (int s = 15; s > 1; --s)
			for (unsigned i = 0; i < level_[s].size(); ++i) {
				const P p = level_[s][i];
				if (net[p] != s) continue;
				for (int k = links(level, p, next) - 1; k >= 0; --k) {
					std::map<P, int>::iterator it = net.find(next[k]);
					if (it != net.end() && it->second < s - 1) { it->second = s - 1; level_[s - 1].push_back(next[k]); }
				}
			}
		std::vector<P> changed;
		for (std::map<P, int>::iterator it = net.begin(); it != net.end(); ++it) {
			const P& p = it->first;
			if (level->getData(p.x, p.y, p.z) == it->second) continue;
			level->setDataNoUpdate(p.x, p.y, p.z, it->second);
			redraw(level, p.x, p.y, p.z);
			changed.push_back(p);
		}
		for (unsigned i = 0; i < changed.size(); ++i) {
			const P& p = changed[i];
			around(level, p.x, p.y, p.z, id);
			for (int f = 0; f < 6; ++f) if (level->isSolidBlockingTile(p.x + SX[f], p.y + SY[f], p.z + SZ[f])) around(level, p.x + SX[f], p.y + SY[f], p.z + SZ[f], id);
		}
	}
	/// Dust a step up or down has to look again when this piece comes or goes
	void far_(Level* level, int x, int y, int z) {
		for (int f = 0; f < 6; ++f) around(level, x + SX[f], y + SY[f], z + SZ[f], id);
		const bool mine = level->getTile(x, y, z) == id;
		if (mine) return;
		for (int f = 2; f < 6; ++f) for (int dy = -1; dy < 2; ++dy) if (level->getTile(x + SX[f], y + dy, z + SZ[f]) == id) spread(level, x + SX[f], y + dy, z + SZ[f]);
	}
};
bool WireTile::busy = false;

class RedstoneItem: public Item
{
public:
	RedstoneItem(): Item(REDSTONE - 256) {}
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float, float, float) {
		if (level->getTile(x, y, z) != Tile::topSnow->id) { x += SX[face]; y += SY[face]; z += SZ[face]; if (!level->isEmptyTile(x, y, z)) return false; }
		if (!Tile::tiles[WIRE]->mayPlace(level, x, y, z, 1)) return false;
		level->setTile(x, y, z, WIRE);
		it->count--;
		return true;
	}
};

//
// things that stick to a block: data is the face they were put on, 8 when on
//
class StuckTile: public BoxTile
{
public:
	StuckTile(int id, int tex, const Material* m): BoxTile(id, tex, m) {}
	AABB* getAABB(Level*, int, int, int) { return NULL; }
	void addAABBs(Level*, int, int, int, const AABB*, std::vector<AABB>&) {}
	bool isSignalSource() { return true; }
	int getPlacedOnFaceDataValue(Level*, int, int, int, int face, float, float, float, int) { return face; }
	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) { return Tile::mayPlace(level, x, y, z) && holds(level, x, y, z, face); }
	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (holds(level, x, y, z, stuckTo(level->getData(x, y, z)))) return;
		spawnResources(level, x, y, z, level->getData(x, y, z));
		level->setTile(x, y, z, 0);
	}
protected:
	bool holds(Level* level, int x, int y, int z, int face) { face ^= 1; return level->isSolidBlockingTile(x + SX[face], y + SY[face], z + SZ[face]); }
	/// A box that stands up from the face it is on: across, along, height
	void stand(int i, int face, float a0, float b0, float h0, float a1, float b1, float h1) {
		switch (face) {
			case 0: part(i, a0, 16 - h1, b0, a1, 16 - h0, b1); break;
			case 1: part(i, a0, h0, b0, a1, h1, b1); break;
			case 2: part(i, a0, b0, 16 - h1, a1, b1, 16 - h0); break;
			case 3: part(i, a0, b0, h0, a1, b1, h1); break;
			case 4: part(i, 16 - h1, b0, a0, 16 - h0, b1, a1); break;
			default: part(i, h0, b0, a0, h1, b1, a1);
		}
	}
	void change(Level* level, int x, int y, int z, int data) {
		level->setData(x, y, z, data);
		redraw(level, x, y, z);
		aroundBoth(level, x, y, z, id, stuckTo(data) ^ 1);
	}
};

class LeverTile: public StuckTile
{
public:
	LeverTile(): StuckTile(LEVER, 16, Material::decoration) {}
	int getTexture(int face, int data) { return 16; }
	bool select(LevelSource* level, int x, int y, int z, int data, int i) {
		const int f = stuckTo(data);
		if (i) return false;
		if (f != (data & 7)) stand(0, f, 4, 5, 0, 12, 11, 8); else stand(0, f, 5, 4, 0, 11, 12, 8);
		return true;
	}
	int model(int data, int& over, int& around) {
		static const char OVER[] = { 2, 0, 1, 1, 1, 1, 0, 2 }, AROUND[] = { 2, 0, 0, 2, 3, 1, 3, 1 };
		over = OVER[data & 7]; around = AROUND[data & 7];
		return MODEL_LEVER + (data >> 3 & 1);
	}
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { const int d = level->getData(x, y, z); if (d < 2 && (lookWay(by) & 1)) { level->setData(x, y, z, d ? 6 : 7); redraw(level, x, y, z); } }
	bool use(Level* level, int x, int y, int z, Player*) {
		if (level->isClientSide) return true;
		const int d = level->getData(x, y, z) ^ 8;
		change(level, x, y, z, d);
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.lever.click", 0.3f, d & 8 ? 0.6f : 0.5f);
		return true;
	}
	void destroy(Level* level, int x, int y, int z, int data) { if (data & 8) aroundBoth(level, x, y, z, id, stuckTo(data) ^ 1); }
	int getTexture(int face) { return 96; }
};

class ButtonTile: public StuckTile
{
public:
	ButtonTile(int id, int tex): StuckTile(id, tex, Material::decoration) {}
	int getTexture(int, int) { return tex; }
	bool select(LevelSource* level, int x, int y, int z, int data, int i) { if (i) return false; if (!level) { part(0, 5, 6, 6, 11, 10, 10); return true; } stand(0, data & 7, 5, 6, 0, 11, 10, data & 8 ? 1.0f : 2.0f); return true; }
	bool use(Level* level, int x, int y, int z, Player*) {
		const int d = level->getData(x, y, z);
		if ((d & 8) || level->isClientSide) return true;
		change(level, x, y, z, d | 8);
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, id == STONE_BUTTON ? "block.stone_button.click_on" : "block.wood_button.click_on", 0.3f, 0.6f);
		level->addToTickNextTick(x, y, z, id, id == STONE_BUTTON ? 20 : 30);
		return true;
	}
	void tick(Level* level, int x, int y, int z, Random*) {
		const int d = level->getData(x, y, z);
		if (!(d & 8) || level->isClientSide) return;
		if (id == WOOD_BUTTON) { // an arrow holds it down
			EntityList near;
			if (level->getEntitiesOfType(EntityTypes::IdArrow, AABB((float)x, (float)y, (float)z, x + 1.0f, y + 1.0f, z + 1.0f), near)) { level->addToTickNextTick(x, y, z, id, 30); return; }
		}
		change(level, x, y, z, d & 7);
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, id == STONE_BUTTON ? "block.stone_button.click_off" : "block.wood_button.click_off", 0.3f, 0.5f);
	}
	void entityInside(Level* level, int x, int y, int z, Entity* e) { if (id == WOOD_BUTTON && e->isEntityType(EntityTypes::IdArrow)) use(level, x, y, z, NULL); }
	void destroy(Level* level, int x, int y, int z, int data) { if (data & 8) aroundBoth(level, x, y, z, id, (data & 7) ^ 1); }
};

class PlateTile: public BoxTile
{
public:
	PlateTile(int id, int tex, const Material* m): BoxTile(id, tex, m) {}
	int getTexture(int, int) { return tex; }
	bool isSignalSource() { return true; }
	AABB* getAABB(Level*, int, int, int) { return NULL; }
	void addAABBs(Level*, int, int, int, const AABB*, std::vector<AABB>&) {}
	bool select(LevelSource* level, int, int, int, int data, int i) { if (i) return false; if (level) part(0, 1, 0, 1, 15, data ? 0.5f : 1, 15); else part(0, 1, 6, 1, 15, 8, 15); return true; }
	bool stands(Level* level, int x, int y, int z) { const int t = level->getTile(x, y - 1, z); return level->isSolidBlockingTile(x, y - 1, z) || (t && Tile::tiles[t]->getRenderShape() == SHAPE_FENCE); }
	bool mayPlace(Level* level, int x, int y, int z, unsigned char) { return Tile::mayPlace(level, x, y, z) && stands(level, x, y, z); }
	void neighborChanged(Level* level, int x, int y, int z, int) { if (!stands(level, x, y, z)) { spawnResources(level, x, y, z, 0); level->setTile(x, y, z, 0); } }
	void entityInside(Level* level, int x, int y, int z, Entity*) { if (!level->isClientSide && level->getData(x, y, z) == 0) check(level, x, y, z); }
	void tick(Level* level, int x, int y, int z, Random*) { if (!level->isClientSide && level->getData(x, y, z)) check(level, x, y, z); }
	void destroy(Level* level, int x, int y, int z, int data) { if (data) aroundBoth(level, x, y, z, id, 0); }
private:
	void check(Level* level, int x, int y, int z) {
		EntityList& in = level->getEntities(NULL, AABB(x + 0.125f, (float)y, z + 0.125f, x + 0.875f, y + 0.25f, z + 0.875f));
		int n = 0;
		for (unsigned i = 0; i < in.size(); ++i) if (id != STONE_PLATE || in[i]->isMob()) n += in[i]->isItemEntity() && id != WOOD_PLATE ? ((ItemEntity*)in[i])->item.count : 1;
		const int was = level->getData(x, y, z);
		int now = n ? 1 : 0;
		if (id == GOLD_PLATE) now = Mth::Min(n, 15);
		if (id == IRON_PLATE) now = (Mth::Min(n, 150) + 9) / 10;
		if (now != was) {
			level->setData(x, y, z, now);
			redraw(level, x, y, z);
			aroundBoth(level, x, y, z, id, 0);
			if (!was || !now) level->playSound(x + 0.5f, y + 0.1f, z + 0.5f, std::string(id == WOOD_PLATE ? "block.wood_pressureplate" : id == STONE_PLATE ? "block.stone_pressureplate" : "block.metal_pressureplate") + (now ? ".click_on" : ".click_off"), 0.3f, now ? 0.8f : 0.7f);
		}
		if (now) level->addToTickNextTick(x, y, z, id, id == GOLD_PLATE || id == IRON_PLATE ? 10 : 20);
	}
};

class RedTorchTile: public TorchTile
{
public:
	RedTorchTile(int id, int tex): TorchTile(id, tex) {}
	bool isSignalSource() { return true; }
	int getResource(int, Random*) { return TORCH_ON; }
	void onPlace(Level* level, int x, int y, int z) { TorchTile::onPlace(level, x, y, z); if (id == TORCH_ON) for (int f = 0; f < 6; ++f) around(level, x + SX[f], y + SY[f], z + SZ[f], id); }
	void onRemove(Level* level, int x, int y, int z) { if (id == TORCH_ON) for (int f = 0; f < 6; ++f) around(level, x + SX[f], y + SY[f], z + SZ[f], id); }
	void neighborChanged(Level* level, int x, int y, int z, int type) {
		TorchTile::neighborChanged(level, x, y, z, type);
		if (level->getTile(x, y, z) == id && fed(level, x, y, z) == (id == TORCH_ON)) level->addToTickNextTick(x, y, z, id, 2);
	}
	void tick(Level* level, int x, int y, int z, Random* r) {
		if (level->isClientSide) return;
		const int d = level->getData(x, y, z);
		if (d == 0) { TorchTile::tick(level, x, y, z, r); return; }
		if (fed(level, x, y, z) != (id == TORCH_ON)) return;
		if (id == TORCH_ON && burnt(level, x, y, z)) { level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.fizz", 0.5f, 2.6f); level->setTileAndData(x, y, z, TORCH_OFF, d); level->addToTickNextTick(x, y, z, TORCH_OFF, 160); return; }
		level->setTileAndData(x, y, z, id == TORCH_ON ? TORCH_OFF : TORCH_ON, d);
	}
	void animateTick(Level* level, int x, int y, int z, Random* r) {
		if (id != TORCH_ON) return;
		static const float DX[] = { 0, -0.27f, 0.27f, 0, 0, 0 }, DZ[] = { 0, 0, 0, -0.27f, 0.27f, 0 };
		const int d = level->getData(x, y, z) % 6;
		level->addParticle(PARTICLETYPE(reddust), x + 0.5f + DX[d] + (r->nextFloat() - 0.5f) * 0.2f, y + 0.7f + (d < 5 ? 0.2f : 0), z + 0.5f + DZ[d] + (r->nextFloat() - 0.5f) * 0.2f, 1, 0, 0);
	}
private:
	bool fed(Level* level, int x, int y, int z) { return Redstone::from(level, x, y, z, torchSupport(level->getData(x, y, z))) > 0; }
	/// Eight times off within three seconds and it gives up
	static bool burnt(Level* level, int x, int y, int z) {
		struct T { int x, y, z; long at; };
		static std::vector<T> list;
		const long now = level->getTime();
		int n = 0;
		for (unsigned i = 0; i < list.size();) {
			if (now - list[i].at > 60 || now < list[i].at) { list.erase(list.begin() + i); continue; }
			n += list[i].x == x && list[i].y == y && list[i].z == z; ++i;
		}
		const T t = { x, y, z, now };
		list.push_back(t);
		return n >= 7;
	}
};

/// Repeaters and comparators: bits 0 and 1 where they look to for power
class DiodeTile: public BoxTile
{
public:
	DiodeTile(int id, int tex): BoxTile(id, tex, Material::decoration) {}
	bool isSignalSource() { return true; }
	int getTexture(int face, int data) {
		if (face != 1) return 6;
		return id == COMPARATOR ? (data & 8 ? T_comparator_on : T_comparator_off) : tex;
	}
	bool select(LevelSource*, int, int, int, int, int i) { if (i) return false; part(0, 0, 0, 0, 16, 2, 16); return true; }
	int model(int data, int& over, int& around) {
		over = 0; around = data & 3;
		return id == COMPARATOR ? MODEL_COMPARATOR + (data >> 3 & 1) * 2 + (data >> 2 & 1) : MODEL_REPEATER + (id == REPEATER_ON ? 4 : 0) + (data >> 2 & 3);
	}
	bool mayPlace(Level* level, int x, int y, int z, unsigned char) { return Tile::mayPlace(level, x, y, z) && level->isSolidBlockingTile(x, y - 1, z); }
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { level->setData(x, y, z, (lookWay(by) + 2) & 3); neighborChanged(level, x, y, z, 0); }
	int getResource(int, Random*) { return id == COMPARATOR ? COMPARATOR_ITEM : REPEATER_ITEM; }
	bool use(Level* level, int x, int y, int z, Player*) {
		const int d = level->getData(x, y, z);
		if (id == COMPARATOR) { level->setData(x, y, z, d ^ 4); level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.comparator.click", 0.3f, d & 4 ? 0.5f : 0.55f); neighborChanged(level, x, y, z, 0); }
		else level->setData(x, y, z, (d & 3) | ((d + 4) & 12));
		redraw(level, x, y, z);
		return true;
	}
	void onPlace(Level* level, int x, int y, int z) { if (id == COMPARATOR && !JavaBoxes::java(level, x, y, z)) level->setTileEntity(x, y, z, new JavaTileEntity(id)); ahead(level, x, y, z); }
	void onRemove(Level* level, int x, int y, int z) { if (id == COMPARATOR) level->removeTileEntity(x, y, z); }
	void destroy(Level* level, int x, int y, int z, int data) { const int f = WAY[(data + 2) & 3]; around(level, x + SX[f], y + SY[f], z + SZ[f], id); }
	void neighborChanged(Level* level, int x, int y, int z, int) {
		if (level->isClientSide) return;
		if (!level->isSolidBlockingTile(x, y - 1, z)) { const int d = level->getData(x, y, z); spawnResources(level, x, y, z, d); level->setTile(x, y, z, 0); destroy(level, x, y, z, d); return; }
		const int d = level->getData(x, y, z);
		if (id == COMPARATOR) { JavaTileEntity* e = JavaBoxes::java(level, x, y, z); if (!e || reading(level, x, y, z, d) != e->v[0]) level->addToTickNextTick(x, y, z, id, 2); return; }
		if (locked(level, x, y, z, d)) return;
		if ((input(level, x, y, z, d) > 0) != (id == REPEATER_ON)) level->addToTickNextTick(x, y, z, id, 2 * (1 + (d >> 2 & 3)));
	}
	void tick(Level* level, int x, int y, int z, Random*) {
		if (level->isClientSide) return;
		const int d = level->getData(x, y, z);
		if (id == COMPARATOR) {
			JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
			if (!e) { level->setTileEntity(x, y, z, e = new JavaTileEntity(id)); }
			const int now = reading(level, x, y, z, d);
			if (now != e->v[0]) { e->v[0] = now; level->setData(x, y, z, (d & 7) | (now ? 8 : 0)); redraw(level, x, y, z); ahead(level, x, y, z); }
			return;
		}
		if (locked(level, x, y, z, d)) return;
		const bool fed = input(level, x, y, z, d) > 0;
		if (id == REPEATER_ON && !fed) level->setTileAndData(x, y, z, REPEATER_OFF, d);
		else if (id == REPEATER_OFF) {
			level->setTileAndData(x, y, z, REPEATER_ON, d);
			if (!fed) level->addToTickNextTick(x, y, z, REPEATER_ON, 2 * (1 + (d >> 2 & 3)));
		}
		ahead(level, x, y, z);
	}
	int getRenderLayer() { return Tile::RENDERLAYER_ALPHATEST; }
	/// Sparks at either of a running repeater's torches
	void animateTick(Level* level, int x, int y, int z, Random* r) {
		if (id != REPEATER_ON) return;
		const int d = level->getData(x, y, z), f = WAY[d & 3];
		const float back = (r->nextInt(2) ? (d >> 2 & 3) * 2 + 1 : -5) / 16.0f;
		level->addParticle(PARTICLETYPE(reddust), x + 0.5f + (r->nextFloat() - 0.5f) * 0.2f + SX[f] * back, y + 0.4f + (r->nextFloat() - 0.5f) * 0.2f, z + 0.5f + (r->nextFloat() - 0.5f) * 0.2f + SZ[f] * back, 0, 0, 0);
	}
private:
	int input(Level* level, int x, int y, int z, int d) {
		const int f = WAY[d & 3];
		const int p = Redstone::from(level, x, y, z, f);
		return p < 15 && level->getTile(x + SX[f], y, z + SZ[f]) == WIRE ? Mth::Max(p, level->getData(x + SX[f], y, z + SZ[f])) : p;
	}
	int side(Level* level, int x, int y, int z, int d, bool diodesOnly) {
		int best = 0;
		for (int k = 1; k < 4; k += 2) {
			const int f = WAY[(d + k) & 3], t = level->getTile(x + SX[f], y, z + SZ[f]);
			if (t == REPEATER_ON || t == COMPARATOR) best = Mth::Max(best, Redstone::weak(level, x + SX[f], y, z + SZ[f], f ^ 1));
			else if (!diodesOnly && t == WIRE) best = Mth::Max(best, level->getData(x + SX[f], y, z + SZ[f]));
			else if (!diodesOnly && t == REDSTONE_BLOCK) best = 15;
		}
		return best;
	}
	bool locked(Level* level, int x, int y, int z, int d) { return side(level, x, y, z, d & 3, true) > 0; }
	int reading(Level* level, int x, int y, int z, int d) {
		const int f = WAY[d & 3];
		int back = input(level, x, y, z, d), nx = x + SX[f], nz = z + SZ[f];
		int full = JavaBoxes::fullness(level, nx, y, nz);
		if (full < 0 && back < 15 && level->isSolidBlockingTile(nx, y, nz)) full = JavaBoxes::fullness(level, nx + SX[f], y, nz + SZ[f]);
		if (full >= 0) back = full;
		const int s = side(level, x, y, z, d & 3, false);
		return d & 4 ? Mth::Max(0, back - s) : back >= s ? back : 0;
	}
	void ahead(Level* level, int x, int y, int z) { const int f = WAY[(level->getData(x, y, z) + 2) & 3]; aroundBoth(level, x, y, z, id, f); }
};

class LampTile: public Tile
{
public:
	LampTile(int id, int tex): Tile(id, tex, Material::glass) {}
	int getResource(int, Random*) { return LAMP; }
	void onPlace(Level* level, int x, int y, int z) { neighborChanged(level, x, y, z, 0); }
	void neighborChanged(Level* level, int x, int y, int z, int) {
		if (level->isClientSide || level->isGeneratingTerrain) return;
		const bool on = Redstone::power(level, x, y, z) > 0;
		if (id == LAMP_ON && !on) level->addToTickNextTick(x, y, z, id, 4);
		else if (id == LAMP && on) level->setTile(x, y, z, LAMP_ON);
	}
	void tick(Level* level, int x, int y, int z, Random*) { if (id == LAMP_ON && Redstone::power(level, x, y, z) == 0) level->setTile(x, y, z, LAMP); }
};

class DaylightTile: public BoxTile
{
public:
	DaylightTile(int id): BoxTile(id, T_daylight_detector_side, Material::wood) {}
	bool isSignalSource() { return true; }
	int getTexture(int face, int) { return face == 1 ? (id == DAYLIGHT ? T_daylight_detector_top : T_daylight_detector_inverted_top) : tex; }
	bool select(LevelSource*, int, int, int, int, int i) { if (i) return false; part(0, 0, 0, 0, 16, 6, 16); return true; }
	int getResource(int, Random*) { return DAYLIGHT; }
	void onPlace(Level* level, int x, int y, int z) { level->addToTickNextTick(x, y, z, id, 1); }
	bool use(Level* level, int x, int y, int z, Player*) { level->setTile(x, y, z, id == DAYLIGHT ? DAYLIGHT_INVERTED : DAYLIGHT); return true; }
	void tick(Level* level, int x, int y, int z, Random*) {
		if (level->isClientSide) return;
		int p = level->getBrightness(LightLayer::Sky, x, y, z) - level->getSkyDarken(1);
		if (id == DAYLIGHT_INVERTED) p = 15 - p;
		else if (p > 0) { float a = level->getSunAngle(1); a += ((a < Mth::PI ? 0 : Mth::PI * 2) - a) * 0.2f; p = Mth::floor(p * Mth::cos(a) + 0.5f); }
		p = Mth::clamp(p, 0, 15);
		if (p != level->getData(x, y, z)) level->setData(x, y, z, p);
		level->addToTickNextTick(x, y, z, id, 20);
	}
};

class ObserverTile: public Tile
{
public:
	ObserverTile(): Tile(OBSERVER, T_observer_side, Material::stone) {}
	bool isSignalSource() { return true; }
	int getTexture(int face) { return getTexture(face, 3); }
	int getTexture(int face, int data) { const int f = data & 7; return face == f ? T_observer_front : face == (f ^ 1) ? (data & 8 ? T_observer_back_lit : T_observer_back) : face < 2 || f < 2 ? T_observer_top : tex; }
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { level->setData(x, y, z, lookFace(by)); see(level, x, y, z, false); }
	void onPlace(Level* level, int x, int y, int z) { if (!JavaBoxes::java(level, x, y, z)) level->setTileEntity(x, y, z, new JavaTileEntity(id)); }
	void onRemove(Level* level, int x, int y, int z) { level->removeTileEntity(x, y, z); }
	void neighborChanged(Level* level, int x, int y, int z, int) { if (!level->isClientSide) see(level, x, y, z, true); }
	void tick(Level* level, int x, int y, int z, Random*) {
		const int d = level->getData(x, y, z);
		level->setDataNoUpdate(x, y, z, d ^ 8);
		redraw(level, x, y, z);
		aroundBoth(level, x, y, z, id, (d & 7) ^ 1);
		if (!(d & 8)) level->addToTickNextTick(x, y, z, id, 2);
	}
private:
	void see(Level* level, int x, int y, int z, bool act) {
		JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
		if (!e) return;
		const int d = level->getData(x, y, z), f = d & 7, nx = x + SX[f], ny = y + SY[f], nz = z + SZ[f];
		const int now = level->getTile(nx, ny, nz) << 4 | level->getData(nx, ny, nz);
		if (now == e->v[0]) return;
		e->v[0] = now;
		if (act && !(d & 8)) level->addToTickNextTick(x, y, z, id, 2);
	}
};

//
// pistons: data is the way they push, 8 when out
//
class PistonHeadTile: public BoxTile
{
public:
	PistonHeadTile(): BoxTile(PISTON_HEAD, 108, Material::stone) {}
	int getTexture(int face, int data) { const int f = data & 7; return box == 0 && face == f ? (data & 8 ? 106 : 107) : box == 0 && face == (f ^ 1) ? 107 : 108; }
	bool select(LevelSource*, int, int, int, int data, int i) {
		if (i > 1) return false;
		static const char P[6][2][6] = { { { 0, 0, 0, 16, 4, 16 }, { 6, 4, 6, 10, 16, 10 } }, { { 0, 12, 0, 16, 16, 16 }, { 6, 0, 6, 10, 12, 10 } }, { { 0, 0, 0, 16, 16, 4 }, { 6, 6, 4, 10, 10, 16 } },
			{ { 0, 0, 12, 16, 16, 16 }, { 6, 6, 0, 10, 10, 12 } }, { { 0, 0, 0, 4, 16, 16 }, { 4, 6, 6, 16, 10, 10 } }, { { 12, 0, 0, 16, 16, 16 }, { 0, 6, 6, 12, 10, 10 } } };
		const char* p = P[Mth::Min(data & 7, 5)][i];
		part(i, p[0], p[1], p[2], p[3], p[4], p[5]);
		return true;
	}
	int getResourceCount(Random*) { return 0; }
	void destroy(Level* level, int x, int y, int z, int data) {
		const int b = (data & 7) ^ 1, bx = x + SX[b], by = y + SY[b], bz = z + SZ[b], t = level->getTile(bx, by, bz);
		if ((t == PISTON || t == STICKY_PISTON) && (level->getData(bx, by, bz) & 8)) { Tile::tiles[t]->spawnResources(level, bx, by, bz, 0); level->setTile(bx, by, bz, 0); }
	}
	void neighborChanged(Level* level, int x, int y, int z, int type) {
		const int b = (level->getData(x, y, z) & 7) ^ 1, bx = x + SX[b], by = y + SY[b], bz = z + SZ[b], t = level->getTile(bx, by, bz);
		if (t != PISTON && t != STICKY_PISTON) level->setTile(x, y, z, 0);
		else Tile::tiles[t]->neighborChanged(level, bx, by, bz, type);
	}
};

class PistonTile: public BoxTile
{
	bool sticky;
public:
	PistonTile(int id, bool sticky): BoxTile(id, 108, Material::stone), sticky(sticky) {}
	int getTexture(int face) { return getTexture(face, 1); }
	int getTexture(int face, int data) { const int f = data & 7; return face == f ? (data & 8 ? 110 : sticky ? 106 : 107) : face == (f ^ 1) ? 109 : 108; }
	bool isCubeShaped() { return true; }
	bool select(LevelSource* level, int, int, int, int data, int i) {
		if (i) return false;
		if (!(data & 8) || !level) { part(0, 0, 0, 0, 16, 16, 16); return true; }
		switch (data & 7) {
			case 0: part(0, 0, 4, 0, 16, 16, 16); break; case 1: part(0, 0, 0, 0, 16, 12, 16); break; case 2: part(0, 0, 0, 4, 16, 16, 16); break;
			case 3: part(0, 0, 0, 0, 16, 16, 12); break; case 4: part(0, 4, 0, 0, 16, 16, 16); break; default: part(0, 0, 0, 0, 12, 16, 16);
		}
		return true;
	}
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { level->setData(x, y, z, lookFace(by) ^ 1); neighborChanged(level, x, y, z, 0); }
	void neighborChanged(Level* level, int x, int y, int z, int) {
		if (level->isClientSide || level->isGeneratingTerrain || moving) return;
		const int d = level->getData(x, y, z);
		if (fed(level, x, y, z, d & 7) != ((d & 8) != 0)) level->addToTickNextTick(x, y, z, id, 1);
	}
	void tick(Level* level, int x, int y, int z, Random*) {
		if (level->isClientSide) return;
		const int d = level->getData(x, y, z), f = d & 7;
		const bool want = fed(level, x, y, z, f);
		if (want == ((d & 8) != 0)) return;
		moving = true;
		if (want) {
			if (push(level, x, y, z, f)) {
				level->setData(x, y, z, f | 8);
				level->setTileAndData(x + SX[f], y + SY[f], z + SZ[f], PISTON_HEAD, f | (sticky ? 8 : 0));
				level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.piston.extend", 0.5f, level->random.nextFloat() * 0.25f + 0.6f);
			}
		} else {
			const int hx = x + SX[f], hy = y + SY[f], hz = z + SZ[f];
			level->setData(x, y, z, f);
			if (level->getTile(hx, hy, hz) == PISTON_HEAD) level->setTile(hx, hy, hz, 0);
			if (sticky) {
				const int px = hx + SX[f], py = hy + SY[f], pz = hz + SZ[f], t = level->getTile(px, py, pz);
				if (t && movable(level, px, py, pz) == 1 && level->getTile(hx, hy, hz) == 0) {
					const int td = level->getData(px, py, pz);
					level->setTile(px, py, pz, 0);
					level->setTileAndData(hx, hy, hz, t, td);
				}
			}
			level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.piston.contract", 0.5f, level->random.nextFloat() * 0.15f + 0.6f);
		}
		moving = false;
		redraw(level, x, y, z);
		aroundBoth(level, x, y, z, id, f);
	}
	void destroy(Level* level, int x, int y, int z, int data) { const int f = data & 7; if ((data & 8) && level->getTile(x + SX[f], y + SY[f], z + SZ[f]) == PISTON_HEAD) { moving = true; level->setTile(x + SX[f], y + SY[f], z + SZ[f], 0); moving = false; } }
	int getResource(int, Random*) { return id; }
private:
	static bool moving;
	static bool fed(Level* level, int x, int y, int z, int f) {
		if (Redstone::powerExcept(level, x, y, z, f)) return true;
		return y < 127 && f != 1 && Redstone::powerExcept(level, x, y + 1, z, 0) > 0; // Java's famous oversight
	}
	/// 0 stuck fast, 1 moves, 2 breaks
	static int movable(Level* level, int x, int y, int z) {
		const int t = level->getTile(x, y, z);
		if (!t) return 2;
		if (y < 1 || y > 126) return 0;
		Tile* tile = Tile::tiles[t];
		if (t == 7 || t == 49 || t == PISTON_HEAD || t == 90 || t == ANVIL || tile->destroySpeed < 0 || level->getTileEntity(x, y, z)) return 0;
		if (t == PISTON || t == STICKY_PISTON) return level->getData(x, y, z) & 8 ? 0 : 1;
		if (tile->material->isLiquid() || tile->material->isReplaceable() || !tile->material->isSolid() || t == 18 || t == 161 || t == Tile::melon->id || t == PUMPKIN || t == LIT_PUMPKIN || t == 81 || t == CAKE || tile->getRenderShape() == SHAPE_DOOR || t == 26) return 2;
		return 1;
	}
	bool push(Level* level, int x, int y, int z, int f) {
		int n = 0;
		int px = x + SX[f], py = y + SY[f], pz = z + SZ[f];
		for (; n <= 12; ++n, px += SX[f], py += SY[f], pz += SZ[f]) {
			const int m = movable(level, px, py, pz);
			if (m == 0) return false;
			if (m == 2) break;
		}
		if (n > 12 || py < 0 || py > 126) return false;
		const int last = level->getTile(px, py, pz);
		if (last && !Tile::tiles[last]->material->isLiquid()) { Tile::tiles[last]->spawnResources(level, px, py, pz, level->getData(px, py, pz)); level->setTile(px, py, pz, 0); }
		for (int i = n; i > 0; --i) {
			const int fx = x + SX[f] * i, fy = y + SY[f] * i, fz = z + SZ[f] * i;
			const int t = level->getTile(fx, fy, fz), d = level->getData(fx, fy, fz);
			level->setTileNoUpdate(fx, fy, fz, 0);
			level->setTileAndData(fx + SX[f], fy + SY[f], fz + SZ[f], t, d);
		}
		// whoever stood in the way comes along
		const AABB way(x + SX[f] * (n + 1.0f), y + SY[f] * (n + 1.0f), z + SZ[f] * (n + 1.0f), x + SX[f] * (n + 1.0f) + 1, y + SY[f] * (n + 1.0f) + 1, z + SZ[f] * (n + 1.0f) + 1);
		EntityList list = level->getEntities(NULL, way);
		for (unsigned i = 0; i < list.size(); ++i) {
			list[i]->move((float)SX[f], (float)SY[f], (float)SZ[f]);
			if (n && level->getTile(x + SX[f] * (n + 1), y + SY[f] * (n + 1), z + SZ[f] * (n + 1)) == SLIME) { list[i]->xd += SX[f]; list[i]->yd += SY[f]; list[i]->zd += SZ[f]; }
		}
		return true;
	}
};
bool PistonTile::moving = false;

//
// dispensers, droppers, hoppers
//
static bool bonemeal(Level* level, int x, int y, int z) {
	ItemInstance one(351, 1, 15);
	one.useOn(NULL, level, x, y, z, 1, 0.5f, 1, 0.5f);
	return one.count == 0;
}

static void dispense(Level* level, JavaTileEntity* box, int x, int y, int z, int f, bool drops) {
	int slot = -1, seen = 0;
	for (int i = 0; i < 9; ++i) { ItemInstance* it = box->getItem(i); if (it && !it->isNull() && level->random.nextInt(++seen) == 0) slot = i; }
	if (slot < 0) { level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.dispenser.fail", 1, 1.2f); return; }
	ItemInstance& it = *box->getItem(slot);
	const int ax = x + SX[f], ay = y + SY[f], az = z + SZ[f], id = it.id, aux = it.getAuxValue();
	const float px = x + 0.5f + SX[f] * 0.7f, py = y + 0.5f + SY[f] * 0.7f - (SY[f] ? 0 : 0.15f), pz = z + 0.5f + SZ[f] * 0.7f;
	bool used = true;
	const char* sound = "block.dispenser.dispense";
	Entity* e = NULL;
	if (drops) {
		if (ChestTileEntity* to = JavaBoxes::at(level, ax, ay, az)) { ItemInstance one(it); one.count = 1; if (JavaBoxes::push(to, one)) { if (--it.count <= 0) box->clearSlot(slot); } return; }
		used = false;
	} else switch (id) {
		case 262: case 440: { Arrow* a = new Arrow(level, px, py, pz); if (id == 440) a->potion = aux; a->pickup = true; a->playerArrow = true; a->shoot((float)SX[f], SY[f] + 0.1f, (float)SZ[f], 1.1f, 6); e = a; sound = "block.dispenser.launch"; break; }
		case 332: { Snowball* a = new Snowball(level, px, py, pz); a->shoot((float)SX[f], SY[f] + 0.1f, (float)SZ[f], 1.1f, 6); e = a; break; }
		case 344: { ThrownEgg* a = new ThrownEgg(level, px, py, pz); a->shoot((float)SX[f], SY[f] + 0.1f, (float)SZ[f], 1.1f, 6); e = a; break; }
		case 438: case 441: { ThrownPotion* a = new ThrownPotion(level); a->potion = aux; a->lingers = id == 441; a->setPos(px, py, pz); a->shoot((float)SX[f], SY[f] + 0.1f, (float)SZ[f], 1.4f, 3); e = a; break; }
		case XP_BOTTLE: { ThrownXpBottle* a = new ThrownXpBottle(level); a->setPos(px, py, pz); a->shoot((float)SX[f], SY[f] + 0.1f, (float)SZ[f], 1.4f, 3); e = a; break; }
		case FIRE_CHARGE: { Fireball* a = new Fireball(level, false); a->setPos(px, py, pz); a->shoot((float)SX[f], (float)SY[f], (float)SZ[f], 0.9f, 2); e = a; sound = "item.firecharge.use"; break; }
		case 46: if (!level->rule(GameRule::TNT_EXPLODES)) { used = false; break; } e = new PrimedTnt(level, ax + 0.5f, ay + 0.5f, az + 0.5f); sound = "entity.tnt.primed"; break;
		case SPAWN_EGG: if (Mob* m = JavaItems::hatch(level, aux, ax + 0.5f, (float)ay, az + 0.5f)) { (void)m; break; } used = false; break;
		case WATER_BUCKET: case LAVA_BUCKET: if (level->isEmptyTile(ax, ay, az) || !level->getMaterial(ax, ay, az)->isSolid()) { level->setTileAndData(ax, ay, az, id == WATER_BUCKET ? 8 : 10, 0); it = ItemInstance(BUCKET, 1, 0); level->playSound(px, py, pz, "item.bucket.empty", 1, 1); return; } used = false; break;
		case BUCKET: if (level->getMaterial(ax, ay, az)->isLiquid() && level->getData(ax, ay, az) == 0) { const bool w = level->getMaterial(ax, ay, az) == Material::water; level->setTile(ax, ay, az, 0); it.count--; ItemInstance full(w ? WATER_BUCKET : LAVA_BUCKET, 1, 0); if (it.count <= 0) it = full; else if (!box->push(full)) level->addEntity(new ItemEntity(level, px, py, pz, full)); return; } used = false; break;
		case 259: if (level->isEmptyTile(ax, ay, az)) level->setTile(ax, ay, az, 51); else if (level->getTile(ax, ay, az) == 46 && level->rule(GameRule::TNT_EXPLODES)) { level->setTile(ax, ay, az, 0); level->addEntity(new PrimedTnt(level, ax + 0.5f, ay + 0.5f, az + 0.5f)); } it.hurt(1); if (it.count <= 0) box->clearSlot(slot); return;
		case 351: if (aux == 15 && bonemeal(level, ax, ay, az)) break; used = false; break;
		case 333: case 444: case 445: case 446: case 447: case 448: e = new Boat(level, id == 333 ? 0 : id - 443); e->moveTo(ax + 0.5f, (float)ay, az + 0.5f, 0, 0); break;
		case 328: case 342: case 343: case 407: case 408: e = new Minecart(level, id == 328 ? 0 : id == 342 ? 1 : id == 343 ? 2 : id == 407 ? 3 : 4); e->moveTo(ax + 0.5f, (float)ay, az + 0.5f, 0, 0); break;
		default: used = false;
	}
	if (!used) {
		ItemInstance one(it); one.count = 1;
		ItemEntity* d = new ItemEntity(level, px, py, pz, one);
		const float v = level->random.nextFloat() * 0.1f + 0.2f;
		d->xd = SX[f] * v; d->yd = 0.2f; d->zd = SZ[f] * v;
		e = d;
	}
	if (e) level->addEntity(e);
	level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, sound, 1, 1);
	for (int i = 0; i < 6; ++i) level->addParticle(PARTICLETYPE(smoke), px + (level->random.nextFloat() - 0.5f) * 0.4f, py + (level->random.nextFloat() - 0.5f) * 0.4f, pz + (level->random.nextFloat() - 0.5f) * 0.4f, SX[f] * 0.05f, 0, SZ[f] * 0.05f);
	if (--it.count <= 0) box->clearSlot(slot);
	box->setChanged();
}

/// Everything with slots spills them when it goes
static void spill(Level* level, int x, int y, int z) {
	JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
	if (!e || level->isClientSide) return;
	for (int i = 0; i < 27; ++i) {
		ItemInstance* it = e->getItem(i);
		if (!it || it->isNull()) continue;
		level->addEntity(new ItemEntity(level, x + 0.2f + level->random.nextFloat() * 0.6f, y + 0.5f, z + 0.2f + level->random.nextFloat() * 0.6f, *it));
		e->clearSlot(i);
	}
}

class DispenserTile: public Tile
{
public:
	DispenserTile(int id, int front, int frontV): Tile(id, 45, Material::stone), front(front), frontV(frontV) {}
	int getTexture(int face) { return getTexture(face, 3); }
	int getTexture(int face, int data) { const int f = data & 7; return face == f ? (f < 2 ? frontV : front) : face < 2 || f < 2 ? 62 : 45; }
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { level->setData(x, y, z, lookFace(by) ^ 1); }
	void onPlace(Level* level, int x, int y, int z) { if (!JavaBoxes::java(level, x, y, z)) level->setTileEntity(x, y, z, new JavaTileEntity(id)); }
	void onRemove(Level* level, int x, int y, int z) { spill(level, x, y, z); level->removeTileEntity(x, y, z); }
	bool use(Level* level, int x, int y, int z, Player* player) { if (JavaTileEntity* e = JavaBoxes::java(level, x, y, z)) player->openContainer(e); return true; }
	void neighborChanged(Level* level, int x, int y, int z, int) {
		if (level->isClientSide || level->isGeneratingTerrain) return;
		const int d = level->getData(x, y, z);
		const bool on = Redstone::power(level, x, y, z) || Redstone::power(level, x, y + 1, z);
		if (on && !(d & 8)) { level->setDataNoUpdate(x, y, z, d | 8); level->addToTickNextTick(x, y, z, id, 4); }
		else if (!on && (d & 8)) level->setDataNoUpdate(x, y, z, d & 7);
	}
	void tick(Level* level, int x, int y, int z, Random*) { JavaTileEntity* e = JavaBoxes::java(level, x, y, z); if (e && !level->isClientSide) dispense(level, e, x, y, z, level->getData(x, y, z) & 7, id == DROPPER); }
private:
	int front, frontV;
};

class HopperTile: public BoxTile
{
public:
	HopperTile(): BoxTile(HOPPER, T_hopper_outside, Material::metal) {}
	int getTexture(int face, int) { return face == 1 && box < 5 ? (box == 4 ? T_hopper_inside : T_hopper_top) : box < 4 && face == (box == 0 ? 5 : box == 1 ? 4 : box == 2 ? 3 : 2) ? T_hopper_inside : tex; }
	bool select(LevelSource*, int, int, int, int data, int i) {
		switch (i) {
			case 0: part(0, 0, 10, 0, 2, 16, 16); return true;
			case 1: part(1, 14, 10, 0, 16, 16, 16); return true;
			case 2: part(2, 2, 10, 0, 14, 16, 2); return true;
			case 3: part(3, 2, 10, 14, 14, 16, 16); return true;
			case 4: part(4, 2, 10, 2, 14, 11, 14); return true;
			case 5: part(5, 4, 4, 4, 12, 10, 12); return true;
			case 6: switch (data & 7) {
				case 2: part(6, 6, 4, 0, 10, 8, 4); break; case 3: part(6, 6, 4, 12, 10, 8, 16); break;
				case 4: part(6, 0, 4, 6, 4, 8, 10); break; case 5: part(6, 12, 4, 6, 16, 8, 10); break; default: part(6, 6, 0, 6, 10, 4, 10); }
				return true;
		}
		return false;
	}
	int getPlacedOnFaceDataValue(Level*, int, int, int, int face, float, float, float, int) { return face < 2 ? 0 : face ^ 1; }
	int getResource(int, Random*) { return HOPPER; }
	void onPlace(Level* level, int x, int y, int z) { if (!JavaBoxes::java(level, x, y, z)) level->setTileEntity(x, y, z, new JavaTileEntity(id)); neighborChanged(level, x, y, z, 0); }
	void onRemove(Level* level, int x, int y, int z) { spill(level, x, y, z); level->removeTileEntity(x, y, z); }
	bool use(Level* level, int x, int y, int z, Player* player) { if (JavaTileEntity* e = JavaBoxes::java(level, x, y, z)) player->openContainer(e); return true; }
	void neighborChanged(Level* level, int x, int y, int z, int) {
		const int d = level->getData(x, y, z), now = (d & 7) | (Redstone::power(level, x, y, z) ? 8 : 0);
		if (d != now) level->setDataNoUpdate(x, y, z, now);
	}
};

//
// notes and records
//
class NoteTile: public Tile
{
public:
	NoteTile(): Tile(NOTE_BLOCK, 74, Material::wood) {}
	void onPlace(Level* level, int x, int y, int z) { if (!JavaBoxes::java(level, x, y, z)) level->setTileEntity(x, y, z, new JavaTileEntity(id)); }
	void onRemove(Level* level, int x, int y, int z) { level->removeTileEntity(x, y, z); }
	bool use(Level* level, int x, int y, int z, Player*) { JavaTileEntity* e = JavaBoxes::java(level, x, y, z); if (e) { e->v[0] = (e->v[0] + 1) % 25; e->setChanged(); play(level, x, y, z); } return true; }
	void attack(Level* level, int x, int y, int z, Player*) { play(level, x, y, z); }
	void neighborChanged(Level* level, int x, int y, int z, int) {
		const bool on = Redstone::power(level, x, y, z) > 0, was = level->getData(x, y, z) != 0;
		if (on == was) return;
		level->setDataNoUpdate(x, y, z, on);
		if (on) play(level, x, y, z);
	}
private:
	void play(Level* level, int x, int y, int z) {
		JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
		if (!e || level->getTile(x, y + 1, z) != 0) return;
		const int below = level->getTile(x, y - 1, z);
		const Material* m = below ? Tile::tiles[below]->material : NULL;
		const char* s = "harp";
		if (m == Material::stone) s = "basedrum"; else if (m == Material::sand) s = "snare"; else if (m == Material::glass) s = "hat"; else if (m == Material::wood) s = "bass";
		if (below == 82) s = "flute"; else if (below == 41) s = "bell"; else if (below == 35) s = "guitar"; else if (below == PACKED_ICE) s = "chime"; else if (below == BONE_BLOCK) s = "xylophone";
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, std::string("block.note.") + s, 3, powf(2.0f, (e->v[0] - 12) / 12.0f));
		level->addParticle(PARTICLETYPE(note), x + 0.5f, y + 1.2f, z + 0.5f, e->v[0] / 24.0f, 0, 0);
	}
};

class JukeboxTile: public Tile
{
public:
	JukeboxTile(): Tile(JUKEBOX, 74, Material::wood) {}
	int getTexture(int face) { return face == 1 ? 75 : 74; }
	void onPlace(Level* level, int x, int y, int z) { if (!JavaBoxes::java(level, x, y, z)) level->setTileEntity(x, y, z, new JavaTileEntity(id)); }
	void onRemove(Level* level, int x, int y, int z) { eject(level, x, y, z); level->removeTileEntity(x, y, z); }
	bool use(Level* level, int x, int y, int z, Player* player) {
		JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
		if (!e) return false;
		if (e->v[0]) { eject(level, x, y, z); return true; }
		ItemInstance* it = player->inventory->getSelected();
		if (!it || it->id < RECORD_13 || it->id > RECORD_13 + 11) return false;
		e->v[0] = it->id; e->setChanged();
		if (!player->abilities.instabuild && --it->count <= 0) player->inventory->clearSlot(player->inventory->selected);
		level->setData(x, y, z, 1);
		level->levelEvent(NULL, 1005, x, y, z, e->v[0]);
		return true;
	}
private:
	void eject(Level* level, int x, int y, int z) {
		JavaTileEntity* e = JavaBoxes::java(level, x, y, z);
		if (!e || !e->v[0] || level->isClientSide) return;
		level->levelEvent(NULL, 1005, x, y, z, 0);
		level->addEntity(new ItemEntity(level, x + 0.5f, y + 1.1f, z + 0.5f, ItemInstance(e->v[0], 1, 0)));
		e->v[0] = 0; e->setChanged();
		if (level->getTile(x, y, z) == id) level->setData(x, y, z, 0);
	}
};

//
// rails: 0 to 9 as in Java; the special ones keep 8 for "on" and can't bend
//
class RailTile: public Tile
{
public:
	RailTile(int id, int tex, int texOn): Tile(id, tex, Material::decoration), texOn(texOn) { setShape(0, 0, 0, 1, 2 / 16.0f, 1); }
	AABB* getAABB(Level*, int, int, int) { return NULL; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderShape() { return SHAPE_RAIL; }
	int getRenderLayer() { return RENDERLAYER_ALPHATEST; }
	bool isSignalSource() { return id == DETECTOR_RAIL; }
	bool bends() const { return id == RAIL; }
	static bool is(int t) { return t == RAIL || t == POWERED_RAIL || t == DETECTOR_RAIL || t == ACTIVATOR_RAIL; }
	static int shapeOf(int t, int d) { return t == RAIL ? d % 10 : d & 7; }
	int getTexture(int face, int data) { return id == RAIL ? (data > 5 ? 112 : 128) : data & 8 ? texOn : tex; }
	void updateShape(LevelSource* level, int x, int y, int z) { const int s = shapeOf(id, level->getData(x, y, z)); setShape(0, 0, 0, 1, s > 1 && s < 6 ? 10 / 16.0f : 2 / 16.0f, 1); }
	bool mayPlace(Level* level, int x, int y, int z, unsigned char) { return Tile::mayPlace(level, x, y, z) && level->isSolidBlockingTile(x, y - 1, z); }
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { if (level->getData(x, y, z) == 0 && !any(level, x, y, z)) level->setData(x, y, z, lookWay(by) & 1); }
	void onPlace(Level* level, int x, int y, int z) {
		if (level->isClientSide || level->isGeneratingTerrain) return;
		settle(level, x, y, z);
		for (int f = 2; f < 6; ++f) for (int dy = -1; dy < 2; ++dy) if (is(level->getTile(x + SX[f], y + dy, z + SZ[f])) && ends(level, x + SX[f], y + dy, z + SZ[f], x, z) < 2) ((RailTile*)Tile::tiles[level->getTile(x + SX[f], y + dy, z + SZ[f])])->settle(level, x + SX[f], y + dy, z + SZ[f]);
		neighborChanged(level, x, y, z, 0);
	}
	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->isClientSide) return;
		const int d = level->getData(x, y, z), s = shapeOf(id, d);
		static const int UP[] = { 0, 0, 5, 4, 2, 3 };
		if (!level->isSolidBlockingTile(x, y - 1, z) || (s > 1 && s < 6 && !level->isSolidBlockingTile(x + SX[UP[s]], y, z + SZ[UP[s]]))) { spawnResources(level, x, y, z, 0); level->setTile(x, y, z, 0); return; }
		if (id == POWERED_RAIL || id == ACTIVATOR_RAIL) {
			const bool on = Redstone::power(level, x, y, z) > 0 || chain(level, x, y, z, d, true, 0) || chain(level, x, y, z, d, false, 0);
			if (on != ((d & 8) != 0)) {
				level->setData(x, y, z, s | (on ? 8 : 0));
				redraw(level, x, y, z);
				around(level, x, y - 1, z, id);
				if (s > 1) around(level, x, y + 1, z, id);
			}
		}
	}
	void entityInside(Level* level, int x, int y, int z, Entity* e) { if (id == DETECTOR_RAIL && !level->isClientSide && !(level->getData(x, y, z) & 8)) detect(level, x, y, z); }
	void tick(Level* level, int x, int y, int z, Random*) { if (id == DETECTOR_RAIL && !level->isClientSide && (level->getData(x, y, z) & 8)) detect(level, x, y, z); }
	void destroy(Level* level, int x, int y, int z, int data) { if (id == DETECTOR_RAIL && (data & 8)) aroundBoth(level, x, y, z, id, 0); }
protected:
	int getSpawnResourcesAuxValue(int) { return 0; }
private:
	void detect(Level* level, int x, int y, int z) {
		EntityList near;
		const int d = level->getData(x, y, z);
		const bool on = level->getEntitiesOfType(EntityTypes::IdMinecart, AABB(x + 0.2f, (float)y, z + 0.2f, x + 0.8f, y + 0.8f, z + 0.8f), near) > 0;
		if (on != ((d & 8) != 0)) { level->setData(x, y, z, (d & 7) | (on ? 8 : 0)); redraw(level, x, y, z); aroundBoth(level, x, y, z, id, 0); }
		if (on) level->addToTickNextTick(x, y, z, id, 20);
	}
	static bool any(Level* level, int x, int y, int z) { for (int f = 2; f < 6; ++f) if (near(level, x, y, z, f) > -9) return true; return false; }
	/// Height of the rail on that side: -1, 0, 1, or -10 for none
	static int near(Level* level, int x, int y, int z, int f) {
		for (int dy = 1; dy > -2; --dy) if (is(level->getTile(x + SX[f], y + dy, z + SZ[f]))) return dy;
		return -10;
	}
	/// How many of a rail's two ends already lead to another rail, the one at (nx, nz) not counted
	static int ends(Level* level, int x, int y, int z, int nx, int nz) {
		static const signed char E[10][4] = { { 0, -1, 0, 1 }, { -1, 0, 1, 0 }, { -1, 0, 1, 0 }, { -1, 0, 1, 0 }, { 0, -1, 0, 1 }, { 0, -1, 0, 1 }, { 0, 1, 1, 0 }, { 0, 1, -1, 0 }, { 0, -1, -1, 0 }, { 0, -1, 1, 0 } };
		const signed char* e = E[shapeOf(level->getTile(x, y, z), level->getData(x, y, z))];
		int n = 0;
		for (int i = 0; i < 4; i += 2) {
			const int ex = x + e[i], ez = z + e[i + 1];
			if (ex == nx && ez == nz) continue;
			for (int dy = -1; dy < 2; ++dy) if (is(level->getTile(ex, y + dy, ez))) { ++n; break; }
		}
		return n;
	}
	/// Turns towards the rails around it that still have an end free
	void settle(Level* level, int x, int y, int z) {
		int h[6]; bool c[6];
		for (int f = 2; f < 6; ++f) { h[f] = near(level, x, y, z, f); c[f] = h[f] > -9 && ends(level, x + SX[f], y + h[f], z + SZ[f], x, z) < 2; }
		const bool n = c[2], s = c[3], w = c[4], e = c[5];
		if (!n && !s && !w && !e) return;
		int shape = (n || s) && !w && !e ? 0 : (w || e) && !n && !s ? 1 : -1;
		if (bends() && shape < 0) { // a corner; one end each way
			if (s && e && !n && !w) shape = 6; else if (s && w && !n && !e) shape = 7; else if (n && w && !s && !e) shape = 8; else if (n && e && !s && !w) shape = 9;
			else shape = s && e ? 6 : s && w ? 7 : n && e ? 9 : 8;
		}
		if (shape < 0) shape = n || s ? 0 : 1;
		if (shape == 0) { if (n && h[2] == 1) shape = 4; else if (s && h[3] == 1) shape = 5; }
		else if (shape == 1) { if (e && h[5] == 1) shape = 2; else if (w && h[4] == 1) shape = 3; }
		const int d = level->getData(x, y, z), now = bends() ? shape : shape | (d & 8);
		if (d != now) { level->setData(x, y, z, now); redraw(level, x, y, z); }
	}
	/// Whether power reaches it along the line, up to eight rails away
	bool chain(Level* level, int x, int y, int z, int d, bool ahead, int far_) {
		if (far_ >= 8) return false;
		const int s = d & 7;
		bool down = true;
		switch (s) {
			case 0: z += ahead ? 1 : -1; break;
			case 1: x += ahead ? -1 : 1; break;
			case 2: if (ahead) --x; else { ++x; ++y; down = false; } break;
			case 3: if (ahead) { --x; ++y; down = false; } else ++x; break;
			case 4: if (ahead) ++z; else { --z; ++y; down = false; } break;
			case 5: if (ahead) { ++z; ++y; down = false; } else --z; break;
		}
		for (int k = 0; k < (down ? 2 : 1); ++k) {
			const int yy = y - k;
			if (level->getTile(x, yy, z) != id) continue;
			const int o = level->getData(x, yy, z), os = o & 7;
			if (((s == 0 || s > 3) != (os == 0 || os > 3))) continue;
			if (!(o & 8)) return false;
			return Redstone::power(level, x, yy, z) > 0 || chain(level, x, yy, z, o, ahead, far_ + 1);
		}
		return false;
	}
	int texOn;
};

class IronTrapdoor: public TrapDoorTile
{
public:
	IronTrapdoor(): TrapDoorTile(IRON_TRAPDOOR, Material::metal) { tex = T_iron_trapdoor; }
	bool use(Level*, int, int, int, Player*) { return false; }
};

static Tile* add(Tile* t, float hard, float blast, const Tile::SoundType& sound) {
	t->init()->setDestroyTime(hard)->setExplodeable(blast)->setSoundType(sound)->setCategory(ItemCategory::Decorations)->setDescriptionId("java");
	return t;
}

void Redstone::initTiles() {
	add(new DispenserTile(DISPENSER, 46, T_dispenser_front_vertical), 3.5f, 0, Tile::SOUND_STONE);
	add(new DispenserTile(DROPPER, T_dropper_front_horizontal, T_dropper_front_vertical), 3.5f, 0, Tile::SOUND_STONE);
	add(new HopperTile(), 3, 8, Tile::SOUND_METAL);
	add(new NoteTile(), 0.8f, 0, Tile::SOUND_WOOD);
	add(new JukeboxTile(), 2, 10, Tile::SOUND_WOOD);
	add(new RailTile(RAIL, 128, 128), 0.7f, 0, Tile::SOUND_METAL);
	add(new RailTile(POWERED_RAIL, 163, 179), 0.7f, 0, Tile::SOUND_METAL);
	add(new RailTile(DETECTOR_RAIL, 195, T_rail_detector_powered), 0.7f, 0, Tile::SOUND_METAL);
	add(new RailTile(ACTIVATOR_RAIL, T_rail_activator, T_rail_activator_powered), 0.7f, 0, Tile::SOUND_METAL);
	add(new PistonTile(PISTON, false), 0.5f, 0, Tile::SOUND_STONE);
	add(new PistonTile(STICKY_PISTON, true), 0.5f, 0, Tile::SOUND_STONE);
	add(new PistonHeadTile(), 0.5f, 0, Tile::SOUND_STONE);
	add(new WireTile(), 0, 0, Tile::SOUND_STONE);
	add(new LeverTile(), 0.5f, 0, Tile::SOUND_WOOD);
	add(new ButtonTile(STONE_BUTTON, 1), 0.5f, 0, Tile::SOUND_STONE);
	add(new ButtonTile(WOOD_BUTTON, 4), 0.5f, 0, Tile::SOUND_WOOD);
	add(new PlateTile(STONE_PLATE, 1, Material::stone), 0.5f, 0, Tile::SOUND_STONE);
	add(new PlateTile(WOOD_PLATE, 4, Material::wood), 0.5f, 0, Tile::SOUND_WOOD);
	add(new PlateTile(GOLD_PLATE, Tile::goldBlock->tex, Material::metal), 0.5f, 0, Tile::SOUND_WOOD);
	add(new PlateTile(IRON_PLATE, Tile::ironBlock->tex, Material::metal), 0.5f, 0, Tile::SOUND_WOOD);
	add(new RedTorchTile(TORCH_OFF, 115), 0, 0, Tile::SOUND_WOOD);
	add(new RedTorchTile(TORCH_ON, 99), 0, 0, Tile::SOUND_WOOD)->setLightEmission(7 / 16.0f);
	add(new DiodeTile(REPEATER_OFF, 131), 0, 0, Tile::SOUND_WOOD);
	add(new DiodeTile(REPEATER_ON, 147), 0, 0, Tile::SOUND_WOOD)->setLightEmission(0.5f);
	add(new DiodeTile(COMPARATOR, T_comparator_off), 0, 0, Tile::SOUND_WOOD);
	add(new LampTile(LAMP, T_redstone_lamp_off), 0.3f, 0, Tile::SOUND_GLASS);
	add(new LampTile(LAMP_ON, T_redstone_lamp_on), 0.3f, 0, Tile::SOUND_GLASS)->setLightEmission(1.0f);
	add(new DaylightTile(DAYLIGHT), 0.2f, 0, Tile::SOUND_WOOD);
	add(new DaylightTile(DAYLIGHT_INVERTED), 0.2f, 0, Tile::SOUND_WOOD);
	add(new ObserverTile(), 3, 0, Tile::SOUND_STONE);
	add(new IronTrapdoor(), 5, 0, Tile::SOUND_METAL);
}

void Redstone::initItems() { (new RedstoneItem())->setIcon(I_redstone_dust)->setCategory(ItemCategory::Decorations)->setDescriptionId("java"); }
