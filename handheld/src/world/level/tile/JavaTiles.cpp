#include "../../item/enchantment/Enchant.h"
#include "JavaTiles.h"
#include "Bush.h"
#include "CropTile.h"
#include "DoorTile.h"
#include "EntityTile.h"
#include "FenceGateTile.h"
#include "FenceTile.h"
#include "GlassTile.h"
#include "HeavyTile.h"
#include "StairTile.h"
#include "StemTile.h"
#include "ThinFenceTile.h"
#include "FireTile.h"
#include "entity/TileEntity.h"
#include "entity/EnchantTableEntity.h"
#include "../Level.h"
#include "../../Facing.h"
#include "../../entity/player/Player.h"
#include "../../entity/player/Inventory.h"
#include "../../item/AuxDataTileItem.h"
#include "../../item/DoorItem.h"
#include "../../item/ItemCategory.h"
#include "../../item/JavaItems.h"

using namespace JavaId;
using namespace JavaTex;

static int facingPlayer(Mob* by) { return Mth::floor(by->yRot * 4 / 360 + 0.5f) & 3; }

void BoxTile::updateShape(LevelSource* level, int x, int y, int z) {
	float a[6] = { 1, 1, 1, 0, 0, 0 };
	const int data = level->getData(x, y, z);
	for (int i = 0; select(level, x, y, z, data, i); ++i) {
		a[0] = Mth::Min(a[0], xx0); a[1] = Mth::Min(a[1], yy0); a[2] = Mth::Min(a[2], zz0);
		a[3] = Mth::Max(a[3], xx1); a[4] = Mth::Max(a[4], yy1); a[5] = Mth::Max(a[5], zz1);
	}
	setShape(a[0], a[1], a[2], a[3], a[4], a[5]);
}

void BoxTile::addAABBs(Level* level, int x, int y, int z, const AABB* area, std::vector<AABB>& boxes) {
	const int data = level->getData(x, y, z);
	for (int i = 0; select(level, x, y, z, data, i); ++i) Tile::addAABBs(level, x, y, z, area, boxes);
}

/// Whole cubes that differ by data: { side, top, bottom } for each value
struct Faces { short side, top, bottom; };
class VariantTile: public Tile
{
public:
	VariantTile(int id, const Material* m, const Faces* f, int n, int drop = -1): Tile(id, f[0].side, m), f(f), n(n), drop(drop) {}
	int getTexture(int face) { return getTexture(face, 0); }
	int getTexture(int face, int data) { const Faces& v = f[data < n ? data : 0]; return face == 0 ? v.bottom : face == 1 ? v.top : v.side; }
	int getResource(int data, Random* random) { return drop >= 0 ? drop : id; }
protected:
	int getSpawnResourcesAuxValue(int data) { return drop >= 0 ? 0 : data; }
	const Faces* f;
	int n, drop;
};

/// A family whose pictures follow each other in the sheet
class RowTile: public Tile
{
public:
	RowTile(int id, const Material* m, int first, int n): Tile(id, first, m), n(n) {}
	int getTexture(int face, int data) { return tex + (data < n ? data : 0); }
protected:
	int getSpawnResourcesAuxValue(int data) { return data; }
	int n;
};

class StoneVariants: public RowTile
{
public:
	StoneVariants(): RowTile(1, Material::stone, 1, 7) {}
	int getTexture(int face, int data) { return data > 0 && data < 7 ? T_stone + data : tex; }
	int getResource(int data, Random* random) { return data ? id : Tile::stoneBrick->id; }
protected:
	int getSpawnResourcesAuxValue(int data) { return data; }
};

class PlankVariants: public RowTile
{
public:
	PlankVariants(): RowTile(5, Material::wood, 4, 6) {}
	int getTexture(int face, int data) { return data > 0 && data < 6 ? T_planks_oak + data : tex; }
};

class ColouredGlass: public GlassTile
{
public:
	ColouredGlass(): GlassTile(STAINED_GLASS, T_glass_white, Material::glass, false) {}
	int getTexture(int face, int data) { return tex + data; }
	int getRenderLayer() { return Tile::RENDERLAYER_BLEND; }
	bool shouldRenderFace(LevelSource* level, int x, int y, int z, int face) { return HalfTransparentTile::shouldRenderFace(level, x, y, z, face); }
};

class ColouredPane: public ThinFenceTile
{
public:
	ColouredPane(): ThinFenceTile(STAINED_PANE, T_glass_white, T_glass_pane_top_white, Material::glass, false) {}
	int getTexture(int face, int data) { return tex + data; }
	int getRenderLayer() { return Tile::RENDERLAYER_BLEND; }
};

class JavaIce: public Tile
{
public:
	JavaIce(): Tile(PACKED_ICE, T_ice_packed, Material::ice) { friction = 0.98f; }
	int getResourceCount(Random* random) { return 0; }
};

class SeaLanternTile: public Tile
{
public:
	SeaLanternTile(): Tile(SEA_LANTERN, T_sea_lantern, Material::glass) {}
	int getResource(int data, Random* random) { return PRISMARINE_CRYSTALS; }
	int getResourceCount(Random* random) { return 2 + random->nextInt(2); }
};

class SlimeTile: public HalfTransparentTile
{
public:
	SlimeTile(): HalfTransparentTile(SLIME, T_slime, Material::clay, false) { friction = 0.8f; }
};

