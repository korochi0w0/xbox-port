#include "Structures.h"
#include "../../entity/Vehicles.h"
#include "../Level.h"
#include "../biome/Biome.h"
#include "../biome/BiomeSource.h"
#include "../tile/Tile.h"
#include "../tile/JavaTiles.h"
#include "../tile/entity/JavaTileEntity.h"
#include "../../entity/JavaMobs.h"
#include "../../entity/MobFactory.h"
#include "../../item/Item.h"
#include "../../item/enchantment/Enchant.h"
#include "../../../util/Mth.h"

using namespace JavaId;

enum { COBBLE = 4, PLANKS = 5, LOG = 17, GLASS_PANE = 102, FENCE = 85, TORCH = 50, CHEST = 54, DOOR = 64, OAK_STAIRS = 53, STONE_STAIRS = 67, SAND = 12, SANDSTONE = 24, GRAVEL = 13, GRASS = 2, WATER = 9, FARMLAND = 60, WHEAT = 59,
	WEB = 30, WOOL = 35, LADDER = 65, BOOKS = 47, FURNACE = 61, BENCH = 58, SNOW = 80, BRICKS = 98, MOSSY = 48, SLAB = 44, BED = 26, LAVA = 11 };

void Structures::set(int x, int y, int z, int tile, int data) {
	if (y < 1 || y > 126 || !level->hasChunkAt(x, y, z)) return;
	level->setTileAndDataNoUpdate(x, y, z, tile, data);
}
int Structures::at(int x, int y, int z) { return level->hasChunkAt(x, y, z) ? level->getTile(x, y, z) : 0; }
void Structures::box(int x0, int y0, int z0, int x1, int y1, int z1, int tile, int data) {
	for (int x = x0; x <= x1; ++x) for (int z = z0; z <= z1; ++z) for (int y = y0; y <= y1; ++y) set(x, y, z, tile, data);
}

/// The first free block above the land itself, trees and grass not counted
int Structures::ground(int x, int z) {
	int y = Mth::Min(125, level->getHeightmap(x, z) + 1);
	for (; y > 1; --y) {
		const int t = at(x, y, z);
		if (t == 1 || t == 2 || t == 3 || t == SAND || t == GRAVEL || t == SANDSTONE || t == 82 || t == 110 || t == 159 || t == 172 || t == GRASS_PATH || t == WATER || t == 8 || t == 79) break;
	}
	return y + 1;
}

void Structures::spawner(int x, int y, int z, int mob) {
	set(x, y, z, SPAWNER);
	if (JavaTileEntity* e = JavaBoxes::java(level, x, y, z)) e->v[0] = mob;
}

void Structures::creature(int type, float x, float y, float z, int variant) {
	Mob* m = MobFactory::CreateMob(type, level);
	if (!m) return;
	m->moveTo(x, y, z, random.nextFloat() * 360, 0);
	if (variant >= 0) ((JavaMob*)m)->setVariant(variant);
	level->addEntity(m);
}

