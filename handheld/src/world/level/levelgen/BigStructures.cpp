#include "BigStructures.h"
#include "../../Difficulty.h"
#include "RandomLevelSource.h"
#include "../Level.h"
#include "../biome/Biome.h"
#include "../biome/BiomeSource.h"
#include "../chunk/LevelChunk.h"
#include "../chunk/ChunkCache.h"
#include "../LevelSettings.h"
#include "../dimension/OtherDimensions.h"
#include "../storage/LevelData.h"
#include "../tile/Tile.h"
#include "../tile/JavaTiles.h"
#include "../tile/entity/JavaTileEntity.h"
#include "../../Direction.h"
#include "../../Facing.h"
#include "../../entity/JavaMobs.h"
#include "../../entity/MobFactory.h"
#include "../../entity/MoreThings.h"
#include "../../item/Item.h"
#include "../../item/enchantment/Enchant.h"
#include "../../../util/Mth.h"
#include "../../../platform/xbox/xbox_fs.h"
#include <cstdio>
#include <cstring>
#include <algorithm>

using namespace JavaId;
namespace BigStructures {

//
// Templates
//
enum Mirror { PLAIN, LEFT_RIGHT, FRONT_BACK };
enum Mark { CHEST = 1, CHEST_WEST, CHEST_EAST, CHEST_SOUTH, CHEST_NORTH, SENTRY, ELYTRA, MAGE, WARRIOR, POT = 10, CLOTH, HEAD, SPIDERS, ITEMS, POTIONS };
struct P { int x, y, z; P(int x = 0, int y = 0, int z = 0): x(x), y(y), z(z) {} };
static P operator+(const P& a, const P& b) { return P(a.x + b.x, a.y + b.y, a.z + b.z); }

/// Java's rotations: 0 none, 1 clockwise, 2 half round, 3 counterclockwise. Mirrored first, then turned
static P turned(const P& p, int mirror, int rot) {
	const int x = mirror == FRONT_BACK ? -p.x : p.x, z = mirror == LEFT_RIGHT ? -p.z : p.z;
	return rot == 1 ? P(-z, p.y, x) : rot == 2 ? P(-x, p.y, -z) : rot == 3 ? P(z, p.y, -x) : P(x, p.y, z);
}

struct Template {
	char name[20];
	unsigned char w, h, l, colors;
	unsigned short extras;
	unsigned length;
	const unsigned char *palette, *marks, *runs;
	int color(int i) const { return palette[i * 2] | palette[i * 2 + 1] << 8; }
};

/** The file, in memory while something is being built. */
class Library {
public:
	Library(): states(NULL) {}
	const Template* get(const char* name) {
		if (bytes.empty()) load();
		for (unsigned i = 0; i < all.size(); ++i) if (!strncmp(all[i].name, name, 20)) return &all[i];
		LOGE("No structure called %s\n", name);
		return NULL;
	}
	int index(const char* name) { const Template* t = get(name); return t ? t - &all[0] : -1; }
	const Template& at(int i) const { return all[i]; }
	/// id, and data for a mirror and a turn
	const unsigned char* state(int i) const { return states + i * 13; }
	void letGo() { std::vector<unsigned char>().swap(bytes); std::vector<Template>().swap(all); states = NULL; }
	bool ready() { if (bytes.empty()) load(); return !all.empty(); }
private:
	void load() {
		FILE* f = fopen("data/structures.bin", "rb");
		if (!f) { LOGE("No data/structures.bin\n"); return; }
		fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET);
		bytes.resize(n);
		if ((long)fread(&bytes[0], 1, n, f) != n || memcmp(&bytes[0], "STR1", 4)) { fclose(f); bytes.clear(); return; }
		fclose(f);
		const unsigned char* p = &bytes[4];
		const int kinds = p[0] | p[1] << 8, count = p[2] | p[3] << 8;
		states = p + 4; p = states + kinds * 13;
		for (int i = 0; i < count; ++i) {
			Template t;
			memcpy(t.name, p, 20); t.w = p[20]; t.h = p[21]; t.l = p[22]; t.colors = p[23];
			t.extras = p[24] | p[25] << 8; t.length = p[26] | p[27] << 8 | p[28] << 16 | p[29] << 24;
			t.palette = p + 30; p = t.palette + t.colors * 2; t.marks = p;
			for (int k = 0; k < t.extras; ++k) p += 5 + p[4];
			t.runs = p; p += t.length;
			all.push_back(t);
		}
	}
	std::vector<unsigned char> bytes;
	std::vector<Template> all;
	const unsigned char* states;
};
static Library library;

struct Piece {
	short shape; unsigned char rot, mirror, over; // over: air is set down as well
	int group;
	P at, lo, hi;
	bool hits(const Piece& b) const { return hi.x >= b.lo.x && lo.x <= b.hi.x && hi.z >= b.lo.z && lo.z <= b.hi.z && hi.y >= b.lo.y && lo.y <= b.hi.y; }
};
typedef std::vector<Piece> Pieces;

static Piece piece(const char* name, const P& at, int rot, bool over, int mirror = PLAIN) {
	Piece p; p.shape = library.index(name); p.rot = rot; p.mirror = mirror; p.over = over; p.at = at; p.group = 0;
	const Template& t = library.at(Mth::Max(0, (int)p.shape));
	const P a = turned(P(0, 0, 0), mirror, rot), b = turned(P(t.w - 1, t.h - 1, t.l - 1), mirror, rot);
	p.lo = at + P(Mth::Min(a.x, b.x), 0, Mth::Min(a.z, b.z));
	p.hi = at + P(Mth::Max(a.x, b.x), t.h - 1, Mth::Max(a.z, b.z));
	return p;
}

/// Blocks go in as they are: no neighbours told, no torch looking for its wall
static void put(Level* level, int x, int y, int z, int id, int data) {
	if (y < 1 || y > 126 || (level->getTile(x, y, z) == id && level->getData(x, y, z) == data)) return;
	LevelChunk::quiet = true;
	if (Tile::isEntityTile[id] && level->getTile(x, y, z) == id) level->setTileNoUpdate(x, y, z, 0); // two towers can share a chest
	level->setTileAndDataNoUpdate(x, y, z, id, data);
	LevelChunk::quiet = false;
	static int n = 0;
	if (!level->isGeneratingTerrain && (++n & 127) == 0) level->updateLights();
}

static Mob* creature(Level* level, int type, const P& p) {
	Mob* m = MobFactory::CreateMob(type, level);
	if (!m) return NULL;
	m->moveTo(p.x + 0.5f, (float)p.y, p.z + 0.5f, 0, 0);
	level->addEntity(m);
	return m;
}