class MagmaTile: public Tile
{
public:
	MagmaTile(): Tile(MAGMA, T_magma, Material::stone) { setTicking(true); }
	/// Boils away water on top of it
	void tick(Level* level, int x, int y, int z, Random* random) {
		if (level->isClientSide || level->getMaterial(x, y + 1, z) != Material::water) return;
		level->setTile(x, y + 1, z, 0);
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.fizz", 0.5f, 2.6f + (random->nextFloat() - random->nextFloat()) * 0.8f);
		level->addParticles(PARTICLETYPE(largesmoke), 8, x + 0.5f, y + 1.25f, z + 0.5f, 0.5f, 0.25f, 0.5f, 0);
	}
	void stepOn(Level* level, int x, int y, int z, Entity* e) {
		if (!e->isMob() || level->isClientSide || (e->isPlayer() && ((Player*)e)->isSneaking())) return;
		if (e->isFireImmune() || (e->isPlayer() && ((Player*)e)->armorEnchant(Enchant::FROST_WALKER))) return;
		Mob::hurtKind = Mob::HURT_FIRE;
		e->hurt(NULL, 1);
		Mob::hurtKind = Mob::HURT_PLAIN;
	}
};

class SpongeTile: public RowTile
{
public:
	SpongeTile(): RowTile(SPONGE, Material::sponge, T_sponge, 2) {}
	void onPlace(Level* level, int x, int y, int z) { soak(level, x, y, z); }
	void neighborChanged(Level* level, int x, int y, int z, int type) { soak(level, x, y, z); }
private:
	/// Up to 64 blocks of water, no further than 7 steps
	void soak(Level* level, int x, int y, int z) {
		if (level->isClientSide || level->isGeneratingTerrain || level->getData(x, y, z) != 0) return;
		struct Step { short x, y, z, n; };
		std::vector<Step> todo;
		const Step s0 = { (short)x, (short)y, (short)z, 0 };
		todo.push_back(s0);
		int soaked = 0;
		for (unsigned i = 0; i < todo.size() && soaked < 64; ++i) {
			const Step s = todo[i];
			for (int f = 0; f < 6; ++f) {
				const Step t = { (short)(s.x + Facing::STEP_X[f]), (short)(s.y + Facing::STEP_Y[f]), (short)(s.z + Facing::STEP_Z[f]), (short)(s.n + 1) };
				if (level->getMaterial(t.x, t.y, t.z) != Material::water) continue;
				level->setTileNoUpdate(t.x, t.y, t.z, 0);
				level->setTilesDirty(t.x, t.y, t.z, t.x, t.y, t.z);
				++soaked;
				if (t.n < 7) todo.push_back(t);
			}
		}
		if (soaked) {
			level->setTileAndData(x, y, z, id, 1);
			for (unsigned i = 1; i < todo.size(); ++i) level->updateNeighborsAt(todo[i].x, todo[i].y, todo[i].z, 0);
		}
	}
};

class ConcretePowderTile: public HeavyTile
{
public:
	ConcretePowderTile(): HeavyTile(CONCRETE_POWDER, T_concrete_powder_white) {}
	int getTexture(int face, int data) { return tex + data; }
	int dustColor(int data) { static const int C[16] = { 0xFFFFFF, 0xD87F33, 0xB24CD8, 0x6699D8, 0xE5E533, 0x7FCC19, 0xF27FA5, 0x4C4C4C, 0x999999, 0x4C7F99, 0x7F3FB2, 0x334CB2, 0x664C33, 0x667F33, 0x993333, 0x191919 }; return C[data & 15]; }
	void onPlace(Level* level, int x, int y, int z) { if (!harden(level, x, y, z)) HeavyTile::onPlace(level, x, y, z); }
	void neighborChanged(Level* level, int x, int y, int z, int type) { if (!harden(level, x, y, z)) HeavyTile::neighborChanged(level, x, y, z, type); }
	void onLand(Level* level, int x, int y, int z, int data) { harden(level, x, y, z); }
protected:
	int getSpawnResourcesAuxValue(int data) { return data; }
private:
	bool harden(Level* level, int x, int y, int z) {
		for (int f = 1; f < 6; ++f)
			if (level->getMaterial(x + Facing::STEP_X[f], y + Facing::STEP_Y[f], z + Facing::STEP_Z[f]) == Material::water) {
				level->setTileAndData(x, y, z, CONCRETE, level->getData(x, y, z));
				return true;
			}
		return false;
	}
};

class PumpkinTile: public Tile
{
public:
	PumpkinTile(int id, bool lit): Tile(id, T_pumpkin_side, Material::vegetable), lit(lit) {}
	int getTexture(int face) { return getTexture(face, 0); }
	int getTexture(int face, int data) {
		static const int FRONT[4] = { 3, 4, 2, 5 };
		return face < 2 ? T_pumpkin_top : face == FRONT[data & 3] ? (lit ? T_pumpkin_face_on : T_pumpkin_face_off) : tex;
	}
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { level->setData(x, y, z, (facingPlayer(by) + 2) & 3); JavaTiles::buildGolem(level, x, y, z); }
private:
	bool lit;
};

/// Pillars that lie down when put on a side: data 0 up, 4 along x, 8 along z
class PillarTile: public Tile
{
public:
	PillarTile(int id, const Material* m, int side, int top): Tile(id, side, m), top(top) {}
	int getTexture(int face) { return face < 2 ? top : tex; }
	int getTexture(int face, int data) { const int axis = data & 12; return (axis == 4 ? face > 3 : axis == 8 ? face == 2 || face == 3 : face < 2) ? top : tex; }
	int getPlacedOnFaceDataValue(Level* level, int x, int y, int z, int face, float, float, float, int item) { return face < 2 ? 0 : face < 4 ? 8 : 4; }
private:
	int top;
};