//
// loot, after Java's own tables: item, most of it, weight
//
struct LootRow { short id, most, weight; };
static const LootRow L_DUNGEON[] = { { 421, 1, 20 }, { 417, 1, 15 }, { 418, 1, 10 }, { 419, 1, 5 }, { 329, 1, 20 }, { 322, 1, 15 }, { 500, 1, 15 }, { 501, 1, 15 }, { 403, 1, 10 }, { 265, 4, 10 }, { 266, 4, 5 }, { 297, 1, 20 }, { 296, 4, 20 }, { 325, 1, 10 }, { 331, 4, 15 }, { 263, 4, 15 }, { 352, 8, 10 }, { 289, 8, 10 }, { 367, 8, 10 }, { 287, 8, 10 }, { 361, 4, 10 }, { 362, 4, 10 }, { 435, 4, 10 } };
static const LootRow L_MINE[] = { { 421, 1, 30 }, { 322, 1, 20 }, { 329, 1, 10 }, { 403, 1, 10 }, { 257, 1, 5 }, { 265, 5, 10 }, { 266, 3, 5 }, { 331, 9, 5 }, { 351, 9, 5 }, { 264, 2, 3 }, { 263, 8, 10 }, { 297, 3, 15 }, { 362, 4, 10 }, { 361, 4, 10 }, { 435, 4, 10 }, { 66, 8, 20 }, { 27, 4, 5 }, { 28, 4, 5 }, { 50, 16, 15 } };
static const LootRow L_SMITH[] = { { 417, 1, 2 }, { 418, 1, 1 }, { 419, 1, 1 }, { 264, 3, 3 }, { 265, 5, 10 }, { 266, 3, 5 }, { 297, 3, 15 }, { 260, 3, 15 }, { 257, 1, 5 }, { 267, 1, 5 }, { 307, 1, 5 }, { 306, 1, 5 }, { 308, 1, 5 }, { 309, 1, 5 }, { 49, 7, 5 }, { 6, 7, 5 }, { 329, 1, 3 } };
static const LootRow L_PYRAMID[] = { { 417, 1, 15 }, { 418, 1, 10 }, { 419, 1, 5 }, { 264, 3, 5 }, { 265, 5, 15 }, { 266, 7, 15 }, { 388, 3, 15 }, { 352, 6, 25 }, { 375, 3, 25 }, { 367, 7, 25 }, { 329, 1, 20 }, { 403, 1, 20 }, { 322, 1, 20 }, { 289, 8, 10 }, { 287, 8, 10 }, { 12, 8, 10 } };
static const LootRow L_TEMPLE[] = { { 417, 1, 2 }, { 418, 1, 1 }, { 419, 1, 1 }, { 264, 3, 3 }, { 265, 5, 10 }, { 266, 7, 15 }, { 388, 3, 2 }, { 352, 6, 20 }, { 367, 7, 16 }, { 329, 1, 3 }, { 403, 1, 4 } };
static const LootRow L_IGLOO[] = { { 260, 3, 15 }, { 263, 4, 15 }, { 371, 3, 10 }, { 275, 1, 2 }, { 367, 1, 10 }, { 388, 1, 1 }, { 296, 3, 10 }, { 322, 1, 10 } };

void Structures::chest(int x, int y, int z, Loot kind, int data) {
	set(x, y, z, CHEST, data);
	if (ChestTileEntity* c = JavaBoxes::at(level, x, y, z)) fill(c, kind);
}

/// Mineshafts keep their loot on wheels
void Structures::chestCart(int x, int y, int z, bool alongX) {
	set(x, y, z, 66, alongX ? 1 : 0);
	Minecart* cart = new Minecart(level, Minecart::CHEST);
	cart->moveTo(x + 0.5f, y + 0.0625f, z + 0.5f, 0, 0);
	fill(cart->box, MINE);
	level->addEntity(cart);
}

void Structures::fill(ChestTileEntity* c, Loot kind) {
	static const struct { const LootRow* rows; int n, rolls; } T[] = { { L_DUNGEON, 23, 8 }, { L_MINE, 19, 7 }, { L_SMITH, 17, 6 }, { L_PYRAMID, 16, 7 }, { L_TEMPLE, 11, 6 }, { L_IGLOO, 8, 6 } };
	const LootRow* rows = T[kind].rows;
	int total = 0;
	for (int i = 0; i < T[kind].n; ++i) total += rows[i].weight;
	for (int k = 2 + random.nextInt(T[kind].rolls); k > 0; --k) {
		int w = random.nextInt(total), i = 0;
		while ((w -= rows[i].weight) >= 0) ++i;
		if (!Item::items[rows[i].id]) continue;
		ItemInstance it(rows[i].id, 1 + random.nextInt(rows[i].most), rows[i].id == 351 ? 4 : 0);
		if (it.id == 403) { const int e = 1 + random.nextInt(Enchant::KINDS - 1); it.setEnchant(e, 1 + random.nextInt(Enchant::maxLevel(e))); }
		if (it.count > it.getMaxStackSize()) it.count = it.getMaxStackSize();
		c->setItem(random.nextInt(27), &it);
	}
}