static void build(Level* level, const Piece& piece, const Clip& clip, Table table) {
	if (piece.shape < 0 || piece.hi.x < clip.x0 || piece.lo.x > clip.x1 || piece.hi.z < clip.z0 || piece.lo.z > clip.z1) return;
	const Template& t = library.at(piece.shape);
	const int way = 1 + piece.mirror * 4 + piece.rot;
	// solid blocks first, then what leans on them
	for (int pass = 0; pass < 2; ++pass) {
		const unsigned char* r = t.runs;
		for (int i = 0; i < t.w * t.h * t.l; r += 2) {
			const int n = r[0];
			if (r[1] == 255) { i += n; continue; }
			const unsigned char* s = library.state(t.color(r[1]));
			const int id = s[0], data = s[way];
			const bool whole = id == 0 || (Tile::tiles[id] && Tile::tiles[id]->isCubeShaped());
			if (whole == (pass == 0) && (id || piece.over) && (id == 0 || Tile::tiles[id]))
				for (int k = i; k < i + n; ++k) {
					const P p = piece.at + turned(P(k % t.w, k / (t.w * t.l), k / t.w % t.l), piece.mirror, piece.rot);
					if (p.x >= clip.x0 && p.x <= clip.x1 && p.z >= clip.z0 && p.z <= clip.z1) put(level, p.x, p.y, p.z, id, data);
				}
			i += n;
		}
	}
	const unsigned char* m = t.marks;
	for (int i = 0; i < t.extras; m += 5 + m[4], ++i) {
		const P p = piece.at + turned(P(m[0], m[1], m[2]), piece.mirror, piece.rot);
		if (p.x < clip.x0 || p.x > clip.x1 || p.z < clip.z0 || p.z > clip.z1 || p.y < 1 || p.y > 125) continue;
		const unsigned char* d = m + 5;
		Random random(level->getSeed() ^ (p.x * 73856093) ^ (p.y * 19349663) ^ (p.z * 83492791));
		JavaTileEntity* e;
		switch (m[3]) {
		case CHEST: if (ChestTileEntity* c = JavaBoxes::at(level, p.x, p.y - 1, p.z)) fill(c, random, table); break; // the mark is above it
		case CHEST_WEST: case CHEST_EAST: case CHEST_SOUTH: case CHEST_NORTH: {
			static const P TO[] = { P(-1, 0, 0), P(1, 0, 0), P(0, 0, 1), P(0, 0, -1) };
			const P f = turned(TO[m[3] - CHEST_WEST], PLAIN, piece.rot);
			put(level, p.x, p.y, p.z, Tile::chest->id, f.x < 0 ? 4 : f.x > 0 ? 5 : f.z > 0 ? 3 : 2);
			if (ChestTileEntity* c = JavaBoxes::at(level, p.x, p.y, p.z)) fill(c, random, table);
			break; }
		case SENTRY: creature(level, MobTypes::Shulker, p); break;
		case MAGE: creature(level, MobTypes::Evoker, p); break;
		case WARRIOR: creature(level, MobTypes::Vindicator, p); break;
		case ELYTRA: {
			const P f = turned(P(0, 0, 1), PLAIN, piece.rot);
			ItemFrame* frame = new ItemFrame(level, p.x - f.x, p.y, p.z - f.z, f.z > 0 ? Direction::SOUTH : f.z < 0 ? Direction::NORTH : f.x < 0 ? Direction::WEST : Direction::EAST);
			frame->item = ItemInstance(443, 1, 0);
			level->addEntity(frame);
			break; }
		case POT: put(level, p.x, p.y, p.z, FLOWER_POT, d[0]); break;
		case CLOTH: if ((e = JavaBoxes::java(level, p.x, p.y, p.z))) { e->v[0] = d[0]; e->words = ItemInstance::wordsId(std::string((const char*)d + 1, m[4] - 1)); } break;
		case HEAD: if ((e = JavaBoxes::java(level, p.x, p.y, p.z))) e->v[0] = d[0]; break;
		case SPIDERS: if ((e = JavaBoxes::java(level, p.x, p.y, p.z))) e->v[0] = MobTypes::Spider; break;
		case POTIONS: if (ChestTileEntity* c = JavaBoxes::at(level, p.x, p.y, p.z)) { ItemInstance heal(373, 1, 8229); c->setItem(0, &heal); c->setItem(2, &heal); } break;
		case ITEMS: if (ChestTileEntity* c = JavaBoxes::at(level, p.x, p.y, p.z)) for (int k = 0; k + 5 <= m[4]; k += 5) {
				const int id = d[k + 1] | d[k + 2] << 8;
				if (!Item::items[id]) continue;
				ItemInstance it(id, d[k + 3], d[k + 4]);
				if (id == 258) it.setEnchant(Enchant::EFFICIENCY, 1);
				c->setItem(d[k], &it);
			}
			break;
		}
	}
}

//
// Java's loot tables: item, least, most, weight; levels: enchanted as at a table with 20 to 39
//
struct Row { short id; unsigned char least, most, weight; bool levels; };
struct Pool { const Row* rows; int n, least, most; };
static const Row CITY_ROWS[] = { { 264, 2, 7, 5 }, { 265, 4, 8, 10 }, { 266, 2, 7, 15 }, { 388, 2, 6, 2 }, { 435, 1, 10, 5 }, { 329, 1, 1, 3 }, { 417, 1, 1, 1 }, { 418, 1, 1, 1 }, { 419, 1, 1, 1 },
	{ 276, 1, 1, 3, true }, { 313, 1, 1, 3, true }, { 311, 1, 1, 3, true }, { 312, 1, 1, 3, true }, { 310, 1, 1, 3, true }, { 278, 1, 1, 3, true }, { 277, 1, 1, 3, true },
	{ 267, 1, 1, 3, true }, { 309, 1, 1, 3, true }, { 307, 1, 1, 3, true }, { 308, 1, 1, 3, true }, { 306, 1, 1, 3, true }, { 257, 1, 1, 3, true }, { 256, 1, 1, 3, true } };
static const Row MANSION_A[] = { { 420, 1, 1, 20 }, { 322, 1, 1, 15 }, { -322, 1, 1, 2 }, { 500, 1, 1, 15 }, { 501, 1, 1, 15 }, { 421, 1, 1, 20 }, { 303, 1, 1, 10 }, { 293, 1, 1, 15 }, { 311, 1, 1, 5 }, { 403, 1, 1, 10 } };
static const Row MANSION_B[] = { { 265, 1, 4, 10 }, { 266, 1, 4, 5 }, { 297, 1, 1, 20 }, { 296, 1, 4, 20 }, { 325, 1, 1, 10 }, { 331, 1, 4, 15 }, { 263, 1, 4, 15 }, { 362, 2, 4, 10 }, { 361, 2, 4, 10 }, { 435, 2, 4, 10 } };
static const Row MANSION_C[] = { { 352, 1, 8, 10 }, { 289, 1, 8, 10 }, { 367, 1, 8, 10 }, { 287, 1, 8, 10 } };

void fill(ChestTileEntity* chest, Random& random, Table table) {
	static const Pool CITY_POOLS[] = { { CITY_ROWS, 23, 2, 6 } }, MANSION_POOLS[] = { { MANSION_A, 10, 1, 3 }, { MANSION_B, 10, 1, 4 }, { MANSION_C, 4, 3, 3 } };
	const Pool* pools = table == CITY ? CITY_POOLS : MANSION_POOLS;
	for (int p = 0; p < (table == CITY ? 1 : 3); ++p) {
		const Pool& pool = pools[p];
		int total = 0;
		for (int i = 0; i < pool.n; ++i) total += pool.rows[i].weight;
		for (int k = pool.least + random.nextInt(pool.most - pool.least + 1); k > 0; --k) {
			int w = random.nextInt(total), i = 0;
			while ((w -= pool.rows[i].weight) >= 0) ++i;
			const Row& r = pool.rows[i];
			const int id = r.id < 0 ? -r.id : r.id;
			if (!Item::items[id]) continue;
			ItemInstance it(id, r.least + random.nextInt(r.most - r.least + 1), r.id < 0 ? 1 : 0);
			if (id == 403) { const int e = 1 + random.nextInt(Enchant::KINDS - 1); it.setEnchant(e, 1 + random.nextInt(Enchant::maxLevel(e))); }
			if (r.levels) Enchant::apply(it, Enchant::choose(random, it, 20 + random.nextInt(20)));
			int slot = random.nextInt(27);
			for (int n = 0; n < 27 && chest->getItem(slot) && !chest->getItem(slot)->isNull(); ++n) slot = (slot + 1) % 27;
			chest->setItem(slot, &it);
		}
	}
}

//
// End cities, after StructureEndCityPieces
//
class City {
public:
	City(long seed): random(seed), shipped(false) {}
	void plan(const P& at, int rot) {
		pieces.clear(); shipped = false;
		Piece a = add(pieces, piece("base_floor", at, rot, true));
		a = add(pieces, on(a, P(-1, 0, -1), "second_floor", rot, false));
		a = add(pieces, on(a, P(-1, 4, -1), "third_floor", rot, false));
		a = add(pieces, on(a, P(-1, 8, -1), "third_roof", rot, true));
		grow(TOWER, 1, a, P(), pieces);
	}
	Pieces pieces;
	Random random;
	bool shipped;
private:
	enum Part { HOUSE, TOWER, BRIDGE, FAT };
	static Piece on(const Piece& below, const P& by, const char* name, int rot, bool over) { return piece(name, below.at + turned(by, PLAIN, below.rot), rot, over); }
	static Piece& add(Pieces& list, const Piece& p) { list.push_back(p); return list.back(); }