class FlowerVariants: public Bush
{
public:
	FlowerVariants(): Bush(38, T_flower_rose) {}
	int getTexture(int face, int data) { return tex + (data < 9 ? data : 0); }
protected:
	int getSpawnResourcesAuxValue(int data) { return data; }
};

/// Two blocks high; the upper one has data 8 and takes its kind from the lower
class DoublePlantTile: public Bush
{
public:
	DoublePlantTile(): Bush(DOUBLE_PLANT, T_double_plant_sunflower_bottom, Material::replaceable_plant) { setTicking(false); setShape(0.1f, 0, 0.1f, 0.9f, 1, 0.9f); }
	int getTexture(int face, int data) { return data & 8 ? T_double_plant_sunflower_top : T_double_plant_sunflower_top + (data < 6 ? data : 0); }
	int getTexture(LevelSource* level, int x, int y, int z, int face) {
		const int data = level->getData(x, y, z);
		if (!(data & 8)) return tex + (data < 6 ? data : 0);
		const int below = level->getData(x, y - 1, z);
		return T_double_plant_sunflower_top + (below < 6 ? below : 0);
	}
	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) { return Bush::mayPlace(level, x, y, z, face) && level->isEmptyTile(x, y + 1, z); }
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { level->setTileAndData(x, y + 1, z, id, 8); }
	bool canSurvive(Level* level, int x, int y, int z) {
		if (level->getData(x, y, z) & 8) return level->getTile(x, y - 1, z) == id;
		return level->getTile(x, y + 1, z) == id && mayPlaceOn(level->getTile(x, y - 1, z));
	}
	void neighborChanged(Level* level, int x, int y, int z, int type) { if (!level->isGeneratingTerrain && !canSurvive(level, x, y, z)) level->setTile(x, y, z, 0); }
	/// Both halves go, one flower is left; tall grass and ferns leave seeds at best
	void destroy(Level* level, int x, int y, int z, int data) {
		if (data & 8) { below = level->getTile(x, y - 1, z) == id ? level->getData(x, y - 1, z) : 0; if (level->getTile(x, y - 1, z) == id) level->setTile(x, y - 1, z, 0); }
		else { below = data; if (level->getTile(x, y + 1, z) == id) level->setTile(x, y + 1, z, 0); }
	}
	int getResource(int data, Random* random) { const int kind = data & 8 ? below : data; return kind == 2 || kind == 3 ? (random->nextInt(8) == 0 ? Item::seeds_wheat->id : 0) : id; }
protected:
	int getSpawnResourcesAuxValue(int data) { const int kind = data & 8 ? below : data; return kind == 2 || kind == 3 ? 0 : kind; }
private:
	int below;
};

/// Carrots, potatoes, beetroots and nether wart
class RootCropTile: public CropTile
{
public:
	RootCropTile(int id, int first): CropTile(id, first) {}
	int last() const { return id == CARROTS || id == POTATOES ? 7 : 3; }
	int getTexture(int face, int data) {
		static const char EIGHT[8] = { 0, 0, 1, 1, 2, 2, 2, 3 }, WART[4] = { 0, 1, 1, 2 };
		return tex + (last() == 7 ? EIGHT[data & 7] : id == NETHER_WART ? WART[data & 3] : data & 3);
	}
	int getTexture(LevelSource* level, int x, int y, int z, int face) { return getTexture(face, level->getData(x, y, z)); }
	bool mayPlaceOn(int t) { return id == NETHER_WART ? t == Tile::hellSand->id : t == Tile::farmland->id; }
	bool canSurvive(Level* level, int x, int y, int z) { return id == NETHER_WART ? mayPlaceOn(level->getTile(x, y - 1, z)) : CropTile::canSurvive(level, x, y, z); }
	void growCropsToMax(Level* level, int x, int y, int z) { if (id != NETHER_WART) level->setData(x, y, z, last()); }
	void tick(Level* level, int x, int y, int z, Random* random) {
		Bush::tick(level, x, y, z, random);
		if (level->getTile(x, y, z) != id) return;
		const int age = level->getData(x, y, z);
		if (age >= last()) return;
		if (id == NETHER_WART) { if (random->nextInt(10) == 0) level->setData(x, y, z, age + 1); }
		else if (level->getRawBrightness(x, y, z) >= 9 && random->nextInt(id == BEETROOTS ? 6 : 8) == 0) level->setData(x, y, z, age + 1);
	}
	void spawnResources(Level* level, int x, int y, int z, int data, float odds) {
		if (level->isClientSide) return;
		const bool ripe = data >= last();
		Random& r = level->random;
		int more = 0;
		if (ripe) for (int i = 0; i < 3; ++i) more += r.nextInt(7) < 4;
		if (id == NETHER_WART) popResource(level, x, y, z, ItemInstance(WART_ITEM, ripe ? 2 + r.nextInt(3) : 1, 0));
		else if (id == BEETROOTS) {
			popResource(level, x, y, z, ItemInstance(BEETROOT_SEEDS, 1 + more, 0));
			if (ripe) popResource(level, x, y, z, ItemInstance(BEETROOT, 1, 0));
		} else {
			popResource(level, x, y, z, ItemInstance(id == CARROTS ? CARROT : POTATO, 1 + more, 0));
			if (ripe && id == POTATOES && r.nextInt(50) == 0) popResource(level, x, y, z, ItemInstance(POISON_POTATO, 1, 0));
		}
	}
};