//
// a cobblestone room off a cave
//
void Structures::dungeon(int x, int y, int z) {
	const int rx = random.nextInt(2) + 2, rz = random.nextInt(2) + 2;
	int open = 0;
	for (int i = x - rx - 1; i <= x + rx + 1; ++i) for (int j = y - 1; j <= y + 4; ++j) for (int k = z - rz - 1; k <= z + rz + 1; ++k) {
		if ((j == y - 1 || j == y + 4) && !level->getMaterial(i, j, k)->isSolid()) return;
		if ((i == x - rx - 1 || i == x + rx + 1 || k == z - rz - 1 || k == z + rz + 1) && j == y && level->isEmptyTile(i, j, k) && level->isEmptyTile(i, j + 1, k)) ++open;
	}
	if (open < 1 || open > 5) return;
	for (int i = x - rx - 1; i <= x + rx + 1; ++i) for (int j = y + 3; j >= y - 1; --j) for (int k = z - rz - 1; k <= z + rz + 1; ++k) {
		if (i != x - rx - 1 && j != y - 1 && k != z - rz - 1 && i != x + rx + 1 && k != z + rz + 1) { if (at(i, j, k) != CHEST) set(i, j, k, 0); }
		else if (!level->getMaterial(i, j - 1, k)->isSolid()) set(i, j, k, 0);
		else if (level->getMaterial(i, j, k)->isSolid() && at(i, j, k) != CHEST) set(i, j, k, j == y - 1 && random.nextInt(4) != 0 ? MOSSY : COBBLE);
	}
	for (int c = 0; c < 2; ++c) for (int t = 0; t < 3; ++t) {
		const int i = x + random.nextInt(rx * 2 + 1) - rx, k = z + random.nextInt(rz * 2 + 1) - rz;
		if (!level->isEmptyTile(i, y, k)) continue;
		const int walls = level->getMaterial(i - 1, y, k)->isSolid() + level->getMaterial(i + 1, y, k)->isSolid() + level->getMaterial(i, y, k - 1)->isSolid() + level->getMaterial(i, y, k + 1)->isSolid();
		if (walls != 1) continue;
		chest(i, y, k, DUNGEON);
		break;
	}
	static const int WHO[] = { MobTypes::Skeleton, MobTypes::Zombie, MobTypes::Zombie, MobTypes::Spider };
	spawner(x, y, z, WHO[random.nextInt(4)]);
}

//
// mineshafts: galleries along the middle of the chunks of a marked patch
//
static unsigned mix(long seed, int a, int b, int salt) {
	unsigned h = (unsigned)seed * 0x9E3779B1u + a * 0x85EBCA77u + b * 0xC2B2AE3Du + salt * 0x27D4EB2Fu;
	h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
	return h;
}

void Structures::mine(int xt, int zt) {
	const long seed = level->getSeed();
	const int rx = xt >> 3, rz = zt >> 3; // patches of 8 chunks
	const unsigned h = mix(seed, rx, rz, 77);
	if (h % 5 > 1) return; // two patches in five have one
	const int cx = 3 + (h >> 4) % 2, cz = 3 + (h >> 6) % 2, lx = (xt & 7) - cx, lz = (zt & 7) - cz;
	if (lx < -3 || lx > 3 || lz < -3 || lz > 3) return;
	const bool sand = false; (void)sand;
	const int xo = xt * 16 + 8, zo = zt * 16 + 8;
	for (int f = 0; f < 2; ++f) {
		const int y = 18 + (h >> 8) % 10 + f * 9;
		// each edge between two chunks is open or not, the same from both sides
		#define OPEN(ex, ez, way) (mix(seed, (ex) * 2 + f * 9001, (ez) * 2 + (way), 78) % 100 < 72)
		const bool west = lx > -3 && OPEN(xt, zt, 0), east = lx < 3 && OPEN(xt + 1, zt, 0), north = lz > -3 && OPEN(xt, zt, 1), south = lz < 3 && OPEN(xt, zt + 1, 1);
		#undef OPEN
		if (!west && !east && !north && !south) continue;
		const bool spiders = random.nextInt(8) == 0;
		for (int way = 0; way < 2; ++way) {
			const int from = (way ? north : west) ? 0 : 7, to = (way ? south : east) ? 15 : 9;
			if (from == 7 && to == 9 && way) continue;
			for (int i = from; i <= to; ++i) {
				bool roof = true;
				for (int s = -1; s <= 1; ++s) for (int j = 0; j < 3; ++j) {
					const int x = way ? xo + 8 + s : xo + i, z = way ? zo + i : zo + 8 + s, t = at(x, y + j, z);
					if (t == WATER || t == 8) { roof = false; continue; }
					if (t != LOG && t != SPAWNER && t != CHEST) set(x, y + j, z, 0);
				}
				if (!roof) continue;
				for (int s = -1; s <= 1; ++s) { // a floor over holes
					const int x = way ? xo + 8 + s : xo + i, z = way ? zo + i : zo + 8 + s;
					if (!level->isSolidBlockingTile(x, y - 1, z)) set(x, y - 1, z, PLANKS);
				}
				const int mx = way ? xo + 8 : xo + i, mz = way ? zo + i : zo + 8;
				if (i % 5 == 2 && !(i > 6 && i < 10)) {
					for (int s = -1; s <= 1; s += 2) { const int x = way ? mx + s : mx, z = way ? mz : mz + s; set(x, y, z, FENCE); set(x, y + 1, z, FENCE); set(x, y + 2, z, PLANKS); }
					set(mx, y + 2, mz, PLANKS);
					if (random.nextInt(4) == 0) set(way ? mx : mx + 1, y + 2, way ? mz + 1 : mz, TORCH, way ? 3 : 1);
				} else {
					if (random.nextInt(3) && !(i > 6 && i < 10 && way)) set(mx, y, mz, RAIL, way ? 0 : 1);
					for (int s = -1; s <= 1; s += 2) if (random.nextInt(spiders ? 3 : 20) == 0) set(way ? mx + s : mx, y + 2, way ? mz : mz + s, WEB);
					if (random.nextInt(200) == 0) chestCart(way ? mx + 1 : mx, y, way ? mz : mz + 1, !way);
				}
			}
		}
		if (spiders && (west || east)) { spawner(xo + (west ? 3 : 12), y, zo + 8, MobTypes::CaveSpider); for (int n = 0; n < 12; ++n) { const int x = xo + (west ? 3 : 12) + random.nextInt(5) - 2, yy = y + random.nextInt(3), z = zo + 7 + random.nextInt(3); if (at(x, yy, z) == 0) set(x, yy, z, WEB); } }
	}
}