	/// A part is kept only if it stands clear of the others
	bool grow(Part part, int depth, const Piece& from, const P& at, Pieces& list) {
		if (depth > 8) return false;
		Pieces fresh;
		if (!(part == HOUSE ? house(depth, from, at, fresh) : part == TOWER ? tower(depth, from, fresh) : part == BRIDGE ? bridge(depth, from, fresh) : fat(depth, from, fresh))) return false;
		const int group = random.nextInt() | 1;
		for (unsigned i = 0; i < fresh.size(); ++i) {
			fresh[i].group = group;
			for (unsigned k = 0; k < list.size(); ++k)
				if (list[k].hits(fresh[i])) { if (list[k].group != from.group) return false; break; }
		}
		list.insert(list.end(), fresh.begin(), fresh.end());
		return true;
	}
	bool house(int depth, const Piece& from, const P& at, Pieces& l) {
		const int r = from.rot;
		Piece a = add(l, on(from, at, "base_floor", r, true));
		const int kind = random.nextInt(3);
		if (kind == 0) add(l, on(a, P(-1, 4, -1), "base_roof", r, true));
		else if (kind == 1) {
			a = add(l, on(a, P(-1, 0, -1), "second_floor_2", r, false));
			a = add(l, on(a, P(-1, 8, -1), "second_roof", r, false));
			grow(TOWER, depth + 1, a, P(), l);
		} else {
			a = add(l, on(a, P(-1, 0, -1), "second_floor_2", r, false));
			a = add(l, on(a, P(-1, 4, -1), "third_floor_c", r, false));
			a = add(l, on(a, P(-1, 8, -1), "third_roof", r, true));
			grow(TOWER, depth + 1, a, P(), l);
		}
		return true;
	}
	bool tower(int depth, const Piece& from, Pieces& l) {
		static const struct { int rot; P by; } SIDES[4] = { { 0, P(1, -1, 0) }, { 1, P(6, -1, 1) }, { 3, P(0, -1, 5) }, { 2, P(5, -1, 6) } };
		const int r = from.rot, dx = 3 + random.nextInt(2), dz = 3 + random.nextInt(2);
		Piece a = add(l, on(from, P(dx, -3, dz), "tower_base", r, true));
		a = add(l, on(a, P(0, 7, 0), "tower_piece", r, true));
		Piece mid = a; bool bridges = random.nextInt(3) == 0;
		const int n = 1 + random.nextInt(3);
		for (int i = 0; i < n; ++i) {
			a = add(l, on(a, P(0, 4, 0), "tower_piece", r, true));
			if (i < n - 1 && random.nextInt(2)) { mid = a; bridges = true; }
		}
		if (bridges) {
			for (int i = 0; i < 4; ++i) {
				if (!random.nextInt(2)) continue;
				const Piece b = add(l, on(mid, SIDES[i].by, "bridge_end", (r + SIDES[i].rot) & 3, true));
				grow(BRIDGE, depth + 1, b, P(), l);
			}
		} else if (depth != 7) return grow(FAT, depth + 1, a, P(), l);
		add(l, on(a, P(-1, 4, -1), "tower_top", r, true));
		return true;
	}
	bool bridge(int depth, const Piece& from, Pieces& l) {
		const int r = from.rot, n = random.nextInt(4) + 1;
		Piece a = add(l, on(from, P(0, 0, -4), "bridge_piece", r, true));
		int up = 0;
		for (int i = 0; i < n; ++i) {
			if (random.nextInt(2)) { a = add(l, on(a, P(0, up, -4), "bridge_piece", r, true)); up = 0; continue; }
			a = random.nextInt(2) ? add(l, on(a, P(0, up, -4), "bridge_steep_stairs", r, true)) : add(l, on(a, P(0, up, -8), "bridge_gentle_stairs", r, true));
			up = 4;
		}
		if (shipped || random.nextInt(10 - depth) != 0) { if (!grow(HOUSE, depth + 1, a, P(-3, up + 1, -11), l)) return false; }
		else {
			const int sx = -8 + random.nextInt(8), sz = -70 + random.nextInt(10);
			add(l, on(a, P(sx, up, sz), "ship", r, true));
			shipped = true;
		}
		add(l, on(a, P(4, up, 0), "bridge_end", (r + 2) & 3, true));
		return true;
	}
	bool fat(int depth, const Piece& from, Pieces& l) {
		static const struct { int rot; P by; } SIDES[4] = { { 0, P(4, -1, 0) }, { 1, P(12, -1, 4) }, { 3, P(0, -1, 8) }, { 2, P(8, -1, 12) } };
		const int r = from.rot;
		Piece a = add(l, on(from, P(-3, 4, -3), "fat_tower_base", r, true));
		a = add(l, on(a, P(0, 4, 0), "fat_tower_middle", r, true));
		for (int i = 0; i < 2 && random.nextInt(3) != 0; ++i) {
			a = add(l, on(a, P(0, 8, 0), "fat_tower_middle", r, true));
			for (int k = 0; k < 4; ++k) {
				if (!random.nextInt(2)) continue;
				const Piece b = add(l, on(a, SIDES[k].by, "bridge_end", (r + SIDES[k].rot) & 3, true));
				grow(BRIDGE, depth + 1, b, P(), l);
			}
		}
		add(l, on(a, P(-2, 8, -2), "fat_tower_top", r, true));
		return true;
	}
};

/// A small island of its own, thick enough to stand on
static void island(Level* level, int cx, int cz, int top, int radius, long seed) {
	Random r(seed);
	float bumps[8];
	for (int i = 0; i < 8; ++i) bumps[i] = r.nextFloat() * 6;
	for (int x = cx - radius - 6; x <= cx + radius + 6; ++x) for (int z = cz - radius - 6; z <= cz + radius + 6; ++z) {
		if (x < 1 || z < 1 || x >= LEVEL_WIDTH - 1 || z >= LEVEL_DEPTH - 1) continue;
		const float dx = (float)(x - cx), dz = (float)(z - cz), turn = (atan2f(dz, dx) / Mth::TWO_PI + 1) * 8;
		const int a = (int)turn & 7;
		const float f = turn - (int)turn, wide = radius - 3 + bumps[a] + (bumps[(a + 1) & 7] - bumps[a]) * f, d = Mth::sqrt(dx * dx + dz * dz) / wide;
		if (d >= 1) continue;
		const int down = (int)((1 - d * d) * radius * 0.75f + 2 * Mth::sin(x * 0.7f) * Mth::cos(z * 0.6f));
		for (int y = top - Mth::Max(1, down); y <= top - (d > 0.85f ? 1 : 0); ++y) put(level, x, y, z, Tile::whiteStone->id, 0);
	}
}

/// The corners of the End's map, as far out as it goes
static const int CORNERS[2][2] = { { 40, 40 }, { 215, 215 } };
enum { ISLE_TOP = 48, ISLE_WIDE = 30 };

void endCities(Level* level) {
	if (!library.ready()) return;
	const int C = EndDimension::center();
	for (int k = 0; k < 2; ++k) {
		const int cx = CORNERS[k][0], cz = CORNERS[k][1];
		island(level, cx, cz, ISLE_TOP, ISLE_WIDE, level->getSeed() + k);
		City best(0); int most = 0;
		// plans are cheap: the biggest one that fits the map, clears the dragon's island and has its ship
		for (int i = 0; i < 400; ++i) {
			City city(level->getSeed() * 31 + k * 7919 + i);
			const int rot = city.random.nextInt(4);
			city.plan(P(cx, ISLE_TOP, cz), rot);
			bool fits = city.shipped;
			for (unsigned p = 0; p < city.pieces.size() && fits; ++p) {
				const Piece& q = city.pieces[p];
				const float nx = (float)Mth::clamp(C, q.lo.x, q.hi.x) - C, nz = (float)Mth::clamp(C, q.lo.z, q.hi.z) - C;
				fits = q.lo.x > 1 && q.lo.z > 1 && q.hi.x < LEVEL_WIDTH - 2 && q.hi.z < LEVEL_DEPTH - 2 && q.hi.y < 125 && nx * nx + nz * nz > 74 * 74;
			}
			if (fits && (int)city.pieces.size() > most) { most = city.pieces.size(); std::swap(best.pieces, city.pieces); if (most > 60) break; }
		}
		const Clip all = { 1, 1, LEVEL_WIDTH - 2, LEVEL_DEPTH - 2 };
		for (unsigned i = 0; i < best.pieces.size(); ++i) build(level, best.pieces[i], all, CITY);
		LOGI("End city at %d %d: %d pieces\n", cx, cz, most);
	}
	library.letGo();
}

//
// The full size End: void around the dragon's island, then islands out to the edge, four of them with a city
//
static bool bigEnd() { return LEVEL_WIDTH > 256; }

const std::vector<Isle>& isles(long seed) {
	static std::vector<Isle> all;
	static long made = 0; static int width = 0;
	if (width == LEVEL_WIDTH && made == seed) return all;
	made = seed; width = LEVEL_WIDTH;
	all.clear();
	Random r(seed ^ 0x15E5);
	const int C = EndDimension::center();
	for (int k = 0; k < 4; ++k) {
		const int far_ = 165 + r.nextInt(50), side = 165 + r.nextInt(50);
		Isle i = { C + (k & 1 ? far_ : -far_), C + (k & 2 ? side : -side), 38 + r.nextInt(10), 54 + r.nextInt(8), k };
		all.push_back(i);
	}
	const int CELL = 72, n = LEVEL_WIDTH / CELL;
	for (int a = 0; a < n; ++a) for (int b = 0; b < n; ++b) {
		Isle i = { a * CELL + CELL / 2 + r.nextInt(41) - 20, b * CELL + CELL / 2 + r.nextInt(41) - 20, 0, 46 + r.nextInt(22), -1 };
		i.radius = r.nextInt(3) == 0 ? 6 + r.nextInt(8) : 16 + r.nextInt(20);
		const bool wanted = r.nextInt(5) != 0;
		const float d = Mth::sqrt((float)((i.x - C) * (i.x - C) + (i.z - C) * (i.z - C)));
		if (!wanted || d - i.radius < 150 || i.x - i.radius < 10 || i.z - i.radius < 10 || i.x + i.radius > LEVEL_WIDTH - 10 || i.z + i.radius > LEVEL_DEPTH - 10) continue;
		bool room = true;
		for (int k = 0; k < 4 && room; ++k) room = (i.x - all[k].x) * (i.x - all[k].x) + (i.z - all[k].z) * (i.z - all[k].z) > (i.radius + all[k].radius + 10) * (i.radius + all[k].radius + 10);
		if (room) all.push_back(i);
	}
	return all;
}