class CakeTile: public Tile
{
public:
	CakeTile(): Tile(CAKE, T_cake_side, Material::cake) { setShape(1 / 16.0f, 0, 1 / 16.0f, 15 / 16.0f, 0.5f, 15 / 16.0f); }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	int getRenderLayer() { return Tile::RENDERLAYER_ALPHATEST; }
	int getTexture(int face, int data) { return face == 1 ? T_cake_top : face == 0 ? T_cake_bottom : face == 4 && data > 0 ? T_cake_inner : tex; }
	void updateShape(LevelSource* level, int x, int y, int z) { setShape((1 + level->getData(x, y, z) * 2) / 16.0f, 0, 1 / 16.0f, 15 / 16.0f, 0.5f, 15 / 16.0f); }
	void updateDefaultShape() { setShape(1 / 16.0f, 0, 1 / 16.0f, 15 / 16.0f, 0.5f, 15 / 16.0f); }
	AABB* getAABB(Level* level, int x, int y, int z) { updateShape(level, x, y, z); return Tile::getAABB(level, x, y, z); }
	int getResourceCount(Random* random) { return 0; }
	bool use(Level* level, int x, int y, int z, Player* player) {
		if (!player->foodData.needsFood()) return false;
		player->foodData.eat(2, 0.1f);
		const int bites = level->getData(x, y, z);
		if (bites >= 6) level->setTile(x, y, z, 0);
		else { level->setData(x, y, z, bites + 1); level->setTilesDirty(x, y, z, x, y, z); }
		return true;
	}
};

class CarpetTile: public RowTile
{
public:
	CarpetTile(): RowTile(CARPET, Material::cloth, 0, 16) { setShape(0, 0, 0, 1, 1 / 16.0f, 1); }
	int getTexture(int face) { return Tile::cloth->getTexture(face, 0); }
	int getTexture(int face, int data) { return Tile::cloth->getTexture(face, data); }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	bool mayPlace(Level* level, int x, int y, int z, unsigned char face) { return level->getTile(x, y - 1, z) != 0; }
	void neighborChanged(Level* level, int x, int y, int z, int type) {
		if (level->getTile(x, y - 1, z) != 0) return;
		spawnResources(level, x, y, z, level->getData(x, y, z));
		level->setTile(x, y, z, 0);
	}
};

/// Half and double slabs of one family; data 8 is the upper half
class SlabTile: public VariantTile
{
public:
	SlabTile(int id, const Material* m, const Faces* f, int n, int half, bool full): VariantTile(id, m, f, n, half), full(full) { if (!full) setShape(0, 0, 0, 1, 0.5f, 1); }
	int getTexture(int face, int data) { return VariantTile::getTexture(face, data & 7); }
	bool isSolidRender() { return full; }
	bool isCubeShaped() { return full; }
	void updateShape(LevelSource* level, int x, int y, int z) { if (!full) { const bool up = (level->getData(x, y, z) & 8) != 0; setShape(0, up ? 0.5f : 0, 0, 1, up ? 1 : 0.5f, 1); } }
	void updateDefaultShape() { if (!full) setShape(0, 0, 0, 1, 0.5f, 1); }
	AABB* getAABB(Level* level, int x, int y, int z) { updateShape(level, x, y, z); return Tile::getAABB(level, x, y, z); }
	int getResourceCount(Random* random) { return full ? 2 : 1; }
	int getPlacedOnFaceDataValue(Level* level, int x, int y, int z, int face, float cx, float cy, float cz, int item) { return !full && (face == 0 || (face != 1 && cy > 0.5f)) ? item | 8 : item; }
protected:
	int getSpawnResourcesAuxValue(int data) { return data & 7; }
	bool full;
};

class SlabItem: public AuxDataTileItem
{
	int whole;
public:
	SlabItem(int id, Tile* t, int whole): AuxDataTileItem(id, t), whole(whole) {}
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float cx, float cy, float cz) {
		const int half = whole + 1, data = level->getData(x, y, z);
		if (it->count > 0 && level->getTile(x, y, z) == half && (data & 7) == it->getAuxValue() && face == (data & 8 ? 0 : 1)) {
			if (level->isUnobstructed(AABB((float)x, (float)y, (float)z, x + 1.0f, y + 1.0f, z + 1.0f))) { level->setTileAndData(x, y, z, whole, data & 7); it->count--; }
			return true;
		}
		return AuxDataTileItem::useOn(it, player, level, x, y, z, face, cx, cy, cz);
	}
};