//
// villages: a well in the middle, paths along the chunk edges, a building to each chunk
//
bool Structures::villageAt(int xt, int zt, int& cx, int& cz) {
	enum { SPACE = 14 }; // one try to 14x14 chunks: this world is a good deal smaller than Java's
	const int rx = Mth::floor(xt / (float)SPACE), rz = Mth::floor(zt / (float)SPACE);
	const unsigned h = mix(level->getSeed(), rx, rz, 5);
	cx = rx * SPACE + 3 + h % 8; cz = rz * SPACE + 3 + (h >> 8) % 8;
	if (Mth::abs((float)(xt - cx)) > 2 || Mth::abs((float)(zt - cz)) > 2) return false;
	const int b = level->getBiomeSource()->getCoarse((cx * 16 + 16) >> 2, (cz * 16 + 16) >> 2);
	return b == Biome::PLAINS || b == Biome::DESERT || b == Biome::SAVANNA || b == Biome::TAIGA;
}

void Structures::path(int x, int z, bool sand) {
	const int y = ground(x, z) - 1, t = at(x, y, z);
	if (t == WATER || t == 8) { set(x, y, z, PLANKS); return; }
	if (t == GRASS || t == 3) { set(x, y, z, GRASS_PATH); if (at(x, y + 1, z)) set(x, y + 1, z, 0); }
	else if (t == SAND) { set(x, y, z, GRAVEL); set(x, y - 1, z, COBBLE); }
}

/// Clears room for a building and fills up below it; the height of its floor
int Structures::level_(int x0, int z0, int x1, int z1, int base) {
	int sum = 0, n = 0;
	for (int x = x0; x <= x1; x += 2) for (int z = z0; z <= z1; z += 2) { sum += ground(x, z); ++n; }
	const int y = Mth::Max(sum / n, level->rule(GameRule::SUPERFLAT) ? 4 : 64);
	for (int x = x0; x <= x1; ++x) for (int z = z0; z <= z1; ++z) {
		for (int j = y; j < y + 9; ++j) if (at(x, j, z)) set(x, j, z, 0);
		for (int j = y - 1; j > y - 12; --j) { const int t = at(x, j, z); if (t && t != WATER && t != 8 && t != 31 && t != 78 && t != 18 && t != 161 && t != 17) break; set(x, j, z, base); }
	}
	return y;
}

void Structures::well(int x, int z, bool sand) {
	const int wall = sand ? SANDSTONE : COBBLE, y = level_(x - 3, z - 3, x + 2, z + 2, wall);
	box(x - 3, y - 1, z - 3, x + 2, y - 1, z + 2, sand ? SANDSTONE : GRASS_PATH);
	box(x - 2, y - 11, z - 2, x + 1, y, z + 1, wall);
	box(x - 1, y - 10, z - 1, x, y - 1, z, WATER);
	set(x - 1, y, z - 1, 0); set(x, y, z - 1, 0); set(x - 1, y, z, 0); set(x, y, z, 0);
	for (int i = 0; i < 4; ++i) box(i & 1 ? x + 1 : x - 2, y + 1, i & 2 ? z + 1 : z - 2, i & 1 ? x + 1 : x - 2, y + 2, i & 2 ? z + 1 : z - 2, FENCE);
	box(x - 2, y + 3, z - 2, x + 1, y + 3, z + 1, wall);
}