static struct { long seed; bool planned[4]; Pieces pieces[4]; int gx[4], gz[4]; } s_cities;

static const Pieces& cityOf(Level* level, int k) {
	if (s_cities.seed != level->getSeed()) { s_cities.seed = level->getSeed(); for (int i = 0; i < 4; ++i) { s_cities.planned[i] = false; Pieces().swap(s_cities.pieces[i]); } }
	if (s_cities.planned[k] || !library.ready()) return s_cities.pieces[k];
	s_cities.planned[k] = true;
	const Isle isle = isles(level->getSeed())[k];
	Pieces& best = s_cities.pieces[k];
	const int C = EndDimension::center();
	int most = 0;
	for (int i = 0; i < 200 && most <= 45; ++i) {
		City city(level->getSeed() * 31 + k * 7919 + i);
		const int rot = city.random.nextInt(4);
		city.plan(P(isle.x, isle.top, isle.z), rot);
		bool fits = city.shipped || k > 1; // two of the four are sure to have their ship
		for (unsigned p = 0; p < city.pieces.size() && fits; ++p) {
			const Piece& q = city.pieces[p];
			const float nx = (float)Mth::clamp(C, q.lo.x, q.hi.x) - C, nz = (float)Mth::clamp(C, q.lo.z, q.hi.z) - C;
			fits = q.lo.x > 3 && q.lo.z > 3 && q.hi.x < LEVEL_WIDTH - 4 && q.hi.z < LEVEL_DEPTH - 4 && q.hi.y < 125 && nx * nx + nz * nz > 110 * 110;
		}
		if (fits && (int)city.pieces.size() > most) { most = city.pieces.size(); best.swap(city.pieces); }
	}
	// the way back stands on the side towards the middle, clear of the houses
	s_cities.gx[k] = isle.x; s_cities.gz[k] = isle.z;
	for (int n = 0; n < 24; ++n) {
		const float a = atan2f((float)(C - isle.z), (float)(C - isle.x)) + (n & 1 ? 1 : -1) * ((n + 1) / 2) * 0.26f;
		const int x = isle.x + (int)(cosf(a) * (isle.radius - 10)), z = isle.z + (int)(sinf(a) * (isle.radius - 10));
		bool clear = true;
		for (unsigned p = 0; p < best.size() && clear; ++p) clear = x + 4 < best[p].lo.x || x - 4 > best[p].hi.x || z + 4 < best[p].lo.z || z - 4 > best[p].hi.z;
		s_cities.gx[k] = x; s_cities.gz[k] = z;
		if (clear) break;
	}
	LOGI("End city at %d %d: %d pieces\n", isle.x, isle.z, most);
	return best;
}

static bool lonely(Level* level, int x, int y, int z, int but) {
	static const int X[4] = { 0, 0, -1, 1 }, Z[4] = { -1, 1, 0, 0 };
	for (int f = 0; f < 4; ++f) if (f != but && !level->isEmptyTile(x + X[f], y, z + Z[f])) return false;
	return true;
}

/// Java's ChorusFlowerBlock.generatePlant
static void chorus(Level* level, const P& p, Random& r, const P& root, int depth) {
	static const int X[4] = { 0, 0, -1, 1 }, Z[4] = { -1, 1, 0, 0 };
	const int tall = r.nextInt(4) + 1 + (depth == 0);
	for (int j = 1; j <= tall; ++j) {
		if (p.y + j > 120 || !lonely(level, p.x, p.y + j, p.z, -1)) return;
		put(level, p.x, p.y + j, p.z, CHORUS_PLANT, 0);
	}
	bool arms = false;
	if (depth < 4) for (int n = r.nextInt(4) + (depth == 0); n > 0; --n) {
		const int f = r.nextInt(4);
		const P q(p.x + X[f], p.y + tall, p.z + Z[f]);
		if (Mth::abs((float)(q.x - root.x)) >= 7 || Mth::abs((float)(q.z - root.z)) >= 7 || !level->isEmptyTile(q.x, q.y, q.z) || !level->isEmptyTile(q.x, q.y - 1, q.z) || !lonely(level, q.x, q.y, q.z, f ^ 1)) continue;
		arms = true;
		put(level, q.x, q.y, q.z, CHORUS_PLANT, 0);
		chorus(level, q, r, root, depth + 1);
	}
	if (!arms) put(level, p.x, p.y + tall, p.z, CHORUS_FLOWER, 5);
}

static void frame(Level* level, int x, int y, int z, bool open, const Clip& clip) {
	for (int dy = -2; dy <= 2; ++dy) for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz) {
		if (x + dx < clip.x0 || x + dx > clip.x1 || z + dz < clip.z0 || z + dz > clip.z1) continue;
		const bool mid = dx == 0 && dz == 0;
		if (dy == 0) put(level, x + dx, y, z + dz, mid && open ? END_GATEWAY : 0, 0);
		else if (Mth::abs(dy) == 2) put(level, x + dx, y + dy, z + dz, mid ? 7 : 0, 0);
		else put(level, x + dx, y + dy, z + dz, mid || dx == 0 || dz == 0 ? 7 : 0, 0);
	}
}

void endLand(Level* level, int xt, int zt, Random& random) {
	if (!bigEnd()) return;
	const Clip clip = { xt * 16 + 8, zt * 16 + 8, xt * 16 + 23, zt * 16 + 23 };
	const int C = EndDimension::center(), mx = clip.x0 + 8 - C, mz = clip.z0 + 8 - C;
	if (mx * mx + mz * mz < 120 * 120) return;
	const std::vector<Isle>& all = isles(level->getSeed());
	bool city = false;
	if (level->rule(GameRule::STRUCTURES)) for (int k = 0; k < 4; ++k) {
		if (Mth::abs((float)(clip.x0 + 8 - all[k].x)) > 180 || Mth::abs((float)(clip.z0 + 8 - all[k].z)) > 180) continue;
		const Pieces& pieces = cityOf(level, k);
		for (unsigned i = 0; i < pieces.size(); ++i) {
			const Piece& p = pieces[i];
			if (clip.x1 < p.lo.x || clip.x0 > p.hi.x || clip.z1 < p.lo.z || clip.z0 > p.hi.z) continue;
			build(level, p, clip, CITY);
			city = true;
		}
		const int gx = s_cities.gx[k], gz = s_cities.gz[k];
		if (gx + 1 >= clip.x0 && gx - 1 <= clip.x1 && gz + 1 >= clip.z0 && gz - 1 <= clip.z1) { frame(level, gx, all[k].top + 3, gz, true, clip); city = true; }
	}
	if (city) return;
	for (int n = random.nextInt(5); n > 0; --n) {
		const int x = clip.x0 + random.nextInt(16), z = clip.z0 + random.nextInt(16);
		int y = 90;
		while (y > 20 && level->isEmptyTile(x, y, z)) --y;
		if (level->getTile(x, y, z) != Tile::whiteStone->id) continue;
		const P p(x, y + 1, z);
		put(level, p.x, p.y, p.z, CHORUS_PLANT, 0);
		chorus(level, p, random, p, 0);
	}
}

static void gate(int k, int back, int& x, int& z) {
	if (bigEnd()) { // one at each corner of the dragon's island, to the city out that way
		const int C = EndDimension::center();
		x = back ? s_cities.gx[k] : C + (k & 1 ? 38 : -38); z = back ? s_cities.gz[k] : C + (k & 2 ? 38 : -38);
		return;
	}
	const int C = EndDimension::center(), s = k ? 1 : -1;
	x = back ? CORNERS[k][0] - s * 18 : C + s * 38; z = back ? CORNERS[k][1] - s * 18 : C + s * 38;
}

void through(Level* level, int x, int z, Entity* who) {
	if (bigEnd()) for (int k = 0; k < 4; ++k) cityOf(level, k);
	for (int k = 0; k < (bigEnd() ? 4 : 2); ++k) for (int back = 0; back < 2; ++back) {
		int gx, gz;
		gate(k, back, gx, gz);
		if (Mth::abs(gx - x) > 2 || Mth::abs(gz - z) > 2) continue;
		gate(k, !back, gx, gz);
		if (bigEnd() && level->getChunkSource()->isChunkCache) { // the land there has to be made first
			who->moveTo(gx + 2.5f, 100, gz + 2.5f, who->yRot, who->xRot);
			((ChunkCache*)level->getChunkSource())->loadAround(gx >> 4, gz >> 4, 1);
		}
		int y = 100;
		while (y > 20 && level->getTile(gx + 2, y, gz + 2) != Tile::whiteStone->id) --y;
		if (y <= 20) { y = ISLE_TOP; put(level, gx + 2, y, gz + 2, Tile::whiteStone->id, 0); }
		level->playSound(who, "entity.endermen.teleport", 1, 1);
		who->moveTo(gx + 2.5f, y + 1.05f + who->heightOffset, gz + 2.5f, who->yRot, who->xRot);
		who->xd = who->yd = who->zd = 0; who->fallDistance = 0;
		level->playSound(who, "entity.endermen.teleport", 1, 1);
		return;
	}
}

