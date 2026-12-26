#include "BiomeSource.h"
#include "../levelgen/BigStructures.h"
#include "Biome.h"
#include "../Level.h"
#include "../LevelConstants.h"
#include "../../../util/Random.h"
#include "../../../util/Mth.h"

//
// Layers. A grid covers the world and a margin; margins shrink and are kept wide enough.
//
struct Grid {
	int w, off; // side, and the cell index of world position 0
	std::vector<unsigned char> v;
	Grid(int w, int off): w(w), off(off), v(w * w) {}
	unsigned char& at(int x, int z) { return v[Mth::clamp(x, 0, w - 1) + Mth::clamp(z, 0, w - 1) * w]; }
};

static Grid zoom(Grid& in, Random& r) {
	Grid out((in.w - 1) * 2, in.off * 2);
	for (int z = 0; z < in.w - 1; ++z)
		for (int x = 0; x < in.w - 1; ++x) {
			const int a = in.at(x, z), b = in.at(x + 1, z), c = in.at(x, z + 1), d = in.at(x + 1, z + 1);
			out.at(x * 2, z * 2) = a;
			out.at(x * 2 + 1, z * 2) = r.nextInt(2) ? a : b;
			out.at(x * 2, z * 2 + 1) = r.nextInt(2) ? a : c;
			int m; // the majority, else any
			if (b == c && c == d) m = b;
			else if (a == b && a == c) m = a;
			else if (a == b && a == d) m = a;
			else if (a == c && a == d) m = a;
			else if (a == b && c != d) m = a;
			else if (a == c && b != d) m = a;
			else if (a == d && b != c) m = a;
			else if (b == c && a != d) m = b;
			else if (b == d && a != c) m = b;
			else if (c == d && a != b) m = c;
			else { const int pick[4] = { a, b, c, d }; m = pick[r.nextInt(4)]; }
			out.at(x * 2 + 1, z * 2 + 1) = m;
		}
	return out;
}

static Grid smooth(Grid& in, Random& r) {
	Grid out(in.w, in.off);
	for (int z = 0; z < in.w; ++z)
		for (int x = 0; x < in.w; ++x) {
			const int w = in.at(x - 1, z), e = in.at(x + 1, z), n = in.at(x, z - 1), s = in.at(x, z + 1);
			int v = in.at(x, z);
			if (w == e && n == s) v = r.nextInt(2) ? w : n;
			else { if (w == e) v = w; if (n == s) v = n; }
			out.at(x, z) = v;
		}
	return out;
}

static bool sea(int b) { return b == Biome::OCEAN || b == Biome::DEEP_OCEAN || b == Biome::FROZEN_OCEAN; }
static bool mesa(int b) { return b == Biome::MESA || b == Biome::MESA_PLATEAU || b == Biome::MESA_PLATEAU_F; }
static bool jungle(int b) { return b >= Biome::JUNGLE && b <= Biome::JUNGLE_EDGE; }
static bool snowy(int b) { return b == Biome::ICE_PLAINS || b == Biome::ICE_MOUNTAINS || b == Biome::COLD_TAIGA || b == Biome::COLD_TAIGA_HILLS || b == Biome::FROZEN_OCEAN; }

/// Calls f(biome, touches) for each cell; touches(b) tells whether b is next to it
template <class F> static Grid neighbours(Grid& in, F f) {
	Grid out(in.w, in.off);
	for (int z = 0; z < in.w; ++z)
		for (int x = 0; x < in.w; ++x) {
			const int n[4] = { in.at(x - 1, z), in.at(x + 1, z), in.at(x, z - 1), in.at(x, z + 1) };
			out.at(x, z) = f(in.at(x, z), n);
		}
	return out;
}
static bool any(const int* n, int b) { return n[0] == b || n[1] == b || n[2] == b || n[3] == b; }
static int same(const int* n, int b) { return (n[0] == b) + (n[1] == b) + (n[2] == b) + (n[3] == b); }