void Structures::farm(int x, int z) {
	const int y = level_(x, z, x + 12, z + 8, 3);
	box(x, y - 1, z, x + 12, y - 1, z + 8, LOG);
	static const int CROPS[] = { WHEAT, WHEAT, CARROTS, POTATOES, BEETROOTS };
	for (int half = 0; half < 2; ++half) {
		const int crop = CROPS[random.nextInt(5)], x0 = x + 1 + half * 6;
		box(x0, y - 1, z + 1, x0 + 4, y - 1, z + 7, FARMLAND, 7);
		box(x0 + 2, y - 1, z + 1, x0 + 2, y - 1, z + 7, WATER);
		for (int i = 0; i < 5; ++i) for (int k = 1; k < 8; ++k) if (i != 2) set(x0 + i, y, z + k, crop, crop == BEETROOTS ? random.nextInt(4) : random.nextInt(8));
	}
}

/// 0 hut, 1 cottage, 2 library, 3 smithy, 4 church, 5 butcher
void Structures::house(int x, int z, int kind, bool sand) {
	static const char SIZE[6][3] = { { 5, 5, 4 }, { 7, 6, 4 }, { 9, 6, 5 }, { 10, 7, 4 }, { 5, 9, 9 }, { 9, 7, 5 } };
	const int w = SIZE[kind][0], d = SIZE[kind][1], h = SIZE[kind][2], base = sand ? SANDSTONE : COBBLE, wall = sand ? SANDSTONE : kind == 3 || kind == 4 ? COBBLE : PLANKS, post = sand ? SANDSTONE : LOG, roof = sand ? SANDSTONE : PLANKS;
	const int y = level_(x - 1, z - 2, x + w, z + d, base);
	box(x, y - 1, z, x + w - 1, y - 1, z + d - 1, base);
	box(x, y, z, x + w - 1, y + h - 2, z + d - 1, wall);
	box(x + 1, y, z + 1, x + w - 2, y + h - 2, z + d - 2, 0);
	for (int i = 0; i < 4; ++i) box(i & 1 ? x + w - 1 : x, y, i & 2 ? z + d - 1 : z, i & 1 ? x + w - 1 : x, y + h - 2, i & 2 ? z + d - 1 : z, kind == 4 ? wall : post);
	if (kind == 0 || kind == 3 || kind == 4) box(x, y + h - 1, z, x + w - 1, y + h - 1, z + d - 1, kind == 0 && !sand ? LOG : roof);
	else { // a pitched roof
		for (int i = 0; i * 2 < d + 1; ++i) for (int xx = x - 1; xx <= x + w; ++xx) {
			const int stairs = sand ? 128 : OAK_STAIRS, a = z - 1 + i, b = z + d - i, yy = y + h - 1 + i;
			if (a < b) { set(xx, yy, a, stairs, 2); set(xx, yy, b, stairs, 3); if (xx >= x && xx < x + w) for (int k = a + 1; k < b; ++k) set(xx, yy, k, xx == x || xx == x + w - 1 ? wall : 0); }
			else if (a == b) set(xx, yy, a, roof);
		}
	}
	// the door looks north, on to the path
	const int dx = x + (kind == 4 || kind == 0 ? w / 2 : 2);
	set(dx, y, z, sand ? 0 : DOOR, 1); set(dx, y + 1, z, sand ? 0 : DOOR, 8);
	if (sand) { set(dx, y, z, 0); set(dx, y + 1, z, 0); }
	const int out = ground(dx, z - 1);
	if (out < y) set(dx, y - 1, z - 1, sand ? 128 : STONE_STAIRS, 2);
	// windows
	for (int i = 2; i < w - 2; i += 2) if (x + i != dx) { set(x + i, y + 1, z, GLASS_PANE); }
	for (int i = 1; i < w - 1; i += 2) set(x + i, y + 1, z + d - 1, GLASS_PANE);
	for (int k = 2; k < d - 2; k += 2) { set(x, y + 1, z + k, GLASS_PANE); set(x + w - 1, y + 1, z + k, GLASS_PANE); }
	set(dx, y + 2, z + 1, TORCH, 3);
	int job = 0;
	switch (kind) {
		case 0: set(x + 1, y, z + d - 2, BENCH); break;
		case 1: set(x + w - 2, y, z + d - 2, BENCH); set(x + w - 2, y, z + 1, FURNACE, 4); set(x + 1, y, z + d - 2, FENCE); set(x + 1, y + 1, z + d - 2, WOOD_PLATE); break;
		case 2: box(x + 1, y, z + d - 2, x + w - 2, y + 2, z + d - 2, BOOKS); set(x + w - 2, y, z + 1, BENCH); set(x + 4, y, z + 1, FENCE); set(x + 4, y + 1, z + 1, WOOD_PLATE); job = 1; break;
		case 3:
			box(x + w - 3, y, z + 1, x + w - 2, y, z + 2, COBBLE); set(x + w - 3, y, z + 1, LAVA); set(x + w - 2, y, z + 1, LAVA); set(x + w - 3, y, z + 3, FURNACE, 4); set(x + w - 2, y, z + 3, FURNACE, 4);
			chest(x + 1, y, z + d - 2, SMITH, 2); set(x + 4, y, z + d - 2, ANVIL); job = 3; break;
		case 4:
			box(x, y + h, z, x + w - 1, y + h, z + d - 1, 0);
			box(x + 1, y + 4, z + 1, x + w - 2, y + 4, z + d - 2, 0);
			box(x + 1, y, z + d - 2, x + w - 2, y, z + d - 2, COBBLE); set(x + 2, y + 1, z + d - 2, BREWING_STAND);
			for (int k = z + 3; k < z + d - 3; k += 2) { set(x + 1, y, k, OAK_STAIRS, 3); set(x + 3, y, k, OAK_STAIRS, 3); }
			job = 2; break;
		case 5: box(x + 5, y, z + 2, x + 7, y, z + 2, 43); set(x + 7, y, z + 4, FURNACE, 4); set(x + 2, y, z + d - 2, FENCE); set(x + 2, y + 1, z + d - 2, WOOD_PLATE); job = 4; break;
	}
	for (int i = kind == 1 ? 2 : 1; i > 0; --i) {
		const int who = kind < 2 ? 0 : job;
		creature(MobTypes::Villager, x + w / 2 + 0.5f, (float)y, z + d / 2 + 0.5f, who + 5 * random.nextInt(1000));
	}
}