/// Java opens one in the sky when the dragon dies. Here they stand at the edge towards each city, with one back
void gateway(Level* level, bool open) {
	if (bigEnd()) { // the ones back are made with their islands
		const Clip all = { 1, 1, LEVEL_WIDTH - 2, LEVEL_DEPTH - 2 };
		for (int k = 0; k < 4; ++k) {
			int x, z, y = 100;
			gate(k, 0, x, z);
			while (y > 20 && level->getTile(x, y, z) != Tile::whiteStone->id) --y;
			frame(level, x, (y > 20 ? y : ISLE_TOP) + 3, z, open, all);
		}
		return;
	}
	for (int k = 0; k < 2; ++k) for (int back = 0; back < 2; ++back) {
		int x, z, y = 100;
		gate(k, back, x, z);
		while (y > 20 && level->getTile(x, y, z) != Tile::whiteStone->id) --y;
		if (y <= 20) { y = ISLE_TOP; }
		y += 3;
		for (int dy = -2; dy <= 2; ++dy) for (int dx = -1; dx <= 1; ++dx) for (int dz = -1; dz <= 1; ++dz) {
			const bool mid = dx == 0 && dz == 0;
			if (dy == 0) put(level, x + dx, y, z + dz, mid ? (open ? END_GATEWAY : 0) : 0, 0);
			else if (Mth::abs(dy) == 2) put(level, x + dx, y + dy, z + dz, mid ? 7 : 0, 0);
			else put(level, x + dx, y + dy, z + dz, mid || dx == 0 || dz == 0 ? 7 : 0, 0);
		}
	}
}

//
// Woodland mansions, after WoodlandMansionPieces
//
class Grid {
public:
	Grid(int beyond = 5): beyond(beyond) { memset(v, 0, sizeof v); }
	void set(int x, int z, int n) { if (x >= 0 && x < 11 && z >= 0 && z < 11) v[x][z] = n; }
	void set(int x0, int z0, int x1, int z1, int n) { for (int z = z0; z <= z1; ++z) for (int x = x0; x <= x1; ++x) set(x, z, n); }
	void setIf(int x, int z, int is, int n) { if (get(x, z) == is) set(x, z, n); }
	int get(int x, int z) const { return x >= 0 && x < 11 && z >= 0 && z < 11 ? v[x][z] : beyond; }
	bool near(int x, int z, int n) const { return get(x - 1, z) == n || get(x + 1, z) == n || get(x, z + 1) == n || get(x, z - 1) == n; }
	bool house(int x, int z) const { const int n = get(x, z); return n >= 1 && n <= 4; }
private:
	int v[11][11], beyond;
};

// Java's facings here: 0 south, 1 west, 2 north, 3 east; clockwise is one more
enum { SOUTH, WEST, NORTH, EAST, NOWHERE = -1, UPWARDS = -2 };
static const int DX[4] = { 0, -1, 0, 1 }, DZ[4] = { 1, 0, -1, 0 }, ROUND[4] = { NORTH, EAST, SOUTH, WEST };
enum { ROOM_1 = 0x10000, ROOM_2 = 0x20000, ROOM_4 = 0x40000, ROOM = 0xF0000, ENTRY = 0x100000, DOOR = 0x200000, STAIRS = 0x400000, HOLE = 0x800000 };

class MansionPlan {
public:
	MansionPlan(Random& random): r(random), ex(7), ez(4) {
		base.set(ex, ez, ex + 1, ez + 1, 3);
		base.set(ex - 1, ez, ex - 1, ez + 1, 2);
		base.set(ex + 2, ez - 2, ex + 3, ez + 3, 5);
		base.set(ex + 1, ez - 2, ex + 1, ez - 1, 1);
		base.set(ex + 1, ez + 2, ex + 1, ez + 3, 1);
		base.set(ex - 1, ez - 1, 1);
		base.set(ex - 1, ez + 2, 1);
		base.set(0, 0, 11, 1, 5);
		base.set(0, 9, 11, 11, 5);
		corridor(base, ex, ez - 2, WEST, 6);
		corridor(base, ex, ez + 3, WEST, 6);
		corridor(base, ex - 2, ez - 1, WEST, 3);
		corridor(base, ex - 2, ez + 2, WEST, 3);
		while (clean(base)) {}
		rooms(base, floors[0]);
		rooms(base, floors[1]);
		floors[0].set(ex + 1, ez, ex + 1, ez + 1, HOLE);
		floors[1].set(ex + 1, ez, ex + 1, ez + 1, HOLE);
		thirdFloor();
		rooms(third, floors[2]);
	}
	bool isRoom(int x, int z, int floor, int id) const { return (floors[floor].get(x, z) & 0xFFFF) == id; }
	int partner(int x, int z, int floor, int id) const { for (int i = 0; i < 4; ++i) if (isRoom(x + DX[ROUND[i]], z + DZ[ROUND[i]], floor, id)) return ROUND[i]; return NOWHERE; }
	Random& r;
	Grid base, third, floors[3];
	const int ex, ez;
private:
	void corridor(Grid& g, int x, int z, int f, int n) {
		if (n <= 0) return;
		const int nx = x + DX[f], nz = z + DZ[f], cw = (f + 1) & 3, ccw = (f + 3) & 3;
		g.set(x, z, 1);
		g.setIf(nx, nz, 0, 1);
		for (int i = 0; i < 8; ++i) {
			const int t = r.nextInt(4);
			if (t == ((f + 2) & 3) || (t == EAST && r.nextInt(2))) continue;
			if (g.get(nx + DX[t], nz + DZ[t]) != 0 || g.get(nx + DX[t] * 2, nz + DZ[t] * 2) != 0) continue;
			corridor(g, nx + DX[t], nz + DZ[t], t, n - 1);
			break;
		}
		g.setIf(x + DX[cw], z + DZ[cw], 0, 2); g.setIf(x + DX[ccw], z + DZ[ccw], 0, 2);
		g.setIf(nx + DX[cw], nz + DZ[cw], 0, 2); g.setIf(nx + DX[ccw], nz + DZ[ccw], 0, 2);
		g.setIf(x + DX[f] * 2, z + DZ[f] * 2, 0, 2);
		g.setIf(x + DX[cw] * 2, z + DZ[cw] * 2, 0, 2); g.setIf(x + DX[ccw] * 2, z + DZ[ccw] * 2, 0, 2);
	}
	static bool clean(Grid& g) {
		bool any = false;
		for (int z = 0; z < 11; ++z) for (int x = 0; x < 11; ++x) {
			if (g.get(x, z) != 0) continue;
			const int n = g.house(x + 1, z) + g.house(x - 1, z) + g.house(x, z + 1) + g.house(x, z - 1);
			if (n >= 3) { g.set(x, z, 2); any = true; }
			else if (n == 2 && g.house(x + 1, z + 1) + g.house(x - 1, z + 1) + g.house(x + 1, z - 1) + g.house(x - 1, z - 1) <= 1) { g.set(x, z, 2); any = true; }
		}
		return any;
	}
	void thirdFloor() {
		std::vector<std::pair<int, int> > c;
		Grid& f = floors[1];
		for (int z = 0; z < 11; ++z) for (int x = 0; x < 11; ++x) { const int n = f.get(x, z); if ((n & ROOM) == ROOM_2 && (n & DOOR)) c.push_back(std::make_pair(x, z)); }
		if (c.empty()) { third.set(0, 0, 11, 11, 5); return; }
		const std::pair<int, int> at = c[r.nextInt(c.size())];
		const int was = f.get(at.first, at.second);
		f.set(at.first, at.second, was | STAIRS);
		const int to = Mth::Max(0, partner(at.first, at.second, 1, was & 0xFFFF)), nx = at.first + DX[to], nz = at.second + DZ[to];
		for (int z = 0; z < 11; ++z) for (int x = 0; x < 11; ++x) {
			if (!base.house(x, z)) third.set(x, z, 5);
			else if (x == at.first && z == at.second) third.set(x, z, 3);
			else if (x == nx && z == nz) { third.set(x, z, 3); floors[2].set(x, z, HOLE); }
		}
		std::vector<int> ways;
		for (int i = 0; i < 4; ++i) if (third.get(nx + DX[ROUND[i]], nz + DZ[ROUND[i]]) == 0) ways.push_back(ROUND[i]);
		if (ways.empty()) { third.set(0, 0, 11, 11, 5); f.set(at.first, at.second, was); return; }
		const int d = ways[r.nextInt(ways.size())];
		corridor(third, nx + DX[d], nz + DZ[d], d, 4);
		while (clean(third)) {}
	}
	void rooms(const Grid& g, Grid& out) {
		std::vector<std::pair<int, int> > c;
		for (int z = 0; z < 11; ++z) for (int x = 0; x < 11; ++x) if (g.get(x, z) == 2) c.push_back(std::make_pair(x, z));
		for (int i = (int)c.size(); i > 1; --i) std::swap(c[i - 1], c[r.nextInt(i)]);
		#define FREE(a, b) (out.get(a, b) == 0 && g.get(a, b) == 2)
		int id = 10;
		for (unsigned i = 0; i < c.size(); ++i) {
			const int x = c[i].first, z = c[i].second;
			if (out.get(x, z) != 0) continue;
			int x0 = x, x1 = x, z0 = z, z1 = z, size = ROOM_1;
			if (FREE(x + 1, z) && FREE(x, z + 1) && FREE(x + 1, z + 1)) { ++x1; ++z1; size = ROOM_4; }
			else if (FREE(x - 1, z) && FREE(x, z + 1) && FREE(x - 1, z + 1)) { --x0; ++z1; size = ROOM_4; }
			else if (FREE(x - 1, z) && FREE(x, z - 1) && FREE(x - 1, z - 1)) { --x0; --z0; size = ROOM_4; }
			else if (FREE(x + 1, z)) { ++x1; size = ROOM_2; }
			else if (FREE(x, z + 1)) { ++z1; size = ROOM_2; }
			else if (FREE(x - 1, z)) { --x0; size = ROOM_2; }
			else if (FREE(x, z - 1)) { --z0; size = ROOM_2; }
			int dx = r.nextInt(2) ? x0 : x1, dz = r.nextInt(2) ? z0 : z1, door = DOOR;
			if (!g.near(dx, dz, 1)) {
				dx = dx == x0 ? x1 : x0; dz = dz == z0 ? z1 : z0;
				if (!g.near(dx, dz, 1)) {
					dz = dz == z0 ? z1 : z0;
					if (!g.near(dx, dz, 1)) {
						dx = dx == x0 ? x1 : x0; dz = dz == z0 ? z1 : z0;
						if (!g.near(dx, dz, 1)) { door = 0; dx = x0; dz = z0; }
					}
				}
			}
			for (int b = z0; b <= z1; ++b) for (int a = x0; a <= x1; ++a) out.set(a, b, a == dx && b == dz ? ENTRY | door | size | id : size | id);
			++id;
		}
		#undef FREE
	}
};

