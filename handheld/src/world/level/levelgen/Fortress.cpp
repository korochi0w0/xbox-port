#include "BigStructures.h"
#include "NetherLevelSource.h"
#include "../Level.h"
#include "../chunk/LevelChunk.h"
#include "../dimension/OtherDimensions.h"
#include "../tile/Tile.h"
#include "../tile/JavaTiles.h"
#include "../tile/entity/ChestTileEntity.h"
#include "../tile/entity/JavaTileEntity.h"
#include "../../entity/MobFactory.h"
#include "../../entity/JavaMobs.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"
#include "../../../util/Mth.h"
#include <cstring>

/**
 * Nether fortresses, after Java 1.12.2's StructureNetherBridgePieces: the same fifteen pieces, put
 * together by the same weights. Bridges on piers lead from the first crossing to a castle of
 * corridors, a wart garden and platforms with a blaze spawner. The whole plan comes from the seed,
 * and each chunk sets down its own part.
 */
namespace BigStructures {

namespace {
enum Kind { STRAIGHT, CROSSING_3, CROSSING, STAIRS, THRONE, ENTRANCE, // bridges
	HALL, HALL_CROSSING, TURN_RIGHT, TURN_LEFT, HALL_STAIRS, BALCONY, GARDEN, // the castle
	END_PIECE, START, NONE };
enum Way { N, S, W, E };
struct Box3 {
	int x0, y0, z0, x1, y1, z1;
	bool hits(const Box3& b) const { return x1 >= b.x0 && x0 <= b.x1 && z1 >= b.z0 && z0 <= b.z1 && y1 >= b.y0 && y0 <= b.y1; }
};
struct Part { Kind kind; Way way; Box3 box; int depth; int seed; bool chest; };
typedef std::vector<Part> Parts;

struct Shape { signed char ox, oy, oz, w, h, l; };
const Shape SHAPES[] = {
	{ -1, -3, 0, 5, 10, 19 }, { -8, -3, 0, 19, 10, 19 }, { -2, 0, 0, 7, 9, 7 }, { -2, 0, 0, 7, 11, 7 }, { -2, 0, 0, 7, 8, 9 }, { -5, -3, 0, 13, 14, 13 },
	{ -1, 0, 0, 5, 7, 5 }, { -1, 0, 0, 5, 7, 5 }, { -1, 0, 0, 5, 7, 5 }, { -1, 0, 0, 5, 7, 5 }, { -1, -7, 0, 5, 14, 10 }, { -3, 0, 0, 9, 7, 9 }, { -5, -3, 0, 13, 14, 13 },
	{ -1, -3, 0, 5, 10, 8 } };

Box3 lay(int x, int y, int z, const Shape& s, Way way) {
	Box3 b;
	b.y0 = y + s.oy; b.y1 = b.y0 + s.h - 1;
	switch (way) {
	case N: b.x0 = x + s.ox; b.x1 = b.x0 + s.w - 1; b.z0 = z - s.l + 1 + s.oz; b.z1 = z + s.oz; break;
	case S: b.x0 = x + s.ox; b.x1 = b.x0 + s.w - 1; b.z0 = z + s.oz; b.z1 = b.z0 + s.l - 1; break;
	case W: b.x0 = x - s.l + 1 + s.oz; b.x1 = x + s.oz; b.z0 = z + s.ox; b.z1 = b.z0 + s.w - 1; break;
	default: b.x0 = x + s.oz; b.x1 = b.x0 + s.l - 1; b.z0 = z + s.ox; b.z1 = b.z0 + s.w - 1; break;
	}
	return b;
}

class Plan {
public:
	Plan(Random& random, int x, int z): random(random), cx(x), cz(z) {
		static const struct { Kind kind; int weight, most; bool inRow; } ALL[] = {
			{ STRAIGHT, 30, 0, true }, { CROSSING_3, 10, 4, false }, { CROSSING, 10, 4, false }, { STAIRS, 10, 3, false }, { THRONE, 5, 2, false }, { ENTRANCE, 5, 1, false },
			{ HALL, 25, 0, true }, { HALL_CROSSING, 15, 5, false }, { TURN_RIGHT, 5, 10, false }, { TURN_LEFT, 5, 10, false }, { HALL_STAIRS, 10, 3, true }, { BALCONY, 7, 2, false }, { GARDEN, 5, 2, false } };
		for (int i = 0; i < 13; ++i) { Choice c = { ALL[i].kind, ALL[i].weight, ALL[i].most, 0, ALL[i].inRow }; (i < 6 ? bridges : castle).push_back(c); }
		last[0] = last[1] = NONE;
		Part start = { START, (Way)random.nextInt(4), { x - 9, START_Y, z - 9, x + 9, START_Y + 9, z + 9 }, 0, 0, false };
		parts.push_back(start);
		std::vector<int> open;
		grow(0, open);
		while (!open.empty()) { // any open end next, not the newest: it spreads instead of winding
			const int at = random.nextInt(open.size()), i = open[at];
			open.erase(open.begin() + at);
			grow(i, open);
		}
		// The Nether has two storeys of caverns, around 45 and 90, and mostly rock between them. Java's
		// height of 48 to 70 lands in that rock as often as not; this keeps the bridges over the lava sea
		const int by = 43 + random.nextInt(4) - START_Y;
		for (unsigned i = 0; i < parts.size(); ++i) { parts[i].box.y0 += by; parts[i].box.y1 += by; }
	}
	int count(Kind k) const { int n = 0; for (unsigned i = 0; i < parts.size(); ++i) n += parts[i].kind == k; return n; }
	Parts parts;
private:
	enum { START_Y = 64 };
	struct Choice { Kind kind; int weight, most, placed; bool inRow; };