void Structures::village(int xt, int zt, int cx, int cz) {
	const int xo = xt * 16 + 8, zo = zt * 16 + 8, lx = xt - cx, lz = zt - cz;
	const bool sand = level->getBiome(cx * 16 + 16, cz * 16 + 16)->id == Biome::DESERT;
	// paths: one across, one along; and a lane in front of every row of houses
	for (int i = 0; i < 16; ++i) {
		for (int k = 0; k < 3; ++k) path(xo + i, zo + k, sand);
		if (lx == 0 || lx == -1 || lx == 1) for (int k = 0; k < 3; ++k) if (lx == 0) path(xo + k, zo + i, sand);
	}
	const unsigned h = mix(level->getSeed(), xt, zt, 6);
	if (lx == 0 && lz == 0) {
		well(xo + 10, zo + 10, sand);
		creature(MobTypes::IronGolem, xo + 5.5f, (float)ground(xo + 5, zo + 5), zo + 5.5f);
		return;
	}
	if (h % 100 < 14 || (Mth::abs((float)lx) == 2 && Mth::abs((float)lz) == 2 && h % 2)) return; // a gap
	const int what = (h >> 8) % 12;
	if (what < 3) { farm(xo + 3, zo + 5); return; }
	static const int KIND[] = { 0, 0, 1, 1, 1, 2, 3, 4, 5 };
	house(xo + 5, zo + 5, KIND[what - 3], sand);
	// a lamp post
	const int px = xo + 3, pz = zo + 3, py = ground(px, pz);
	if (at(px, py, pz) == 0) { box(px, py, pz, px, py + 2, pz, FENCE); set(px, py + 3, pz, WOOL, 15); set(px, py + 3, pz - 1, TORCH, 4); set(px, py + 3, pz + 1, TORCH, 3); set(px - 1, py + 3, pz, TORCH, 2); set(px + 1, py + 3, pz, TORCH, 1); }
}