class MansionBuilder {
public:
	MansionBuilder(Random& random, Pieces& list): r(random), list(list) {}
	void build(const P& at, int rot, const MansionPlan& plan) {
		R = rot;
		Walker low; low.at = at; low.rot = rot; low.wall = "wall_flat";
		add("entrance", go(low.at, WEST, 9), rot);
		low.at = go(low.at, SOUTH, 16);
		Walker up = low; up.at.y += 8; up.wall = "wall_window";
		const Grid &a = plan.base, &b = plan.third;
		ox = plan.ex + 1; oz = plan.ez + 1;
		walls(low, a, SOUTH, ox, oz, plan.ex + 1, plan.ez);
		walls(up, a, SOUTH, ox, oz, plan.ex + 1, plan.ez);
		bool done = false;
		for (int z = 0; z < 11 && !done; ++z) for (int x = 10; x >= 0 && !done; --x) {
			if (!b.house(x, z)) continue;
			Walker top; top.rot = rot; top.wall = "wall_window";
			top.at = low.at0(at) + P(0, 19, 0);
			top.at = go(go(top.at, SOUTH, 8 + (z - oz) * 8), EAST, (x - ox) * 8);
			straight(top);
			walls(top, b, SOUTH, x, z, x, z);
			done = true;
		}
		roof(at + P(0, 16, 0), a, &b);
		roof(at + P(0, 27, 0), b, NULL);
		for (int f = 0; f < 3; ++f) floor(at + P(0, 8 * f + (f == 2 ? 3 : 0), 0), f, plan, f == 2 ? b : a);
	}
private:
	struct Walker { P at; int rot; const char* wall; P at0(const P& start) const { return start; } };
	Random& r;
	Pieces& list;
	int R, ox, oz;

	/// n blocks towards a facing of the plan, turned with the house (or with a wall's own turn)
	static P go(const P& p, int f, int n, int rot) { const int t = (f + rot) & 3; return p + P(DX[t] * n, 0, DZ[t] * n); }
	P go(const P& p, int f, int n) const { return go(p, f, n, R); }
	static P up(const P& p) { return p + P(0, 1, 0); }
	void add(const char* name, const P& at, int rot, int mirror = PLAIN) { list.push_back(piece(name, at, rot & 3, true, mirror)); }

	void straight(Walker& w) { add(w.wall, go(w.at, EAST, 7, w.rot), w.rot); w.at = go(w.at, SOUTH, 8, w.rot); }
	void corner(Walker& w) { w.at = go(w.at, SOUTH, -1, w.rot); add("wall_corner", w.at, w.rot); w.at = go(go(w.at, SOUTH, -7, w.rot), WEST, -6, w.rot); w.rot = (w.rot + 1) & 3; }
	void inner(Walker& w) { w.at = go(go(w.at, SOUTH, 6, w.rot), EAST, 8, w.rot); w.rot = (w.rot + 3) & 3; }
	void walls(Walker& w, const Grid& g, int f, int x, int z, int tx, int tz) {
		const int start = f;
		do {
			const int left = (f + 3) & 3;
			if (!g.house(x + DX[f], z + DZ[f])) {
				corner(w);
				f = (f + 1) & 3;
				if (x != tx || z != tz || start != f) straight(w);
			} else if (g.house(x + DX[f] + DX[left], z + DZ[f] + DZ[left])) {
				inner(w);
				x += DX[f]; z += DZ[f]; f = left;
			} else {
				x += DX[f]; z += DZ[f];
				if (x != tx || z != tz || start != f) straight(w);
			}
		} while (x != tx || z != tz || start != f);
	}
	P cell(const P& at, int x, int z) const { return go(go(at, SOUTH, 8 + (z - oz) * 8), EAST, (x - ox) * 8); }

	void roof(const P& at, const Grid& g, const Grid* above) {
		for (int z = 0; z < 11; ++z) for (int x = 0; x < 11; ++x) {
			if (!g.house(x, z) || (above && above->house(x, z))) continue;
			const P p = cell(at, x, z);
			add("roof", p + P(0, 3, 0), R);
			if (!g.house(x + 1, z)) add("roof_front", go(p, EAST, 6), R);
			if (!g.house(x - 1, z)) add("roof_front", go(p, SOUTH, 7), R + 2);
			if (!g.house(x, z - 1)) add("roof_front", go(p, WEST, 1), R + 3);
			if (!g.house(x, z + 1)) add("roof_front", go(go(p, EAST, 6), SOUTH, 6), R + 1);
		}
		if (above) for (int z = 0; z < 11; ++z) for (int x = 0; x < 11; ++x) {
			if (!g.house(x, z) || !above->house(x, z)) continue;
			const P p = cell(at, x, z);
			const bool e = !g.house(x + 1, z), w = !g.house(x - 1, z), n = !g.house(x, z - 1), s = !g.house(x, z + 1);
			if (e) add("small_wall", go(p, EAST, 7), R);
			if (w) add("small_wall", go(go(p, WEST, 1), SOUTH, 6), R + 2);
			if (n) add("small_wall", go(p, NORTH, 1), R + 3);
			if (s) add("small_wall", go(go(p, EAST, 6), SOUTH, 7), R + 1);
			if (e && n) add("small_wall_corner", go(go(p, EAST, 7), NORTH, 2), R);
			if (e && s) add("small_wall_corner", go(go(p, EAST, 8), SOUTH, 7), R + 1);
			if (w && n) add("small_wall_corner", go(go(p, WEST, 2), NORTH, 1), R + 3);
			if (w && s) add("small_wall_corner", go(go(p, WEST, 1), SOUTH, 8), R + 2);
		}
		for (int z = 0; z < 11; ++z) for (int x = 0; x < 11; ++x) {
			if (!g.house(x, z) || (above && above->house(x, z))) continue;
			const P p = cell(at, x, z);
			if (!g.house(x + 1, z)) {
				const P q = go(p, EAST, 6);
				if (!g.house(x, z + 1)) add("roof_corner", go(q, SOUTH, 6), R);
				else if (g.house(x + 1, z + 1)) add("roof_inner_corner", go(q, SOUTH, 5), R);
				if (!g.house(x, z - 1)) add("roof_corner", q, R + 3);
				else if (g.house(x + 1, z - 1)) add("roof_inner_corner", go(go(p, EAST, 9), NORTH, 2), R + 1);
			}
			if (!g.house(x - 1, z)) {
				if (!g.house(x, z + 1)) add("roof_corner", go(p, SOUTH, 6), R + 1);
				else if (g.house(x - 1, z + 1)) add("roof_inner_corner", go(go(p, SOUTH, 8), WEST, 3), R + 3);
				if (!g.house(x, z - 1)) add("roof_corner", p, R + 2);
				else if (g.house(x - 1, z - 1)) add("roof_inner_corner", go(p, SOUTH, 1), R + 2);
			}
		}
	}