/// A shuffled pack, so that nothing is left out for long
struct Deck {
	std::vector<unsigned char> all, left;
	Deck& put(int b, int n) { all.insert(all.end(), n, b); return *this; }
	int deal(Random& r) {
		if (left.empty()) left = all;
		const int i = r.nextInt(left.size()), b = left[i];
		left.erase(left.begin() + i);
		return b;
	}
};

void BiomeSource::build() {
	Random r(seed * 31 + 0x5EED);
	const int cells = ((LEVEL_WIDTH + 127) / 128 + (1 << scale) - 1) >> scale;

	// 128 blocks a cell. The climate runs from hot on one side to frozen on the other.
	Grid g(cells + 4, 2);
	const float turn = r.nextFloat() * Mth::TWO_PI, dx = Mth::cos(turn), dz = Mth::sin(turn);
	std::vector<float> warmth(g.w * g.w), order;
	for (int z = 0; z < g.w; ++z)
		for (int x = 0; x < g.w; ++x) {
			const float t = (x - g.w * 0.5f + 0.5f) * dx + (z - g.w * 0.5f + 0.5f) * dz + (r.nextFloat() - 0.5f) * 1.5f;
			warmth[x + z * g.w] = t;
			if (x >= 2 && z >= 2 && x < cells + 2 && z < cells + 2) order.push_back(t);
		}
	std::sort(order.begin(), order.end());
	const float hot = order[order.size() * 27 / 100], mild = order[order.size() * 57 / 100], cool = order[order.size() * 80 / 100];
	Deck decks[4];
	decks[0].put(Biome::DESERT, 3).put(Biome::SAVANNA, 2).put(Biome::MESA_PLATEAU_F, 1).put(Biome::MESA_PLATEAU, 1).put(Biome::PLAINS, 1);
	decks[1].put(Biome::JUNGLE, 2).put(Biome::FOREST, 1).put(Biome::ROOFED_FOREST, 1).put(Biome::PLAINS, 1).put(Biome::BIRCH_FOREST, 1).put(Biome::SWAMPLAND, 1).put(Biome::EXTREME_HILLS, 1);
	decks[2].put(Biome::TAIGA, 2).put(Biome::MEGA_TAIGA, 1).put(Biome::EXTREME_HILLS, 1).put(Biome::FOREST, 1).put(Biome::PLAINS, 1);
	decks[3].put(Biome::ICE_PLAINS, 3).put(Biome::COLD_TAIGA, 2);
	for (int z = 0; z < g.w; ++z)
		for (int x = 0; x < g.w; ++x) {
			const float t = warmth[x + z * g.w];
			g.at(x, z) = decks[t < hot ? 0 : t < mild ? 1 : t < cool ? 2 : 3].deal(r);
		}

	for (int i = 0; i < scale; ++i) g = zoom(g, r);

	// 64: an inland sea with a mushroom island in it, away from the middle
	g = zoom(g, r);
	{
		const float a = r.nextFloat() * Mth::TWO_PI, mid = LEVEL_WIDTH / 128.0f;
		const int x = g.off + (int)(mid + Mth::cos(a) * mid * 0.62f), z = g.off + (int)(mid + Mth::sin(a) * mid * 0.62f);
		for (int i = -1; i <= 2; ++i) for (int k = -1; k <= 2; ++k) g.at(x + i, z + k) = Biome::OCEAN;
		for (int i = 0; i < 4; ++i) g.at(x + (i & 1), z + (i >> 1)) = Biome::MUSHROOM_ISLAND;
	}

	// 32: what can't touch gets something in between; hills inside large areas; sea around the world
	g = zoom(g, r);
	g = neighbours(g, [&](int b, const int* n) -> int {
		if (b == Biome::DESERT && (any(n, Biome::ICE_PLAINS) || any(n, Biome::COLD_TAIGA))) return Biome::EXTREME_HILLS_PLUS;
		if (b == Biome::MEGA_TAIGA && same(n, b) < 4) return Biome::TAIGA;
		if (b == Biome::SWAMPLAND) {
			if (any(n, Biome::DESERT) || any(n, Biome::COLD_TAIGA) || any(n, Biome::ICE_PLAINS)) return Biome::PLAINS;
			if (any(n, Biome::JUNGLE)) return Biome::JUNGLE_EDGE;
		}
		return b;
	});
	g = neighbours(g, [&](int b, const int* n) -> int {
		if (r.nextInt(3) != 0 || same(n, b) < 3) return b;
		switch (b) {
		case Biome::DESERT: return Biome::DESERT_HILLS;
		case Biome::FOREST: return Biome::FOREST_HILLS;
		case Biome::BIRCH_FOREST: return Biome::BIRCH_HILLS;
		case Biome::ROOFED_FOREST: return Biome::PLAINS;
		case Biome::TAIGA: return Biome::TAIGA_HILLS;
		case Biome::MEGA_TAIGA: return Biome::MEGA_TAIGA_HILLS;
		case Biome::COLD_TAIGA: return Biome::COLD_TAIGA_HILLS;
		case Biome::PLAINS: return r.nextInt(3) == 0 ? Biome::FOREST_HILLS : Biome::FOREST;
		case Biome::ICE_PLAINS: return Biome::ICE_MOUNTAINS;
		case Biome::JUNGLE: return Biome::JUNGLE_HILLS;
		case Biome::OCEAN: return Biome::DEEP_OCEAN;
		case Biome::EXTREME_HILLS: return Biome::EXTREME_HILLS_PLUS;
		case Biome::SAVANNA: return Biome::SAVANNA_PLATEAU;
		case Biome::MESA_PLATEAU: case Biome::MESA_PLATEAU_F: return Biome::MESA;
		}
		return b;
	});
	const int across = LEVEL_WIDTH / 32;
	for (int z = 0; z < g.w; ++z)
		for (int x = 0; x < g.w; ++x) {
			const int px = x - g.off, pz = z - g.off, d = Mth::Min(Mth::Min(px, pz), Mth::Min(across - 1 - px, across - 1 - pz));
			if (d < 1 || (d == 1 && r.nextInt(2))) g.at(x, z) = d < -1 ? Biome::DEEP_OCEAN : snowy(g.at(x, z)) ? Biome::FROZEN_OCEAN : Biome::OCEAN;
		}

	// 16, 8: shores
	g = zoom(g, r);
	g = zoom(g, r);
	g = neighbours(g, [&](int b, const int* n) -> int {
		const bool wet = sea(n[0]) || sea(n[1]) || sea(n[2]) || sea(n[3]);
		if (b == Biome::MUSHROOM_ISLAND) return wet ? Biome::MUSHROOM_SHORE : b;
		if (jungle(b) && !wet) return jungle(n[0]) && jungle(n[1]) && jungle(n[2]) && jungle(n[3]) ? b : Biome::JUNGLE_EDGE;
		if (mesa(b)) {
			if (wet) return b;
			return mesa(n[0]) && mesa(n[1]) && mesa(n[2]) && mesa(n[3]) ? b : Biome::DESERT;
		}
		if (!wet || sea(b) || b == Biome::SWAMPLAND) return b;
		if (b == Biome::EXTREME_HILLS || b == Biome::EXTREME_HILLS_PLUS) return Biome::STONE_BEACH;
		return snowy(b) ? Biome::COLD_BEACH : Biome::BEACH;
	});
	g = zoom(g, r);
	g = smooth(g, r);

	// Rivers run along the borders between areas of a second, coarser map
	Grid rv((LEVEL_WIDTH + 127) / 128 + 4, 2);
	for (unsigned i = 0; i < rv.v.size(); ++i) rv.v[i] = 2 + r.nextInt(2);
	for (int i = 0; i < 5; ++i) rv = zoom(rv, r);
	rv = neighbours(rv, [](int b, const int* n) -> int { return same(n, b) < 4; });
	rv = smooth(rv, r);

	side = LEVEL_WIDTH / 4;
	map.resize(side * side);
	for (int z = 0; z < side; ++z)
		for (int x = 0; x < side; ++x) {
			int b = g.at(x + g.off, z + g.off);
			if (rv.at(x + rv.off, z + rv.off) && !sea(b)) {
				if (snowy(b)) b = Biome::FROZEN_RIVER;
				else if (b == Biome::MUSHROOM_ISLAND || b == Biome::MUSHROOM_SHORE) b = Biome::MUSHROOM_SHORE;
				else b = Biome::RIVER;
			}
			map[x + z * side] = b;
		}
}