//
// one of a kind
//
void Structures::pyramid(int x, int z) {
	int y = 200;
	for (int i = 0; i < 15; i += 7) for (int k = 0; k < 15; k += 7) y = Mth::Min(y, ground(x + i, z + k));
	if (y < 62 || y > 100) return;
	y -= 1;
	for (int l = 0; l < 8; ++l) box(x + l, y + l, z + l, x + 14 - l, y + l, z + 14 - l, SANDSTONE);
	for (int j = y - 1; j > y - 6; --j) for (int i = 0; i < 15; ++i) for (int k = 0; k < 15; ++k) if (at(x + i, j, z + k) == 0 || at(x + i, j, z + k) == WATER) set(x + i, j, z + k, SANDSTONE);
	for (int l = 0; l < 5; ++l) box(x + 2 + l, y + 1 + l, z + 2 + l, x + 12 - l, y + 1 + l, z + 12 - l, 0);
	for (int i = 0; i < 4; ++i) box(x + (i & 1 ? 10 : 4), y + 1, z + (i & 2 ? 10 : 4), x + (i & 1 ? 10 : 4), y + 3, z + (i & 2 ? 10 : 4), SANDSTONE, 2);
	box(x + 6, y + 1, z, x + 8, y + 3, z + 2, 0); // the way in
	box(x + 5, y + 1, z, x + 5, y + 4, z + 1, SANDSTONE, 2); box(x + 9, y + 1, z, x + 9, y + 4, z + 1, SANDSTONE, 2); box(x + 5, y + 4, z, x + 9, y + 4, z + 1, SANDSTONE, 1);
	for (int i = -2; i <= 2; ++i) for (int k = -2; k <= 2; ++k) if ((i + k) % 2 == 0) set(x + 7 + i, y, z + 7 + k, 159, i == 0 && k == 0 ? 11 : 1);
	// down below: four chests around a plate, and nine blocks of TNT under it
	box(x + 5, y - 12, z + 5, x + 9, y - 1, z + 9, SANDSTONE);
	box(x + 6, y - 11, z + 6, x + 8, y - 1, z + 8, 0);
	set(x + 7, y - 1, z + 7, 0);
	box(x + 6, y - 1, z + 6, x + 8, y - 1, z + 8, SANDSTONE); set(x + 7, y - 1, z + 7, SANDSTONE);
	box(x + 6, y - 13, z + 6, x + 8, y - 13, z + 8, 46);
	set(x + 7, y - 11, z + 7, STONE_PLATE);
	box(x + 5, y - 11, z + 7, x + 5, y - 10, z + 7, 0); box(x + 9, y - 11, z + 7, x + 9, y - 10, z + 7, 0); box(x + 7, y - 11, z + 5, x + 7, y - 10, z + 5, 0); box(x + 7, y - 11, z + 9, x + 7, y - 10, z + 9, 0);
	chest(x + 5, y - 11, z + 7, PYRAMID, 5); chest(x + 9, y - 11, z + 7, PYRAMID, 4); chest(x + 7, y - 11, z + 5, PYRAMID, 3); chest(x + 7, y - 11, z + 9, PYRAMID, 2);
}

void Structures::igloo(int x, int z) {
	const int y = level_(x, z, x + 6, z + 7, SNOW) - 1;
	for (int i = 0; i < 7; ++i) for (int k = 0; k < 7; ++k) for (int j = 0; j < 5; ++j) {
		const float dx = i - 3.0f, dz = k - 3.0f, r = dx * dx + dz * dz + j * j;
		if (r <= 12.5f) set(x + i, y + j, z + k, j == 0 || r > 7.5f ? SNOW : 0);
	}
	box(x + 3, y + 1, z + 5, x + 3, y + 2, z + 6, 0);
	set(x + 3, y + 3, z + 6, SNOW); box(x + 2, y + 1, z + 6, x + 2, y + 2, z + 6, SNOW); box(x + 4, y + 1, z + 6, x + 4, y + 2, z + 6, SNOW);
	box(x + 2, y, z + 2, x + 4, y, z + 4, CARPET ? WOOL : WOOL);
	set(x + 1, y + 1, z + 3, FURNACE, 5); set(x + 5, y + 1, z + 3, BENCH); set(x + 3, y + 2, z + 1, TORCH_ON, 3);
	if (random.nextBoolean()) return;
	// a cellar with a brewing stand and somebody to cure
	const int b = Mth::Max(6, y - 18);
	for (int j = b; j <= y; ++j) { set(x + 3, j, z + 2, 0); set(x + 3, j, z + 1, BRICKS); set(x + 3, j, z + 2, LADDER, 3); }
	box(x, b - 1, z + 1, x + 6, b + 3, z + 7, BRICKS); box(x + 1, b, z + 2, x + 5, b + 2, z + 6, 0);
	for (int j = b; j <= y; ++j) set(x + 3, j, z + 2, LADDER, 3);
	set(x + 1, b, z + 6, BREWING_STAND); chest(x + 5, b, z + 6, IGLOO); set(x + 1, b + 2, z + 4, TORCH_ON, 1);
	box(x + 3, b, z + 6, x + 3, b + 2, z + 6, IRON_BARS);
	creature(MobTypes::Villager, x + 2.5f, (float)b, z + 5.5f); creature(MobTypes::ZombieVillager, x + 4.5f, (float)b, z + 4.5f);
}