	void ahead(const Part p, int a, int b, bool inside, std::vector<int>& open) {
		const Box3& q = p.box;
		if (p.way == N) next(p, q.x0 + a, q.y0 + b, q.z0 - 1, N, inside, open);
		else if (p.way == S) next(p, q.x0 + a, q.y0 + b, q.z1 + 1, S, inside, open);
		else if (p.way == W) next(p, q.x0 - 1, q.y0 + b, q.z0 + a, W, inside, open);
		else next(p, q.x1 + 1, q.y0 + b, q.z0 + a, E, inside, open);
	}
	void left(const Part p, int a, int b, bool inside, std::vector<int>& open) {
		const Box3& q = p.box;
		if (p.way == N || p.way == S) next(p, q.x0 - 1, q.y0 + a, q.z0 + b, W, inside, open);
		else next(p, q.x0 + b, q.y0 + a, q.z0 - 1, N, inside, open);
	}
	void right(const Part p, int a, int b, bool inside, std::vector<int>& open) {
		const Box3& q = p.box;
		if (p.way == N || p.way == S) next(p, q.x1 + 1, q.y0 + a, q.z0 + b, E, inside, open);
		else next(p, q.x0 + b, q.y0 + a, q.z1 + 1, S, inside, open);
	}

	void grow(int i, std::vector<int>& open) {
		const Part p = parts[i];
		switch (p.kind) {
		case START: case CROSSING_3: ahead(p, 8, 3, false, open); left(p, 3, 8, false, open); right(p, 3, 8, false, open); break;
		case STRAIGHT: ahead(p, 1, 3, false, open); break;
		case CROSSING: ahead(p, 2, 0, false, open); left(p, 0, 2, false, open); right(p, 0, 2, false, open); break;
		case STAIRS: right(p, 6, 2, false, open); break;
		case ENTRANCE: ahead(p, 5, 3, true, open); break;
		case GARDEN: ahead(p, 5, 3, true, open); ahead(p, 5, 11, true, open); break;
		case HALL: case HALL_STAIRS: ahead(p, 1, 0, true, open); break;
		case HALL_CROSSING: ahead(p, 1, 0, true, open); left(p, 0, 1, true, open); right(p, 0, 1, true, open); break;
		case TURN_RIGHT: right(p, 0, 1, true, open); break;
		case TURN_LEFT: left(p, 0, 1, true, open); break;
		case BALCONY: { const int at = p.way == W || p.way == N ? 5 : 1; left(p, 0, at, random.nextInt(8) > 0, open); right(p, 0, at, random.nextInt(8) > 0, open); break; }
		default: break;
		}
	}
	bool free(const Box3& b) const {
		if (b.y0 < START_Y - 8 || b.y1 > START_Y + 32 || b.x0 < 3 || b.z0 < 3 || b.x1 > LEVEL_WIDTH - 4 || b.z1 > LEVEL_DEPTH - 4) return false;
		for (unsigned i = 0; i < parts.size(); ++i) if (parts[i].box.hits(b)) return false;
		return true;
	}
	bool add(Kind k, int x, int y, int z, Way way, int depth, std::vector<int>& open) {
		const Box3 b = lay(x, y, z, SHAPES[k], way);
		if (!free(b)) return false;
		Part p = { k, way, b, depth, random.nextInt(), (k == TURN_LEFT || k == TURN_RIGHT) && random.nextInt(3) == 0 };
		parts.push_back(p);
		if (k != END_PIECE) open.push_back(parts.size() - 1);
		return true;
	}
	void next(const Part& from, int x, int y, int z, Way way, bool inside, std::vector<int>& open) {
		const int REACH = 84; // Java: 112
		if (Mth::abs((float)(x - cx)) > REACH || Mth::abs((float)(z - cz)) > REACH) { add(END_PIECE, x, y, z, way, from.depth, open); return; }
		std::vector<Choice>& from_ = inside ? castle : bridges;
		int total = 0; bool left_ = false;
		for (unsigned i = 0; i < from_.size(); ++i) { total += from_[i].weight; left_ = left_ || (from_[i].most > 0 && from_[i].placed < from_[i].most); }
		if (left_ && from.depth < 30) for (int tries = 0; tries < 5; ++tries) {
			int r = random.nextInt(total);
			for (unsigned i = 0; i < from_.size(); ++i) {
				Choice& c = from_[i];
				r -= c.weight;
				if (r >= 0) continue;
				if ((c.most && c.placed >= c.most) || (c.kind == last[inside] && !c.inRow)) break;
				if (add(c.kind, x, y, z, way, from.depth + 1, open)) {
					++c.placed; last[inside] = c.kind;
					if (c.most && c.placed >= c.most) from_.erase(from_.begin() + i);
					return;
				}
			}
		}
		add(END_PIECE, x, y, z, way, from.depth, open);
	}
	Random& random;
	int cx, cz;
	std::vector<Choice> bridges, castle;
	Kind last[2];
};

/// Sets blocks of one piece, in its own coordinates, where they fall into the chunk being made
class Mason {
public:
	Mason(Level* level, const Clip& clip, const Part& p): level(level), clip(clip), p(p), brick(Tile::netherBrick->id), fence(Tile::netherFence->id) {}
	int wx(int x, int z) const { return p.way == W ? p.box.x1 - z : p.way == E ? p.box.x0 + z : p.box.x0 + x; }
	int wz(int x, int z) const { return p.way == N ? p.box.z1 - z : p.way == S ? p.box.z0 + z : p.box.z0 + x; }
	bool in(int x, int z) const { return x >= clip.x0 && x <= clip.x1 && z >= clip.z0 && z <= clip.z1; }
	void put(int x, int y, int z, int id, int data = 0) {
		const int X = wx(x, z), Z = wz(x, z), Y = p.box.y0 + y;
		if (!in(X, Z) || Y < 1 || Y > 121) return;
		if (level->getTile(X, Y, Z) == id && (!data || level->getData(X, Y, Z) == data)) return;
		LevelChunk::quiet = true;
		level->setTileAndDataNoUpdate(X, Y, Z, id, data);
		LevelChunk::quiet = false;
	}
	void fill(int x0, int y0, int z0, int x1, int y1, int z1, int id) { for (int x = x0; x <= x1; ++x) for (int z = z0; z <= z1; ++z) if (in(wx(x, z), wz(x, z))) for (int y = y0; y <= y1; ++y) put(x, y, z, id); }
	void walls(int x0, int y0, int z0, int x1, int y1, int z1) { fill(x0, y0, z0, x1, y1, z1, brick); }
	void bars(int x0, int y0, int z0, int x1, int y1, int z1) { fill(x0, y0, z0, x1, y1, z1, fence); }
	void clear(int x0, int y0, int z0, int x1, int y1, int z1) { fill(x0, y0, z0, x1, y1, z1, 0); }
	/// A pier down through air and lava
	void pier(int x, int y, int z) {
		const int X = wx(x, z), Z = wz(x, z);
		if (!in(X, Z)) return;
		for (int Y = p.box.y0 + y; Y > 1; --Y) {
			const int t = level->getTile(X, Y, Z);
			if (t != 0 && t != Tile::lava->id && t != Tile::calmLava->id && t != 51) break;
			put(x, Y - p.box.y0, z, brick);
		}
	}
	void piers(int x0, int z0, int x1, int z1) { for (int x = x0; x <= x1; ++x) for (int z = z0; z <= z1; ++z) pier(x, -1, z); }
	/// Stairs that go up towards +z (on = true) or -z, or towards +x (side 1) or -x (side -1)
	void step(int x, int y, int z, bool on, int side = 0) {
		static const int OPPOSITE[4] = { S, N, E, W }, DATA[4] = { 3, 2, 1, 0 }; // up to the north, south, west, east
		int way = on ? p.way : OPPOSITE[p.way];
		if (side) { const bool ns = p.way == N || p.way == S; way = ns ? (side > 0 ? E : W) : (side > 0 ? S : N); }
		put(x, y, z, 114, DATA[way]);
	}
	Level* level; const Clip& clip; const Part& p;
	const int brick, fence;
};

void loot(Level* level, int x, int y, int z, int seed) {
	Random r(seed);
	level->setTileAndDataNoUpdate(x, y, z, Tile::chest->id, 0);
	ChestTileEntity* c = (ChestTileEntity*)level->getTileEntity(x, y, z);
	if (!c) return;
	// Java's loot table: item, least, most, weight
	static const short TABLE[13][4] = { { 264, 1, 3, 5 }, { 265, 1, 5, 5 }, { 266, 1, 3, 15 }, { 283, 1, 1, 5 }, { 315, 1, 1, 5 }, { 259, 1, 1, 5 }, { 372, 3, 7, 5 },
		{ 329, 1, 1, 10 }, { 418, 1, 1, 8 }, { 417, 1, 1, 5 }, { 419, 1, 1, 3 }, { 49, 2, 4, 2 }, { 371, 2, 6, 6 } };
	int total = 0;
	for (int i = 0; i < 13; ++i) total += TABLE[i][3];
	for (int n = 2 + r.nextInt(3); n > 0; --n) {
		int w = r.nextInt(total), i = 0;
		while ((w -= TABLE[i][3]) >= 0) ++i;
		if (!Item::items[TABLE[i][0]]) continue;
		ItemInstance it(TABLE[i][0], TABLE[i][1] + r.nextInt(TABLE[i][2] - TABLE[i][1] + 1), 0);
		c->setItem(r.nextInt(27), &it);
	}
}

void build(Level* level, const Part& p, const Clip& clip) {
	Mason m(level, clip, p);
	const int fence = m.fence, brick = m.brick;
	switch (p.kind) {
	case STRAIGHT:
		m.walls(0, 3, 0, 4, 4, 18); m.clear(1, 5, 0, 3, 7, 18);
		m.walls(0, 5, 0, 0, 5, 18); m.walls(4, 5, 0, 4, 5, 18);
		m.walls(0, 2, 0, 4, 2, 5); m.walls(0, 2, 13, 4, 2, 18); m.walls(0, 0, 0, 4, 1, 3); m.walls(0, 0, 15, 4, 1, 18);
		m.piers(0, 0, 4, 2); m.piers(0, 16, 4, 18);
		for (int x = 0; x <= 4; x += 4) { m.bars(x, 1, 1, x, 4, 1); m.bars(x, 3, 4, x, 4, 4); m.bars(x, 3, 14, x, 4, 14); m.bars(x, 1, 17, x, 4, 17); }
		break;
	case START: case CROSSING_3:
		m.walls(7, 3, 0, 11, 4, 18); m.walls(0, 3, 7, 18, 4, 11); m.clear(8, 5, 0, 10, 7, 18); m.clear(0, 5, 8, 18, 7, 10);
		m.walls(7, 5, 0, 7, 5, 7); m.walls(7, 5, 11, 7, 5, 18); m.walls(11, 5, 0, 11, 5, 7); m.walls(11, 5, 11, 11, 5, 18);
		m.walls(0, 5, 7, 7, 5, 7); m.walls(11, 5, 7, 18, 5, 7); m.walls(0, 5, 11, 7, 5, 11); m.walls(11, 5, 11, 18, 5, 11);
		m.walls(7, 2, 0, 11, 2, 5); m.walls(7, 2, 13, 11, 2, 18); m.walls(7, 0, 0, 11, 1, 3); m.walls(7, 0, 15, 11, 1, 18);
		m.piers(7, 0, 11, 2); m.piers(7, 16, 11, 18);
		m.walls(0, 2, 7, 5, 2, 11); m.walls(13, 2, 7, 18, 2, 11); m.walls(0, 0, 7, 3, 1, 11); m.walls(15, 0, 7, 18, 1, 11);
		m.piers(0, 7, 2, 11); m.piers(16, 7, 18, 11);
		break;
	case END_PIECE: {
		Random r(p.seed);
		for (int x = 0; x <= 4; ++x) for (int y = 3; y <= 4; ++y) m.walls(x, y, 0, x, y, r.nextInt(8));
		m.walls(0, 5, 0, 0, 5, r.nextInt(8)); m.walls(4, 5, 0, 4, 5, r.nextInt(8));
		for (int x = 0; x <= 4; ++x) m.walls(x, 2, 0, x, 2, r.nextInt(5));
		for (int x = 0; x <= 4; ++x) for (int y = 0; y <= 1; ++y) m.walls(x, y, 0, x, y, r.nextInt(3));
		break; }
	case CROSSING:
		m.walls(0, 0, 0, 6, 1, 6); m.clear(0, 2, 0, 6, 7, 6);
		m.walls(0, 2, 0, 1, 6, 0); m.walls(0, 2, 6, 1, 6, 6); m.walls(5, 2, 0, 6, 6, 0); m.walls(5, 2, 6, 6, 6, 6);
		m.walls(0, 2, 0, 0, 6, 1); m.walls(0, 2, 5, 0, 6, 6); m.walls(6, 2, 0, 6, 6, 1); m.walls(6, 2, 5, 6, 6, 6);
		m.walls(2, 6, 0, 4, 6, 0); m.bars(2, 5, 0, 4, 5, 0); m.walls(2, 6, 6, 4, 6, 6); m.bars(2, 5, 6, 4, 5, 6);
		m.walls(0, 6, 2, 0, 6, 4); m.bars(0, 5, 2, 0, 5, 4); m.walls(6, 6, 2, 6, 6, 4); m.bars(6, 5, 2, 6, 5, 4);
		m.piers(0, 0, 6, 6);
		break;
	case STAIRS:
		m.walls(0, 0, 0, 6, 1, 6); m.clear(0, 2, 0, 6, 10, 6);
		m.walls(0, 2, 0, 1, 8, 0); m.walls(5, 2, 0, 6, 8, 0); m.walls(0, 2, 1, 0, 8, 6); m.walls(6, 2, 1, 6, 8, 6); m.walls(1, 2, 6, 5, 8, 6);
		m.bars(0, 3, 2, 0, 5, 4); m.bars(6, 3, 2, 6, 5, 2); m.bars(6, 3, 4, 6, 5, 4);
		m.put(5, 2, 5, brick); m.walls(4, 2, 5, 4, 3, 5); m.walls(3, 2, 5, 3, 4, 5); m.walls(2, 2, 5, 2, 5, 5); m.walls(1, 2, 5, 1, 6, 5);
		m.walls(1, 7, 1, 5, 7, 4); m.clear(6, 8, 2, 6, 8, 4);
		m.walls(2, 6, 0, 4, 8, 0); m.bars(2, 5, 0, 4, 5, 0);
		m.piers(0, 0, 6, 6);
		break;
	case THRONE:
		m.clear(0, 2, 0, 6, 7, 7);
		m.walls(1, 0, 0, 5, 1, 7); m.walls(1, 2, 1, 5, 2, 7); m.walls(1, 3, 2, 5, 3, 7); m.walls(1, 4, 3, 5, 4, 7);
		m.walls(1, 2, 0, 1, 4, 2); m.walls(5, 2, 0, 5, 4, 2); m.walls(1, 5, 2, 1, 5, 3); m.walls(5, 5, 2, 5, 5, 3);
		m.walls(0, 5, 3, 0, 5, 8); m.walls(6, 5, 3, 6, 5, 8); m.walls(1, 5, 8, 5, 5, 8);
		m.put(1, 6, 3, fence); m.put(5, 6, 3, fence); m.bars(0, 6, 3, 0, 6, 8); m.bars(6, 6, 3, 6, 6, 8); m.bars(1, 6, 8, 5, 7, 8); m.bars(2, 8, 8, 4, 8, 8);
		if (m.in(m.wx(3, 5), m.wz(3, 5))) {
			m.put(3, 5, 5, JavaId::SPAWNER);
			if (JavaTileEntity* e = (JavaTileEntity*)level->getTileEntity(m.wx(3, 5), p.box.y0 + 5, m.wz(3, 5))) e->v[0] = MobTypes::Blaze;
		}
		m.piers(0, 0, 6, 6);
		break;
	case ENTRANCE: case GARDEN:
		m.walls(0, 3, 0, 12, 4, 12); m.clear(0, 5, 0, 12, 13, 12);
		m.walls(0, 5, 0, 1, 12, 12); m.walls(11, 5, 0, 12, 12, 12);
		m.walls(2, 5, 11, 4, 12, 12); m.walls(8, 5, 11, 10, 12, 12); m.walls(5, 9, 11, 7, 12, 12);
		m.walls(2, 5, 0, 4, 12, 1); m.walls(8, 5, 0, 10, 12, 1); m.walls(5, 9, 0, 7, 12, 1); m.walls(2, 11, 2, 10, 12, 10);
		if (p.kind == ENTRANCE) m.bars(5, 8, 0, 7, 8, 0);
		for (int i = 1; i <= 11; i += 2) {
			m.bars(i, 10, 0, i, 11, 0); m.bars(i, 10, 12, i, 11, 12); m.bars(0, 10, i, 0, 11, i); m.bars(12, 10, i, 12, 11, i);
			m.put(i, 13, 0, brick); m.put(i, 13, 12, brick); m.put(0, 13, i, brick); m.put(12, 13, i, brick);
			if (i < 11) { m.put(i + 1, 13, 0, fence); m.put(i + 1, 13, 12, fence); m.put(0, 13, i + 1, fence); m.put(12, 13, i + 1, fence); }
		}
		m.put(0, 13, 0, fence); m.put(0, 13, 12, fence); m.put(12, 13, 12, fence); m.put(12, 13, 0, fence);
		for (int k = 3; k <= 9; k += 2) { m.bars(1, 7, k, 1, 8, k); m.bars(11, 7, k, 11, 8, k); }
		if (p.kind == GARDEN) {
			for (int i = 0; i <= 6; ++i) {
				const int j = i + 4;
				for (int k = 5; k <= 7; ++k) m.step(k, 5 + i, j, true);
				if (j >= 5 && j <= 8) m.walls(5, 5, j, 7, i + 4, j); else if (j >= 9 && j <= 10) m.walls(5, 8, j, 7, i + 4, j);
				if (i >= 1) m.clear(5, 6 + i, j, 7, 9 + i, j);
			}
			for (int k = 5; k <= 7; ++k) m.step(k, 12, 11, true);
			m.bars(5, 6, 7, 5, 7, 7); m.bars(7, 6, 7, 7, 7, 7); m.clear(5, 13, 12, 7, 13, 12);
			m.walls(2, 5, 2, 3, 5, 3); m.walls(2, 5, 9, 3, 5, 10); m.walls(2, 5, 4, 2, 5, 8); m.walls(9, 5, 2, 10, 5, 3); m.walls(9, 5, 9, 10, 5, 10); m.walls(10, 5, 4, 10, 5, 8);
			for (int z = 2; z <= 3; ++z) { m.step(4, 5, z, false, -1); m.step(4, 5, z + 7, false, -1); m.step(8, 5, z, false, 1); m.step(8, 5, z + 7, false, 1); }
			m.fill(3, 4, 4, 4, 4, 8, Tile::hellSand->id); m.fill(8, 4, 4, 9, 4, 8, Tile::hellSand->id);
			Random r(p.seed);
			for (int z = 4; z <= 8; ++z) for (int x = 0; x < 4; ++x) { const int age = r.nextInt(4); m.put(x < 2 ? 3 + x : 6 + x, 5, z, 115, age); }
		}
		m.walls(4, 2, 0, 8, 2, 12); m.walls(0, 2, 4, 12, 2, 8);
		m.walls(4, 0, 0, 8, 1, 3); m.walls(4, 0, 9, 8, 1, 12); m.walls(0, 0, 4, 3, 1, 8); m.walls(9, 0, 4, 12, 1, 8);
		m.piers(4, 0, 8, 2); m.piers(4, 10, 8, 12); m.piers(0, 4, 2, 8); m.piers(10, 4, 12, 8);
		if (p.kind == ENTRANCE) { m.walls(5, 5, 5, 7, 5, 7); m.clear(6, 1, 6, 6, 4, 6); m.put(6, 0, 6, brick); m.put(6, 5, 6, Tile::lava->id); }
		break;
	case HALL:
		m.walls(0, 0, 0, 4, 1, 4); m.clear(0, 2, 0, 4, 5, 4); m.walls(0, 2, 0, 0, 5, 4); m.walls(4, 2, 0, 4, 5, 4);
		m.bars(0, 3, 1, 0, 4, 1); m.bars(0, 3, 3, 0, 4, 3); m.bars(4, 3, 1, 4, 4, 1); m.bars(4, 3, 3, 4, 4, 3);
		m.walls(0, 6, 0, 4, 6, 4); m.piers(0, 0, 4, 4);
		break;
	case HALL_CROSSING:
		m.walls(0, 0, 0, 4, 1, 4); m.clear(0, 2, 0, 4, 5, 4);
		m.walls(0, 2, 0, 0, 5, 0); m.walls(4, 2, 0, 4, 5, 0); m.walls(0, 2, 4, 0, 5, 4); m.walls(4, 2, 4, 4, 5, 4);
		m.walls(0, 6, 0, 4, 6, 4); m.piers(0, 0, 4, 4);
		break;
	case TURN_LEFT: case TURN_RIGHT: {
		// local +x is east or south whatever way it faces, and the turns go by that, as in the plan
		const bool low = p.kind == TURN_LEFT; // it opens towards x = 0
		m.walls(0, 0, 0, 4, 1, 4); m.clear(0, 2, 0, 4, 5, 4);
		const int shut = low ? 4 : 0, open = 4 - shut;
		m.walls(shut, 2, 0, shut, 5, 4); m.bars(shut, 3, 1, shut, 4, 1); m.bars(shut, 3, 3, shut, 4, 3);
		m.walls(open, 2, 0, open, 5, 0); m.walls(0, 2, 4, 4, 5, 4); m.bars(1, 3, 4, 1, 4, 4); m.bars(3, 3, 4, 3, 4, 4);
		if (p.chest) { const int cx = low ? 3 : 1; if (m.in(m.wx(cx, 3), m.wz(cx, 3))) loot(level, m.wx(cx, 3), p.box.y0 + 2, m.wz(cx, 3), p.seed); }
		m.walls(0, 6, 0, 4, 6, 4); m.piers(0, 0, 4, 4);
		break; }
	case HALL_STAIRS:
		for (int i = 0; i <= 9; ++i) {
			const int j = Mth::Max(1, 7 - i), k = Mth::Min(Mth::Max(j + 5, 14 - i), 13);
			m.walls(0, 0, i, 4, j, i); m.clear(1, j + 1, i, 3, k - 1, i);
			if (i <= 6) for (int x = 1; x <= 3; ++x) m.step(x, j + 1, i, false);
			m.walls(0, k, i, 4, k, i); m.walls(0, j + 1, i, 0, k - 1, i); m.walls(4, j + 1, i, 4, k - 1, i);
			if (!(i & 1)) { m.bars(0, j + 2, i, 0, j + 3, i); m.bars(4, j + 2, i, 4, j + 3, i); }
			for (int x = 0; x <= 4; ++x) m.pier(x, -1, i);
		}
		break;
	case BALCONY:
		m.walls(0, 0, 0, 8, 1, 8); m.clear(0, 2, 0, 8, 5, 8); m.walls(0, 6, 0, 8, 6, 5);
		m.walls(0, 2, 0, 2, 5, 0); m.walls(6, 2, 0, 8, 5, 0); m.bars(1, 3, 0, 1, 4, 0); m.bars(7, 3, 0, 7, 4, 0);
		m.walls(0, 2, 4, 8, 2, 8); m.clear(1, 1, 4, 2, 2, 4); m.clear(6, 1, 4, 7, 2, 4);
		m.bars(0, 3, 8, 8, 3, 8); m.bars(0, 3, 6, 0, 3, 7); m.bars(8, 3, 6, 8, 3, 7);
		m.walls(0, 3, 4, 0, 5, 5); m.walls(8, 3, 4, 8, 5, 5); m.walls(1, 3, 5, 2, 5, 5); m.walls(6, 3, 5, 7, 5, 5);
		m.bars(1, 4, 5, 1, 5, 5); m.bars(7, 4, 5, 7, 5, 5);
		m.piers(0, 0, 8, 5);
		break;
	default: break;
	}
}

struct Fort { int x, z; Clip area; Parts parts; };
struct { long seed; int width; std::vector<Fort> forts; } s_forts = { 0, 0 };

/// Java puts them anywhere, and most of one can be inside solid rock. These go where the caverns are widest
void planForts(Level* level, NetherLevelSource* land) {
	if (s_forts.width == LEVEL_WIDTH && s_forts.seed == level->getSeed()) return;
	if (!land) return;
	s_forts.width = LEVEL_WIDTH; s_forts.seed = level->getSeed();
	s_forts.forts.clear();
	Random r(level->getSeed() ^ 0x46F7);
	const int n = (LEVEL_WIDTH / 16 + 1) / 2, edge = 3; // every second chunk is looked at; the middle of a fortress stays 6 chunks from the edge
	std::vector<float> open(n * n);
	for (int i = 0; i < n; ++i) for (int k = 0; k < n; ++k) open[i * n + k] = land->openness(i * 2, k * 2);
	for (int which = 0; which < 3; ++which) {
		float best = -1; int x = 0, z = 0;
		for (int i = edge; i < n - edge; ++i) for (int k = edge; k < n - edge; ++k) {
			const int cx = i * 32 + 8, cz = k * 32 + 8;
			bool room = true;
			for (unsigned q = 0; q < s_forts.forts.size() && room; ++q) room = Mth::abs((float)(s_forts.forts[q].x - cx)) + Mth::abs((float)(s_forts.forts[q].z - cz)) > 170;
			if (!room) continue;
			float sum = 0, of = 0;
			for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) { const float w = a * a + b * b < 3 ? 2.0f : 1.0f; sum += open[(i + a) * n + k + b] * w; of += w; }
			if (sum / of > best) { best = sum / of; x = cx; z = cz; }
		}
		if (best < 0) break;
		const long seed = r.nextInt();
		LOGI("open: %d%%\n", (int)(best * 100));
		s_forts.forts.push_back(Fort());
		Fort& f = s_forts.forts.back();
		f.x = x; f.z = z;
		// Java takes what comes. Here every one has blazes and wart, as there are only three
		for (int i = 0; i < 60; ++i) {
			Random own(seed + i * 7919);
			Plan plan(own, x, z);
			const bool whole = plan.count(THRONE) && plan.count(GARDEN) && plan.parts.size() > 40;
			if (whole || plan.parts.size() > f.parts.size()) f.parts.swap(plan.parts);
			if (whole) break;
		}
		f.area.x0 = f.area.z0 = 9999; f.area.x1 = f.area.z1 = 0;
		for (unsigned i = 0; i < f.parts.size(); ++i) {
			const Box3& b = f.parts[i].box;
			f.area.x0 = Mth::Min(f.area.x0, b.x0); f.area.z0 = Mth::Min(f.area.z0, b.z0); f.area.x1 = Mth::Max(f.area.x1, b.x1); f.area.z1 = Mth::Max(f.area.z1, b.z1);
		}
		for (unsigned i = 0; i < f.parts.size(); ++i) if (f.parts[i].kind >= STAIRS && f.parts[i].kind != HALL && f.parts[i].kind < END_PIECE) LOGI("part %d way %d at %d %d %d\n", f.parts[i].kind, f.parts[i].way, (f.parts[i].box.x0 + f.parts[i].box.x1) / 2, f.parts[i].box.y0, (f.parts[i].box.z0 + f.parts[i].box.z1) / 2);
		LOGI("Nether fortress at %d %d: %d pieces\n", x, z, (int)f.parts.size());
	}
}
} // namespace

void fortress(Level* level, NetherLevelSource* land, int xt, int zt) {
	planForts(level, land);
	const Clip clip = { xt * 16 + 8, zt * 16 + 8, xt * 16 + 23, zt * 16 + 23 };
	for (unsigned i = 0; i < s_forts.forts.size(); ++i) {
		const Fort& f = s_forts.forts[i];
		if (clip.x1 < f.area.x0 || clip.x0 > f.area.x1 || clip.z1 < f.area.z0 || clip.z0 > f.area.z1) continue;
		for (unsigned k = 0; k < f.parts.size(); ++k) {
			const Box3& b = f.parts[k].box;
			if (clip.x1 >= b.x0 && clip.x0 <= b.x1 && clip.z1 >= b.z0 && clip.z0 <= b.z1) build(level, f.parts[k], clip);
		}
	}
}

bool findFortress(Level* level, int n, int& x, int& z) {
	planForts(level, NULL);
	if (n >= (int)s_forts.forts.size()) return false;
	x = s_forts.forts[n].x; z = s_forts.forts[n].z;
	return true;
}
}