BiomeSource::BiomeSource( Level* level )
:	level(level), side(0), seed(level->getSeed()), scale(level->getLevelData()->getBiomeScale())
{
	if (!level->rule(GameRule::SUPERFLAT) && level->dimension->id == 0 && CHUNK_CACHE_WIDTH > CHUNK_SLOTS) build();
}

int BiomeSource::variety(long seed, int scale, int* worth) {
	BiomeSource s(seed, scale);
	s.build();
	if (worth) *worth = BigStructures::worth(&s);
	bool seen[256] = { false };
	int n = 0;
	for (unsigned i = 0; i < s.map.size(); ++i) if (!seen[s.map[i]]) { seen[s.map[i]] = true; ++n; }
	return n;
}

int BiomeSource::getCoarse(int x, int z) {
	if (map.empty()) return Biome::PLAINS;
	return map[Mth::clamp(x, 0, side - 1) + Mth::clamp(z, 0, side - 1) * side];
}

/// The nearest cell, with the cells' centres moved about: takes the staircase out of the 4x4 map
int BiomeSource::blockBiome(int x, int z) {
	x -= 2; z -= 2;
	const int cx = x >> 2, cz = z >> 2;
	int best = 1 << 30, id = 0;
	for (int i = 0; i < 4; ++i) {
		const int kx = cx + (i & 1), kz = cz + (i >> 1);
		unsigned h = (unsigned)kx * 341873128u + (unsigned)kz * 132897987u + (unsigned)seed;
		h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
		// tenths of a block, jitter of up to 1.8 blocks either way
		const int ox = kx * 40 + (int)(h % 37) - 18 - x * 10, oz = kz * 40 + (int)((h >> 8) % 37) - 18 - z * 10;
		const int d = ox * ox + oz * oz;
		if (d < best) { best = d; id = getCoarse(kx, kz); }
	}
	return id;
}

Biome* BiomeSource::getBiome(int x, int z) { return Biome::get(map.empty() ? (int)Biome::PLAINS : blockBiome(x, z)); }

void BiomeSource::getChunkBiomes(int xc, int zc, unsigned char* out) {
	for (int z = 0; z < 16; ++z)
		for (int x = 0; x < 16; ++x) out[z << 4 | x] = map.empty() ? (int)Biome::PLAINS : blockBiome(xc * 16 + x, zc * 16 + z);
}

Pos BiomeSource::findSpawn() {
	const int mid = LEVEL_WIDTH / 2;
	for (int r = 0; r < 88; r += 8)
		for (int i = 0; i < 16; ++i) {
			const float a = i * Mth::TWO_PI / 16;
			const int x = mid + (int)(Mth::cos(a) * r), z = mid + (int)(Mth::sin(a) * r);
			const int b = getBiome(x, z)->id;
			if (b == Biome::FOREST || b == Biome::PLAINS || b == Biome::TAIGA || b == Biome::FOREST_HILLS || b == Biome::BIRCH_FOREST || b == Biome::SAVANNA || b == Biome::JUNGLE_EDGE || b == Biome::JUNGLE)
				return Pos(x, 64, z);
		}
	return Pos(mid, 64, mid);
}