void Structures::hut(int x, int z) {
	const int y = Mth::Max(ground(x + 3, z + 4), 64) + 1;
	box(x + 1, y, z + 1, x + 5, y, z + 7, PLANKS, 1);
	box(x + 1, y + 1, z + 1, x + 5, y + 3, z + 7, PLANKS, 1);
	box(x + 2, y + 1, z + 3, x + 4, y + 3, z + 6, 0); box(x + 1, y + 1, z + 1, x + 5, y + 3, z + 1, 0);
	box(x, y + 4, z, x + 6, y + 4, z + 8, PLANKS, 1);
	for (int i = 0; i < 4; ++i) { const int px = x + (i & 1 ? 5 : 1), pz = z + (i & 2 ? 7 : 1); for (int j = y + 3; j > y - 12; --j) { const int t = at(px, j, pz); if (j < y && t && t != WATER && t != 8 && t != 111) break; set(px, j, pz, LOG); } }
	set(x + 3, y + 1, z + 2, 0); set(x + 3, y + 2, z + 2, 0);
	set(x + 1, y + 2, z + 4, 0); set(x + 5, y + 2, z + 4, 0);
	set(x + 2, y + 1, z + 6, CAULDRON); set(x + 4, y + 1, z + 6, BENCH); set(x + 1, y + 2, z + 4, FLOWER_POT, 12);
	creature(MobTypes::Witch, x + 3.5f, y + 1.0f, z + 4.5f);
}

void Structures::temple(int x, int z) {
	const int y = level_(x, z, x + 11, z + 13, COBBLE);
	for (int l = 0; l < 3; ++l) {
		const int a = l, h = l * 4;
		for (int i = a; i < 12 - a; ++i) for (int k = a; k < 14 - a; ++k) for (int j = 0; j < 4; ++j) {
			const bool edge = i == a || i == 11 - a || k == a || k == 13 - a || j == 3;
			set(x + i, y + h + j, z + k, edge ? (random.nextInt(5) < 2 ? MOSSY : COBBLE) : 0);
		}
		if (l) box(x + 5, y + h - 1, z + 6, x + 6, y + h - 1, z + 7, 0);
	}
	box(x + 5, y, z, x + 6, y + 1, z, 0);
	box(x + 1, y - 4, z + 1, x + 10, y - 1, z + 12, COBBLE); box(x + 2, y - 4, z + 2, x + 9, y - 2, z + 11, 0); box(x + 1, y - 5, z + 1, x + 10, y - 5, z + 12, MOSSY);
	for (int j = y - 4; j < y; ++j) set(x + 3, j, z + 2, LADDER, 3);
	// dispensers wait behind a plate
	set(x + 6, y - 4, z + 10, STONE_PLATE);
	set(x + 6, y - 3, z + 12, DISPENSER, 2);
	if (JavaTileEntity* e = JavaBoxes::java(level, x + 6, y - 3, z + 12)) { ItemInstance arrows(262, 2 + random.nextInt(6), 0); e->setItem(4, &arrows); }
	set(x + 6, y - 5, z + 11, WIRE); set(x + 6, y - 6, z + 11, COBBLE);
	chest(x + 8, y - 4, z + 11, TEMPLE); chest(x + 3, y - 4, z + 11, TEMPLE);
}

void Structures::placeBelow(int xt, int zt) {
	const int xo = xt * 16 + 8, zo = zt * 16 + 8;
	mine(xt, zt);
	for (int i = 0; i < 8; ++i) { const int x = xo + random.nextInt(16), y = random.nextInt(110) + 8, z = zo + random.nextInt(16); if (y < 100 && level->isEmptyTile(x, y, z)) dungeon(x, y, z); }
}

void Structures::place(int xt, int zt) {
	const int xo = xt * 16 + 8, zo = zt * 16 + 8;
	int cx, cz;
	if (villageAt(xt, zt, cx, cz)) { village(xt, zt, cx, cz); return; }
	const int b = level->getBiome(xo + 8, zo + 8)->id;
	const unsigned h = mix(level->getSeed(), xt, zt, 9) % 1000;
	if (b == Biome::DESERT && h < 14) pyramid(xo, zo);
	else if ((b == Biome::ICE_PLAINS || b == Biome::COLD_TAIGA) && h < 14) igloo(xo + 3, zo + 3);
	else if (b == Biome::SWAMPLAND && h < 20) hut(xo + 3, zo + 3);
	else if ((b == Biome::JUNGLE || b == Biome::JUNGLE_HILLS) && h < 16) temple(xo + 1, zo + 1);
}