	void floor(const P& at, int f, const MansionPlan& plan, const Grid& g) {
		const Grid& q = plan.floors[f];
		#define OPEN(a, b) (g.get(a, b) == 1 || (q.get(a, b) & HOLE))
		for (int z = 0; z < 11; ++z) for (int x = 0; x < 11; ++x) {
			if (g.get(x, z) != 1) continue;
			const P p = cell(at, x, z);
			add("corridor_floor", p, R);
			if (OPEN(x, z - 1)) add("carpet_north", up(go(p, EAST, 1)), R);
			if (OPEN(x + 1, z)) add("carpet_east", up(go(go(p, SOUTH, 1), EAST, 5)), R);
			if (OPEN(x, z + 1)) add(f ? "carpet_south_2" : "carpet_south", go(go(p, SOUTH, 5), WEST, 1), R);
			if (OPEN(x - 1, z)) add(f ? "carpet_west_2" : "carpet_west", go(go(p, WEST, 1), NORTH, 1), R);
		}
		#undef OPEN
		const char *wall = f ? "indoors_wall_2" : "indoors_wall", *door = f ? "indoors_door_2" : "indoors_door";
		for (int z = 0; z < 11; ++z) for (int x = 0; x < 11; ++x) {
			bool stairwell = f == 2 && g.get(x, z) == 3;
			if (g.get(x, z) != 2 && !stairwell) continue;
			const int n = q.get(x, z), size = n & ROOM, id = n & 0xFFFF;
			stairwell = stairwell && (n & HOLE);
			std::vector<int> ways;
			if (n & DOOR) for (int i = 0; i < 4; ++i) if (g.get(x + DX[ROUND[i]], z + DZ[ROUND[i]]) == 1) ways.push_back(ROUND[i]);
			const int way = !ways.empty() ? ways[r.nextInt(ways.size())] : n & ENTRY ? (int)UPWARDS : (int)NOWHERE;
			const P p = go(go(at, SOUTH, 8 + (z - oz) * 8), EAST, -1 + (x - ox) * 8);
			if (g.house(x - 1, z) && !plan.isRoom(x - 1, z, f, id)) add(way == WEST ? door : wall, p, R);
			if (g.get(x + 1, z) == 1 && !stairwell) add(way == EAST ? door : wall, go(p, EAST, 8), R);
			if (g.house(x, z + 1) && !plan.isRoom(x, z + 1, f, id)) add(way == SOUTH ? door : wall, go(go(p, SOUTH, 7), EAST, 7), R + 1);
			if (g.get(x, z - 1) == 1 && !stairwell) add(way == NORTH ? door : wall, go(go(p, NORTH, 1), EAST, 7), R + 1);
			if (size == ROOM_1) one(p, way, f);
			else if (size == ROOM_2 && way != NOWHERE) two(p, plan.partner(x, z, f, id), way, f, (n & STAIRS) != 0);
			else if (size == ROOM_4 && way != NOWHERE && way != UPWARDS) {
				int side = (way + 1) & 3;
				if (!plan.isRoom(x + DX[side], z + DZ[side], f, id)) side = (side + 2) & 3;
				four(p, side, way, f);
			} else if (size == ROOM_4 && way == UPWARDS) add("2x2_s1", go(p, EAST, 1), R);
		}
	}

	const char* name(const char* stem, int n) { static char s[24]; sprintf(s, "%s%d", stem, 1 + r.nextInt(n)); return s; }
	const char* roomA(int f) { return f ? name("1x1_b", 4) : name("1x1_a", 5); }
	const char* side2(int f, bool stairs) { return f ? stairs ? "1x2_c_stairs" : name("1x2_c", 4) : name("1x2_a", 9); }
	const char* front2(int f, bool stairs) { return f ? stairs ? "1x2_d_stairs" : name("1x2_d", 5) : name("1x2_b", 5); }

	void one(const P& p, int way, int f) {
		const char* s = roomA(f);
		int turn = 0;
		if (way == NORTH) turn = 3; else if (way == WEST) turn = 2; else if (way == SOUTH) turn = 1;
		else if (way != EAST) s = name("1x1_as", 4);
		// where the corner (1, 0) of a 7x7 room goes when it is turned in its place
		P c = turn == 0 ? P(1, 0, 0) : turn == 1 ? P(7, 0, 0) : turn == 2 ? P(7, 0, 6) : P(1, 0, 6);
		c = turned(c, PLAIN, R);
		add(s, p + P(c.x, 0, c.z), turn + R);
	}
	void two(const P& p, int other, int way, int f, bool stairs) {
		if (way == EAST && other == SOUTH) add(side2(f, stairs), go(p, EAST, 1), R);
		else if (way == EAST && other == NORTH) add(side2(f, stairs), go(go(p, EAST, 1), SOUTH, 6), R, LEFT_RIGHT);
		else if (way == WEST && other == NORTH) add(side2(f, stairs), go(go(p, EAST, 7), SOUTH, 6), R + 2);
		else if (way == WEST && other == SOUTH) add(side2(f, stairs), go(p, EAST, 7), R, FRONT_BACK);
		else if (way == SOUTH && other == EAST) add(side2(f, stairs), go(p, EAST, 1), R + 1, LEFT_RIGHT);
		else if (way == SOUTH && other == WEST) add(side2(f, stairs), go(p, EAST, 7), R + 1);
		else if (way == NORTH && other == WEST) add(side2(f, stairs), go(go(p, EAST, 7), SOUTH, 6), R + 1, FRONT_BACK);
		else if (way == NORTH && other == EAST) add(side2(f, stairs), go(go(p, EAST, 1), SOUTH, 6), R + 3);
		else if (way == SOUTH && other == NORTH) add(front2(f, stairs), go(go(p, EAST, 1), NORTH, 8), R);
		else if (way == NORTH && other == SOUTH) add(front2(f, stairs), go(go(p, EAST, 7), SOUTH, 14), R + 2);
		else if (way == WEST && other == EAST) add(front2(f, stairs), go(p, EAST, 15), R + 1);
		else if (way == EAST && other == WEST) add(front2(f, stairs), go(go(p, WEST, 7), SOUTH, 6), R + 3);
		else if (way == UPWARDS && other == EAST) add(f ? "1x2_se1" : name("1x2_s", 2), go(p, EAST, 15), R + 1);
		else if (way == UPWARDS && other == SOUTH) add(f ? "1x2_se1" : name("1x2_s", 2), go(p, EAST, 1), R);
	}
	void four(const P& p, int side, int way, int f) {
		int e = 0, s = 0, rot = R, mirror = PLAIN;
		if (way == EAST && side == SOUTH) e = -7;
		else if (way == EAST && side == NORTH) { e = -7; s = 6; mirror = LEFT_RIGHT; }
		else if (way == NORTH && side == EAST) { e = 1; s = 14; rot = R + 3; }
		else if (way == NORTH && side == WEST) { e = 7; s = 14; rot = R + 3; mirror = LEFT_RIGHT; }
		else if (way == SOUTH && side == WEST) { e = 7; s = -8; rot = R + 1; }
		else if (way == SOUTH && side == EAST) { e = 1; s = -8; rot = R + 1; mirror = LEFT_RIGHT; }
		else if (way == WEST && side == NORTH) { e = 15; s = 6; rot = R + 2; }
		else if (way == WEST && side == SOUTH) { e = 15; mirror = FRONT_BACK; }
		add(f ? name("2x2_b", 5) : name("2x2_a", 4), go(go(p, EAST, e), SOUTH, s), rot, mirror);
	}
};

//
// Where they stand. Java asks for one try to 32x32 chunks (monuments) and 80x80 (mansions); this world
// is smaller than that, so the best places are looked for instead.
//
struct Site { int kind, x, z; Clip area; };
static struct { long seed; int width; bool known; std::vector<Site> sites; Pieces mansion; bool planned; } s_map = { 0, 0, false };

static bool all(BiomeSource* b, int x, int z, int radius, bool (*wanted)(int)) {
	for (int i = -radius; i <= radius; i += 4) for (int k = -radius; k <= radius; k += 4) if (!wanted(b->getCoarse((x + i) >> 2, (z + k) >> 2))) return false;
	return true;
}
static bool deep(int b) { return b == Biome::DEEP_OCEAN; }
static bool wet(int b) { return b == Biome::OCEAN || b == Biome::DEEP_OCEAN || b == Biome::RIVER || b == Biome::FROZEN_OCEAN || b == Biome::FROZEN_RIVER; }
static bool dark(int b) { return b == Biome::ROOFED_FOREST; }