class WallTile: public BoxTile
{
public:
	WallTile(): BoxTile(WALL, 16, Material::stone) {}
	int getTexture(int face, int data) { return data == 1 ? 36 : 16; }
	int getRenderLayer() { return Tile::RENDERLAYER_OPAQUE; }
	bool select(LevelSource* level, int x, int y, int z, int data, int i) {
		bool n = true, s = true, w = false, e = false, up = false;
		if (level) { n = joins(level, x, y, z - 1); s = joins(level, x, y, z + 1); w = joins(level, x - 1, y, z); e = joins(level, x + 1, y, z); up = level->getTile(x, y + 1, z) != 0; }
		const bool line = (n && s && !w && !e) || (w && e && !n && !s);
		if (level && line && !up) {
			if (i > 0) return false;
			if (n) part(0, 5, 0, 0, 11, 14, 16); else part(0, 0, 0, 5, 16, 14, 11);
			return true;
		}
		if (i == 0) { part(0, 4, 0, 4, 12, 16, 12); return true; }
		if (n && --i == 0) { part(1, 5, 0, 0, 11, 14, 4); return true; }
		if (s && --i == 0) { part(2, 5, 0, 12, 11, 14, 16); return true; }
		if (w && --i == 0) { part(3, 0, 0, 5, 4, 14, 11); return true; }
		if (e && --i == 0) { part(4, 12, 0, 5, 16, 14, 11); return true; }
		return false;
	}
	void addAABBs(Level* level, int x, int y, int z, const AABB* area, std::vector<AABB>& boxes) {
		updateShape(level, x, y, z);
		yy1 = 1.5f; // can't be jumped over
		Tile::addAABBs(level, x, y, z, area, boxes);
		yy1 = 1;
	}
protected:
	int getSpawnResourcesAuxValue(int data) { return data; }
private:
	bool joins(LevelSource* level, int x, int y, int z) {
		const int t = level->getTile(x, y, z);
		if (t == id) return true;
		return t && ((Tile::tiles[t]->material->isSolidBlocking() && Tile::tiles[t]->isCubeShaped()) || Tile::tiles[t]->getRenderShape() == Tile::SHAPE_FENCE_GATE);
	}
};

/// Data: bit 0 is the way it lies, bits 2 and 3 the damage
class AnvilTile: public BoxTile
{
public:
	AnvilTile(): BoxTile(ANVIL, T_anvil_base, Material::metal) {}
	int getTexture(int face, int data) { const int wear = Mth::Min(data >> 2, 2); return face == 1 && box == 3 ? (data & 1 ? T_anvil_rot_damaged_0 : T_anvil_top_damaged_0) + wear : tex; }
	bool select(LevelSource* level, int x, int y, int z, int data, int i) {
		static const char P[4][6] = { { 2, 0, 2, 14, 4, 14 }, { 4, 4, 3, 12, 5, 13 }, { 6, 5, 4, 10, 10, 12 }, { 3, 10, 0, 13, 16, 16 } };
		if (i > 3) return false;
		const char* p = P[i];
		if (data & 1) part(i, p[2], p[1], p[0], p[5], p[4], p[3]); else part(i, p[0], p[1], p[2], p[3], p[4], p[5]);
		return true;
	}
	void setPlacedBy(Level* level, int x, int y, int z, Mob* by) { level->setData(x, y, z, (level->getData(x, y, z) << 2) | ((facingPlayer(by) + 1) & 1)); }
	bool use(Level* level, int x, int y, int z, Player* player) { player->openAnvil(x, y, z); return true; }
protected:
	int getSpawnResourcesAuxValue(int data) { return data >> 2; }
};

class CauldronTile: public BoxTile
{
public:
	CauldronTile(): BoxTile(CAULDRON, T_cauldron_side, Material::metal) {}
	int getTexture(int face, int data) { if (box < 4 && face == (box == 0 ? 5 : box == 1 ? 4 : box == 2 ? 3 : 2)) return T_cauldron_inner; return box == 5 ? Tile::water->tex : face == 1 ? (box == 4 ? T_cauldron_inner : T_cauldron_top) : face == 0 ? T_cauldron_bottom : tex; }
	bool select(LevelSource* level, int x, int y, int z, int data, int i) {
		switch (i) {
		case 0: part(0, 0, 0, 0, 2, 16, 16); return true;
		case 1: part(1, 14, 0, 0, 16, 16, 16); return true;
		case 2: part(2, 2, 0, 0, 14, 16, 2); return true;
		case 3: part(3, 2, 0, 14, 14, 16, 16); return true;
		case 4: part(4, 2, 3, 2, 14, 4, 14); return true;
		case 5: if ((data & 3) == 0) return false; part(5, 2, 6, 2, 14, 6.0f + 3 * (data & 3), 14); return true;
		}
		return false;
	}
	int getResource(int data, Random* random) { return CAULDRON_ITEM; }
	/// Puts out whoever stands in the water, for a third of it
	void entityInside(Level* level, int x, int y, int z, Entity* e) {
		const int data = level->getData(x, y, z);
		if (level->isClientSide || e->onFire <= 0 || !data || e->bb.y0 > y + (6 + 3 * data) / 16.0f) return;
		e->onFire = 0;
		level->playSound(e, "random.fizz", 0.7f, 1.6f);
		level->setData(x, y, z, data - 1);
		level->setTilesDirty(x, y, z, x, y, z);
	}
	bool use(Level* level, int x, int y, int z, Player* player) {
		ItemInstance* it = player->inventory->getSelected();
		const int data = level->getData(x, y, z);
		if (!it || it->isNull()) return false;
		if (it->id == WATER_BUCKET && data < 3) { JavaItems::swap(player, it, BUCKET); level->setData(x, y, z, 3); }
		else if (it->id == BUCKET && data == 3) { JavaItems::swap(player, it, WATER_BUCKET); level->setData(x, y, z, 0); }
		else return false;
		level->setTilesDirty(x, y, z, x, y, z);
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.splash", 0.3f, 1.2f);
		return true;
	}
};