typedef std::vector<std::pair<int, int> > Spots;
/// Where a monument or a mansion has room. Returns how good these places are, 0 for none.
static int grounds(BiomeSource* b, int kind, Spots& good) {
	const int n = LEVEL_WIDTH / 16, edge = kind ? 6 : 3;
	for (int step = 0; step < 4; ++step) { // the best first: a mansion takes the middle of the biggest dark wood there is
		for (int x = edge; x < n - edge; ++x) for (int z = edge; z < n - edge; ++z) {
			const int cx = x * 16 + 8, cz = z * 16 + 8;
			if (kind ? all(b, cx, cz, 32 - step * 8, dark) : all(b, cx, cz, step < 2 ? 16 : 8, step < 3 ? deep : wet) && all(b, cx, cz, step == 0 ? 32 : 28, wet)) good.push_back(std::make_pair(cx, cz));
		}
		if (!good.empty()) return 4 - step;
	}
	return 0;
}

int worth(BiomeSource* b) { Spots m, w; return grounds(b, 0, m) * 10 + grounds(b, 1, w); }

static void lookForSites(Level* level) {
	if (s_map.known && s_map.seed == level->getSeed() && s_map.width == LEVEL_WIDTH) return;
	s_map.known = true; s_map.seed = level->getSeed(); s_map.width = LEVEL_WIDTH; s_map.planned = false;
	s_map.sites.clear(); Pieces().swap(s_map.mansion);
	if (LEVEL_WIDTH <= 256 || !level->getLevelData()->hasFlag(LevelData::BIG_STRUCTURES)) return;
	BiomeSource* b = level->getBiomeSource();
	Random r(level->getSeed() ^ 0x9E7F2B);
	for (int kind = 0; kind < 2; ++kind) {
		std::vector<std::pair<int, int> > good;
		grounds(b, kind, good);
		for (int found = 0; found < (kind ? 1 : 2) && !good.empty(); ++found) {
			const std::pair<int, int> c = good[r.nextInt(good.size())];
			const int reach = kind ? 72 : 34;
			Site s = { kind, c.first, c.second, { c.first - reach, c.second - reach, c.first + reach, c.second + reach } };
			s_map.sites.push_back(s);
			LOGI("%s at %d %d\n", kind ? "Woodland mansion" : "Ocean monument", s.x, s.z);
			std::vector<std::pair<int, int> > away;
			for (unsigned i = 0; i < good.size(); ++i) if (Mth::abs((float)(good[i].first - c.first)) + Mth::abs((float)(good[i].second - c.second)) > 260) away.push_back(good[i]);
			good.swap(away);
		}
	}
}

bool find(Level* level, int kind, int n, int& x, int& z) {
	lookForSites(level);
	for (unsigned i = 0; i < s_map.sites.size(); ++i) if (s_map.sites[i].kind == kind && n-- == 0) { x = s_map.sites[i].x; z = s_map.sites[i].z; return true; }
	return false;
}

static void planMansion(Level* level, RandomLevelSource* land, Site& s) {
	s_map.planned = true;
	if (!library.ready()) return;
	Random r(level->getSeed() ^ 0x3A9515);
	const int rot = r.nextInt(4), a = rot == 1 || rot == 2 ? -5 : 5, b = rot == 2 || rot == 3 ? -5 : 5;
	const int xc = s.x >> 4, zc = s.z >> 4;
	int y = Mth::Min(Mth::Min(land->groundOf(xc, zc, 7, 7), land->groundOf(xc, zc, 7, 7 + b)), Mth::Min(land->groundOf(xc, zc, 7 + a, 7), land->groundOf(xc, zc, 7 + a, 7 + b)));
	y = Mth::clamp(y + 1, 63, 84);
	const MansionPlan plan(r);
	MansionBuilder(r, s_map.mansion).build(P(0, y, 0), rot, plan);
	// the plan grows away from its door: move the middle of it to the middle of the wood
	P lo(9999, 0, 9999), hi(-9999, 0, -9999);
	for (unsigned i = 0; i < s_map.mansion.size(); ++i) { const Piece& p = s_map.mansion[i]; lo.x = Mth::Min(lo.x, p.lo.x); lo.z = Mth::Min(lo.z, p.lo.z); hi.x = Mth::Max(hi.x, p.hi.x); hi.z = Mth::Max(hi.z, p.hi.z); }
	const P by(s.x - (lo.x + hi.x) / 2, 0, s.z - (lo.z + hi.z) / 2);
	for (unsigned i = 0; i < s_map.mansion.size(); ++i) { Piece& p = s_map.mansion[i]; p.at = p.at + by; p.lo = p.lo + by; p.hi = p.hi + by; }
	const Clip c = { lo.x + by.x - 2, lo.z + by.z - 2, hi.x + by.x + 2, hi.z + by.z + 2 };
	s.area = c;
	LOGI("Mansion of %d pieces, %dx%d, floor at %d\n", (int)s_map.mansion.size(), hi.x - lo.x, hi.z - lo.z, y);
}

bool place(Level* level, RandomLevelSource* land, int xt, int zt) {
	lookForSites(level);
	const Clip clip = { xt * 16 + 8, zt * 16 + 8, xt * 16 + 23, zt * 16 + 23 };
	for (unsigned i = 0; i < s_map.sites.size(); ++i) {
		Site& s = s_map.sites[i];
		if (clip.x1 < s.area.x0 || clip.x0 > s.area.x1 || clip.z1 < s.area.z0 || clip.z0 > s.area.z1) continue;
		if (s.kind == 0) { monument(level, s.x - 29, s.z - 29, (unsigned)(level->getSeed() + s.x * 31 + s.z), clip); return true; }
		if (!s_map.planned) { planMansion(level, land, s); if (clip.x1 < s.area.x0 || clip.x0 > s.area.x1 || clip.z1 < s.area.z0 || clip.z0 > s.area.z1) continue; }
		if (!library.ready()) return false;
		int lowest = 999;
		for (unsigned k = 0; k < s_map.mansion.size(); ++k) lowest = Mth::Min(lowest, s_map.mansion[k].lo.y);
		// trees that grew here from next door
		for (unsigned k = 0; k < s_map.mansion.size(); ++k) build(level, s_map.mansion[k], clip, MANSION);
		// cobblestone down to the ground
		for (int x = clip.x0; x <= clip.x1; ++x) for (int z = clip.z0; z <= clip.z1; ++z) {
			if (level->getTile(x, lowest, z) == 0) continue;
			bool under = false;
			for (unsigned k = 0; k < s_map.mansion.size() && !under; ++k) { const Piece& p = s_map.mansion[k]; under = p.lo.y == lowest && x >= p.lo.x && x <= p.hi.x && z >= p.lo.z && z <= p.hi.z; }
			if (!under) continue;
			for (int y = lowest - 1; y > 1; --y) { const Material* m = level->getMaterial(x, y, z); if (level->getTile(x, y, z) && !m->isLiquid() && m->blocksMotion() && level->getTile(x, y, z) != 162 && level->getTile(x, y, z) != 161 && level->getTile(x, y, z) != 18 && level->getTile(x, y, z) != 17) break; put(level, x, y, z, 4, 0); }
		}
		return true;
	}
	return false;
}

void guard(Level* level) {
	if (level->dimension->id != Dimension::NORMAL || level->difficulty == Difficulty::PEACEFUL) return;
	lookForSites(level);
	for (unsigned i = 0; i < s_map.sites.size(); ++i) {
		const Site& s = s_map.sites[i];
		if (s.kind) continue;
		bool near = false;
		for (unsigned k = 0; k < level->players.size() && !near; ++k) near = Mth::abs(level->players[k]->x - s.x) < 90 && Mth::abs(level->players[k]->z - s.z) < 90;
		if (!near || level->random.nextInt(4) || level->countInstanceOfType(MobTypes::Guardian) >= 14) continue;
		const int x = s.x - 29 + level->random.nextInt(58), y = 39 + level->random.nextInt(23), z = s.z - 29 + level->random.nextInt(58);
		if (!level->hasChunk(x >> 4, z >> 4) || level->getNearestPlayer(x + 0.5f, (float)y, z + 0.5f, 24)) continue;
		for (int n = 2 + level->random.nextInt(3); n > 0; --n) {
			const int mx = x + level->random.nextInt(4) - 2, mz = z + level->random.nextInt(4) - 2;
			if (!level->hasChunk(mx >> 4, mz >> 4) || level->getMaterial(mx, y, mz) != Material::water || level->getMaterial(mx, y + 1, mz) != Material::water) continue;
			Mob* m = MobFactory::CreateMob(MobTypes::Guardian, level);
			if (!m) return;
			m->moveTo(mx + 0.5f, (float)y, mz + 0.5f, level->random.nextFloat() * 360, 0);
			level->addEntity(m);
		}
	}
}

}