class EnchantTableTile: public EntityTile
{
public:
	EnchantTableTile(): EntityTile(ENCHANTING_TABLE, T_enchanting_table_side, Material::stone) { setShape(0, 0, 0, 1, 0.75f, 1); }
	int getTexture(int face) { return face == 0 ? T_enchanting_table_bottom : face == 1 ? T_enchanting_table_top : tex; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	TileEntity* newTileEntity() { return new EnchantTableEntity(); }
	/// Letters fly over from the bookshelves that count
	void animateTick(Level* level, int x, int y, int z, Random* r) {
		for (int dx = -2; dx <= 2; ++dx) for (int dz = -2; dz <= 2; ++dz) {
			if ((dx > -2 && dx < 2 && dz > -2 && dz < 2) || r->nextInt(16)) continue;
			for (int dy = 0; dy <= 1; ++dy) {
				if (level->getTile(x + dx, y + dy, z + dz) != Tile::bookshelf->id) continue;
				if (!level->isEmptyTile(x + dx / 2, y, z + dz / 2)) break;
				level->addParticle(PARTICLETYPE(enchantmenttable), x + 0.5f, y + 2.0f, z + 0.5f, dx + r->nextFloat() - 0.5f, dy - r->nextFloat() - 1, dz + r->nextFloat() - 0.5f);
			}
		}
	}
	bool use(Level* level, int x, int y, int z, Player* player) { player->openEnchanting(x, y, z); return true; }
};

class JavaDoor: public DoorTile
{
	int item;
public:
	JavaDoor(int id, int t, int item): DoorTile(id, Material::wood), item(item) { tex = t; }
	int getResource(int data, Random* random) { return data & 8 ? 0 : item; }
};

class JavaStairs: public StairTile
{
public:
	JavaStairs(int id, Tile* base, int data): StairTile(id, base, data) {}
};

static Tile* add(Tile* t, float hard, float blast, const Tile::SoundType& sound, int category) {
	t->init()->setDestroyTime(hard)->setExplodeable(blast)->setSoundType(sound)->setCategory(category)->setDescriptionId("java");
	return t;
}
static void variants(int id) { Item::items[id] = (new AuxDataTileItem(id - 256, Tile::tiles[id]))->setCategory(Tile::tiles[id]->category)->setDescriptionId("java"); }

bool JavaTiles::isCrop(int id) { return id == CARROTS || id == POTATOES || id == BEETROOTS || id == PUMPKIN_STEM || id == Tile::melonStem->id; }

#define SAME(t) { t, t, t }
static const Faces EMERALD_ORE_F[] = { SAME(T_emerald_ore) }, EMERALD_F[] = { SAME(T_emerald_block) }, REDSTONE_F[] = { SAME(T_redstone_block) }, COAL_F[] = { SAME(T_coal_block) },
	PURPUR_F[] = { SAME(T_purpur_block) }, END_F[] = { SAME(T_end_bricks) }, WART_F[] = { SAME(T_nether_wart_block) }, RED_BRICK_F[] = { SAME(T_red_nether_brick) },
	RED_SAND_F[] = { { T_red_sandstone_normal, T_red_sandstone_top, T_red_sandstone_bottom }, { T_red_sandstone_carved, T_red_sandstone_top, T_red_sandstone_top }, { T_red_sandstone_smooth, T_red_sandstone_top, T_red_sandstone_top } },
	PLANK_F[] = { SAME(4), SAME(T_planks_spruce), SAME(T_planks_birch), SAME(T_planks_jungle), SAME(T_planks_acacia), SAME(T_planks_big_oak) };

void JavaTiles::init() {
	const int BUILD = ItemCategory::Structures, DECO = ItemCategory::Decorations;
	// these take the place of the game's plain ones
	Tile::tiles[1] = NULL; delete Tile::rock;
	Tile::rock = add(new StoneVariants(), 1.5f, 10, Tile::SOUND_STONE, BUILD)->setDescriptionId("stone");
	Tile::tiles[38] = NULL; delete Tile::rose;
	Tile::rose = add(new FlowerVariants(), 0, 0, Tile::SOUND_GRASS, DECO)->setDescriptionId("rose");

	Tile::sponge = add(new SpongeTile(), 0.6f, 0, Tile::SOUND_GRASS, DECO);
	add(new PumpkinTile(PUMPKIN, false), 1, 0, Tile::SOUND_WOOD, DECO);
	add(new PumpkinTile(LIT_PUMPKIN, true), 1, 0, Tile::SOUND_WOOD, DECO)->setLightEmission(1.0f);
	add(new CakeTile(), 0.5f, 0, Tile::SOUND_CLOTH, DECO);
	add(new ColouredGlass(), 0.3f, 0, Tile::SOUND_GLASS, DECO);
	add(new ThinFenceTile(IRON_BARS, T_iron_bars, T_iron_bars, Material::metal, true), 5, 10, Tile::SOUND_METAL, DECO);
	add(new ColouredPane(), 0.3f, 0, Tile::SOUND_GLASS, DECO);
	add(new StemTile(PUMPKIN_STEM, Tile::tiles[PUMPKIN]), 0, 0, Tile::SOUND_WOOD, DECO);
	add(new RootCropTile(NETHER_WART, T_nether_wart_stage_0), 0, 0, Tile::SOUND_GRASS, DECO);
	add(new RootCropTile(CARROTS, T_carrots_stage_0), 0, 0, Tile::SOUND_GRASS, DECO);
	add(new RootCropTile(POTATOES, T_potatoes_stage_0), 0, 0, Tile::SOUND_GRASS, DECO);
	add(new RootCropTile(BEETROOTS, T_beetroots_stage_0), 0, 0, Tile::SOUND_GRASS, DECO);
	add(new EnchantTableTile(), 5, 2000, Tile::SOUND_STONE, DECO);
	add(new CauldronTile(), 2, 0, Tile::SOUND_METAL, DECO);
	add(new AnvilTile(), 5, 2000, Tile::SOUND_METAL, DECO);
	add(new SlabTile(WOOD_SLAB2, Material::wood, PLANK_F, 6, WOOD_SLAB, true), 2, 5, Tile::SOUND_WOOD, BUILD);
	add(new SlabTile(WOOD_SLAB, Material::wood, PLANK_F, 6, WOOD_SLAB, false), 2, 5, Tile::SOUND_WOOD, BUILD);
	add(new SlabTile(RED_SAND_SLAB2, Material::stone, RED_SAND_F, 1, RED_SAND_SLAB, true), 2, 10, Tile::SOUND_STONE, BUILD);
	add(new SlabTile(RED_SAND_SLAB, Material::stone, RED_SAND_F, 1, RED_SAND_SLAB, false), 2, 10, Tile::SOUND_STONE, BUILD);
	add(new SlabTile(PURPUR_SLAB2, Material::stone, PURPUR_F, 1, PURPUR_SLAB, true), 2, 10, Tile::SOUND_STONE, BUILD);
	add(new SlabTile(PURPUR_SLAB, Material::stone, PURPUR_F, 1, PURPUR_SLAB, false), 2, 10, Tile::SOUND_STONE, BUILD);
	add(new VariantTile(EMERALD_ORE, Material::stone, EMERALD_ORE_F, 1, EMERALD), 3, 5, Tile::SOUND_STONE, DECO);
	add(new VariantTile(EMERALD_BLOCK, Material::metal, EMERALD_F, 1), 5, 10, Tile::SOUND_METAL, DECO);
	add(new VariantTile(REDSTONE_BLOCK, Material::metal, REDSTONE_F, 1), 5, 10, Tile::SOUND_METAL, DECO);
	add(new VariantTile(COAL_BLOCK, Material::stone, COAL_F, 1), 5, 10, Tile::SOUND_STONE, DECO);
	add(new WallTile(), 2, 10, Tile::SOUND_STONE, BUILD);
	add(new SlimeTile(), 0, 0, Tile::SOUND_GRASS, DECO);
	add(new RowTile(PRISMARINE, Material::stone, T_prismarine_rough, 3), 1.5f, 10, Tile::SOUND_STONE, BUILD);
	add(new SeaLanternTile(), 0.3f, 0, Tile::SOUND_GLASS, DECO)->setLightEmission(1.0f);
	add(new PillarTile(HAY, Material::plant == NULL ? NULL : Material::vegetable, T_hay_block_side, T_hay_block_top), 0.5f, 0, Tile::SOUND_GRASS, DECO);
	add(new CarpetTile(), 0.1f, 0, Tile::SOUND_CLOTH, DECO);
	add(new JavaIce(), 0.5f, 0, Tile::SOUND_GLASS, DECO);
	add(new DoublePlantTile(), 0, 0, Tile::SOUND_GRASS, DECO);
	Tile* redSandstone = add(new VariantTile(RED_SANDSTONE, Material::stone, RED_SAND_F, 3), 0.8f, 0, Tile::SOUND_STONE, BUILD);
	Tile* purpur = add(new VariantTile(PURPUR, Material::stone, PURPUR_F, 1), 1.5f, 10, Tile::SOUND_STONE, BUILD);
	add(new PillarTile(PURPUR_PILLAR, Material::stone, T_purpur_pillar, T_purpur_pillar_top), 1.5f, 10, Tile::SOUND_STONE, BUILD);
	add(new VariantTile(END_BRICKS, Material::stone, END_F, 1), 0.8f, 0, Tile::SOUND_STONE, BUILD);
	add(new MagmaTile(), 0.5f, 0, Tile::SOUND_STONE, DECO)->setLightEmission(3 / 15.0f);
	add(new VariantTile(WART_BLOCK, Material::vegetable, WART_F, 1), 1, 0, Tile::SOUND_WOOD, DECO);
	add(new VariantTile(RED_NETHER_BRICK, Material::stone, RED_BRICK_F, 1), 2, 10, Tile::SOUND_STONE, BUILD);
	add(new PillarTile(BONE_BLOCK, Material::stone, T_bone_block_side, T_bone_block_top), 2, 10, Tile::SOUND_STONE, BUILD);
	add(new RowTile(CONCRETE, Material::stone, T_concrete_white, 16), 1.8f, 0, Tile::SOUND_STONE, BUILD);
	add(new ConcretePowderTile(), 0.5f, 0, Tile::SOUND_SAND, BUILD);

	static const int STAIRS[5] = { STAIRS_SPRUCE, STAIRS_BIRCH, STAIRS_JUNGLE, STAIRS_ACACIA, STAIRS_DARK_OAK };
	for (int i = 0; i < 5; ++i) Tile::tiles[STAIRS[i]] == NULL ? (void)(new JavaStairs(STAIRS[i], Tile::wood, i + 1))->init()->setCategory(BUILD)->setDescriptionId("java") : (void)0;
	(new JavaStairs(STAIRS_RED_SANDSTONE, redSandstone, 0))->init()->setCategory(BUILD)->setDescriptionId("java");
	(new JavaStairs(STAIRS_PURPUR, purpur, 0))->init()->setCategory(BUILD)->setDescriptionId("java");
	// Java's order for these is spruce, birch, jungle, dark oak, acacia
	static const int WOOD[5] = { T_planks_spruce, T_planks_birch, T_planks_jungle, T_planks_big_oak, T_planks_acacia };
	static const int DOOR[5] = { T_door_spruce, T_door_birch, T_door_jungle, T_door_acacia, T_door_dark_oak };
	for (int i = 0; i < 5; ++i) {
		add(new FenceTile(FENCE_SPRUCE + i, WOOD[i]), 2, 5, Tile::SOUND_WOOD, BUILD);
		add(new FenceGateTile(GATE_SPRUCE + i, WOOD[i]), 2, 5, Tile::SOUND_WOOD, BUILD);
		add(new JavaDoor(DOOR_SPRUCE + i, DOOR[i], DOOR_ITEM + i), 3, 0, Tile::SOUND_WOOD, BUILD);
	}

	initMore();
	initLast();

	const int many[] = { 1, 5, 38, SPONGE, STAINED_GLASS, STAINED_PANE, WALL, ANVIL, PRISMARINE, CARPET, DOUBLE_PLANT, RED_SANDSTONE, CONCRETE, CONCRETE_POWDER };
	for (unsigned i = 0; i < sizeof(many) / sizeof(many[0]); ++i) variants(many[i]);
	const int slabs[] = { WOOD_SLAB, RED_SAND_SLAB, PURPUR_SLAB };
	for (int i = 0; i < 3; ++i) Item::items[slabs[i]] = (new SlabItem(slabs[i] - 256, Tile::tiles[slabs[i]], slabs[i] - 1))->setCategory(BUILD)->setDescriptionId("java");
}

/// Before anything keeps a pointer to the planks
Tile* JavaTiles_planks() { return new PlankVariants(); }

void JavaTiles::creative(std::vector<ItemInstance>& out) {
	static const struct { short id, first, last; } LIST[] = {
		{ 1, 1, 6 }, { 5, 1, 5 }, { 98, 3, 3 }, { PRISMARINE, 0, 2 }, { RED_SANDSTONE, 0, 2 }, { PURPUR, 0, 0 }, { PURPUR_PILLAR, 0, 0 }, { END_BRICKS, 0, 0 }, { RED_NETHER_BRICK, 0, 0 }, { BONE_BLOCK, 0, 0 },
		{ STAIRS_SPRUCE, 0, 0 }, { STAIRS_BIRCH, 0, 0 }, { STAIRS_JUNGLE, 0, 0 }, { STAIRS_ACACIA, 0, 0 }, { STAIRS_DARK_OAK, 0, 0 }, { STAIRS_RED_SANDSTONE, 0, 0 }, { STAIRS_PURPUR, 0, 0 },
		{ WOOD_SLAB, 1, 5 }, { RED_SAND_SLAB, 0, 0 }, { PURPUR_SLAB, 0, 0 }, { WALL, 0, 1 }, { FENCE_SPRUCE, 0, 0 }, { FENCE_SPRUCE + 1, 0, 0 }, { FENCE_SPRUCE + 2, 0, 0 }, { FENCE_SPRUCE + 3, 0, 0 }, { FENCE_SPRUCE + 4, 0, 0 },
		{ GATE_SPRUCE, 0, 0 }, { GATE_SPRUCE + 1, 0, 0 }, { GATE_SPRUCE + 2, 0, 0 }, { GATE_SPRUCE + 3, 0, 0 }, { GATE_SPRUCE + 4, 0, 0 }, { DOOR_ITEM, 0, 0 }, { DOOR_ITEM + 1, 0, 0 }, { DOOR_ITEM + 2, 0, 0 }, { DOOR_ITEM + 3, 0, 0 }, { DOOR_ITEM + 4, 0, 0 },
		{ CONCRETE, 0, 15 }, { CONCRETE_POWDER, 0, 15 }, { 159, 0, 15 }, { STAINED_GLASS, 0, 15 }, { STAINED_PANE, 0, 15 }, { CARPET, 0, 15 },
		{ ENCHANTING_TABLE, 0, 0 }, { ANVIL, 0, 2 }, { CAULDRON_ITEM, 0, 0 }, { EMERALD_ORE, 0, 0 }, { EMERALD_BLOCK, 0, 0 }, { REDSTONE_BLOCK, 0, 0 }, { COAL_BLOCK, 0, 0 }, { HAY, 0, 0 }, { SLIME, 0, 0 }, { SPONGE, 0, 1 },
		{ SEA_LANTERN, 0, 0 }, { PACKED_ICE, 0, 0 }, { MAGMA, 0, 0 }, { WART_BLOCK, 0, 0 }, { IRON_BARS, 0, 0 }, { PUMPKIN, 0, 0 }, { LIT_PUMPKIN, 0, 0 }, { 38, 1, 8 }, { DOUBLE_PLANT, 0, 5 },
		{ 31, 1, 2 }, { 32, 0, 0 }, { 106, 0, 0 }, { 111, 0, 0 }, { 30, 0, 0 }, { 0, 0, 0 } };
	for (int i = 0; LIST[i].id; ++i) for (int d = LIST[i].first; d <= LIST[i].last; ++d) out.push_back(ItemInstance(LIST[i].id, 1, d));
	creativeMore(out);
	creativeLast(out);
	JavaItems::creative(out);
}
