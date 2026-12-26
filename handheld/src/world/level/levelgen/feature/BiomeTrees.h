#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN_FEATURE__BiomeTrees_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN_FEATURE__BiomeTrees_H__

#include "Feature.h"
#include "../../tile/Tile.h"
#include "../../tile/BiomeTiles.h"
#include "../../../../util/Random.h"

/** What the trees below share. Shapes follow Java 1.12.2's generators. */
class BiomeTree: public Feature
{
protected:
	int log, logData, leaf, leafData;
	BiomeTree(int log, int logData, int leaf, int leafData): log(log), logData(logData), leaf(leaf), leafData(leafData) {}

	static bool open(Level* l, int x, int y, int z) {
		const int t = l->getTile(x, y, z);
		return t == 0 || LeafTile::isLeaf(t) || t == Tile::tallgrass->id || t == Tile::vine->id || t == Tile::sapling->id || t == Tile::topSnow->id;
	}
	static bool soil(Level* l, int x, int y, int z) {
		const int t = l->getTile(x, y, z);
		return t == ((Tile*)Tile::grass)->id || t == Tile::dirt->id;
	}
	static bool room(Level* l, int x, int y, int z, int h, int r) {
		if (y < 1 || y + h + 2 > Level::DEPTH) return false;
		for (int yy = y; yy <= y + h + 1; ++yy) {
			const int rr = yy == y ? 0 : yy > y + h - 2 ? r : Mth::Min(r, 1);
			for (int xx = x - rr; xx <= x + rr; ++xx)
				for (int zz = z - rr; zz <= z + rr; ++zz) if (!open(l, xx, yy, zz)) return false;
		}
		return true;
	}
	void trunk(Level* l, int x, int y, int z) { if (open(l, x, y, z)) placeBlock(l, x, y, z, log, logData); }
	void leaves(Level* l, int x, int y, int z) { if (l->isEmptyTile(x, y, z) || l->getTile(x, y, z) == Tile::vine->id) placeBlock(l, x, y, z, leaf, leafData); }
	/// A flat round of leaves; w = 1 centres it on a two block wide trunk
	void disc(Level* l, int x, int y, int z, int r, int w = 0) {
		for (int xx = -r; xx <= r + w; ++xx)
			for (int zz = -r; zz <= r + w; ++zz) {
				const int dx = xx > 0 ? xx - w : xx, dz = zz > 0 ? zz - w : zz;
				if (dx * dx + dz * dz <= r * r) leaves(l, x + xx, y, z + zz);
			}
	}
	void vines(Level* l, int x, int y, int z, int face, int length) {
		for (; length > 0 && l->isEmptyTile(x, y, z); --y, --length) l->setTileAndDataNoUpdate(x, y, z, Tile::vine->id, face);
	}
	/// Hangs vines on the sides of leaves within r
	void drape(Level* l, Random* r, int x, int y, int z, int radius) {
		for (int xx = x - radius; xx <= x + radius; ++xx)
			for (int zz = z - radius; zz <= z + radius; ++zz) {
				if (l->getTile(xx, y, zz) != leaf) continue;
				if (r->nextInt(4) == 0) vines(l, xx - 1, y, zz, 4, 5);
				if (r->nextInt(4) == 0) vines(l, xx + 1, y, zz, 5, 5);
				if (r->nextInt(4) == 0) vines(l, xx, y, zz - 1, 2, 5);
				if (r->nextInt(4) == 0) vines(l, xx, y, zz + 1, 3, 5);
			}
	}
};

/** Low and wide, hung with vines. Java lets it stand in water; here it keeps to dry ground. */
class SwampTreeFeature: public BiomeTree
{
public:
	SwampTreeFeature(): BiomeTree(Tile::treeTrunk->id, 0, ((Tile*)Tile::leaves)->id, 0) {}
	bool place(Level* l, Random* r, int x, int y, int z) {
		const int h = r->nextInt(4) + 5;
		if (!soil(l, x, y - 1, z) || y + h + 2 > Level::DEPTH) return false;
		for (int yy = y + h - 3; yy <= y + h; ++yy) {
			const int up = yy - (y + h), n = 2 - up / 2;
			for (int xx = -n; xx <= n; ++xx)
				for (int zz = -n; zz <= n; ++zz)
					if (abs(xx) != n || abs(zz) != n || (r->nextInt(2) != 0 && up != 0)) leaves(l, x + xx, yy, z + zz);
		}
		for (int i = 0; i < h; ++i) if (open(l, x, y + i, z)) placeBlock(l, x, y + i, z, log, logData);
		for (int yy = y + h - 3; yy <= y + h; ++yy) drape(l, r, x, yy, z, 3);
		return true;
	}
};

/** Tall jungle tree with vines up its trunk; bushy: the undergrowth. */
class JungleTreeFeature: public BiomeTree
{
	bool bush;
public:
	JungleTreeFeature(bool bush): BiomeTree(Tile::treeTrunk->id, 3, ((Tile*)Tile::leaves)->id, bush ? 0 : 3), bush(bush) {}
	bool place(Level* l, Random* r, int x, int y, int z) {
		if (!soil(l, x, y - 1, z)) return false;
		if (bush) {
			trunk(l, x, y, z);
			for (int up = 0; up <= 2; ++up) {
				const int n = 2 - up;
				for (int xx = -n; xx <= n; ++xx)
					for (int zz = -n; zz <= n; ++zz)
						if (abs(xx) != n || abs(zz) != n || r->nextInt(2) != 0) leaves(l, x + xx, y + up, z + zz);
			}
			return true;
		}
		const int h = 4 + r->nextInt(7);
		if (!room(l, x, y, z, h, 2)) return false;
		placeBlock(l, x, y - 1, z, Tile::dirt->id);
		for (int yy = y + h - 3; yy <= y + h; ++yy) {
			const int up = yy - (y + h), n = 1 - up / 2;
			for (int xx = -n; xx <= n; ++xx)
				for (int zz = -n; zz <= n; ++zz)
					if (abs(xx) != n || abs(zz) != n || (r->nextInt(2) != 0 && up != 0)) leaves(l, x + xx, yy, z + zz);
		}
		for (int i = 0; i < h; ++i) {
			trunk(l, x, y + i, z);
			if (i == 0) continue;
			if (r->nextInt(3) == 0) vines(l, x - 1, y + i, z, 4, 1);
			if (r->nextInt(3) == 0) vines(l, x + 1, y + i, z, 5, 1);
			if (r->nextInt(3) == 0) vines(l, x, y + i, z - 1, 2, 1);
			if (r->nextInt(3) == 0) vines(l, x, y + i, z + 1, 3, 1);
		}
		for (int yy = y + h - 3; yy <= y + h; ++yy) drape(l, r, x, yy, z, 2);
		return true;
	}
};

/** Two blocks thick: jungle giants and the spruces of the mega taiga. */
class MegaTreeFeature: public BiomeTree
{
	bool jungle;
public:
	MegaTreeFeature(bool jungle): BiomeTree(Tile::treeTrunk->id, jungle ? 3 : 1, ((Tile*)Tile::leaves)->id, jungle ? 3 : 1), jungle(jungle) {}
	bool place(Level* l, Random* r, int x, int y, int z) {
		const int h = jungle ? 16 + r->nextInt(10) : 14 + r->nextInt(12);
		if (y + h + 2 > Level::DEPTH - 2) return false;
		for (int i = 0; i < 4; ++i) {
			if (!soil(l, x + (i & 1), y - 1, z + (i >> 1))) return false;
			for (int yy = y; yy < y + h; ++yy) if (!open(l, x + (i & 1), yy, z + (i >> 1))) return false;
		}
		for (int i = 0; i < 4; ++i) placeBlock(l, x + (i & 1), y - 1, z + (i >> 1), Tile::dirt->id);
		if (jungle) {
			for (int up = -2; up <= 0; ++up) disc(l, x, y + h + up, z, 2 - up, 1);
			// branches with a tuft at the end
			for (int yy = y + h - 2 - r->nextInt(4); yy > y + h / 2; yy -= 2 + r->nextInt(4)) {
				const float a = r->nextFloat() * Mth::TWO_PI;
				int bx = x, bz = z;
				for (int i = 0; i < 5; ++i) {
					bx = x + (int)(1.5f + Mth::cos(a) * i); bz = z + (int)(1.5f + Mth::sin(a) * i);
					trunk(l, bx, yy - 3 + i / 2, bz);
				}
				for (int up = -1; up <= 0; ++up) disc(l, bx, yy + up, bz, 1 - up);
			}
		} else {
			const int crown = r->nextInt(5) + (r->nextInt(2) ? 3 : 9);
			int before = 0;
			for (int yy = y + h - crown; yy <= y + h; ++yy) {
				const int down = y + h - yy, n = (int)(down / (float)crown * 3.5f);
				disc(l, x, yy, z, n + (down > 0 && n == before && (yy & 1) == 0 ? 1 : 0), 1);
				before = n;
			}
		}
		for (int yy = y; yy < y + h; ++yy)
			for (int i = 0; i < 4; ++i) {
				const int tx = x + (i & 1), tz = z + (i >> 1);
				trunk(l, tx, yy, tz);
				if (jungle && yy > y) {
					if (r->nextInt(3) == 0) { if (i & 1) vines(l, tx + 1, yy, tz, 5, 1); else vines(l, tx - 1, yy, tz, 4, 1); }
					if (r->nextInt(3) == 0) { if (i >> 1) vines(l, tx, yy, tz + 1, 3, 1); else vines(l, tx, yy, tz - 1, 2, 1); }
				}
			}
		return true;
	}
};

/** Leaning trunk, flat crown, often a second one. */
class AcaciaFeature: public BiomeTree
{
public:
	AcaciaFeature(): BiomeTree(Tile::log2->id, 0, ((Tile*)Tile::leaves2)->id, 0) {}
	bool place(Level* l, Random* r, int x, int y, int z) {
		const int h = r->nextInt(3) + r->nextInt(3) + 5;
		if (!soil(l, x, y - 1, z) || !room(l, x, y, z, h, 2)) return false;
		placeBlock(l, x, y - 1, z, Tile::dirt->id);
		static const int DIR[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
		const int d = r->nextInt(4), bend = h - r->nextInt(4) - 1;
		int lean = 3 - r->nextInt(3), tx = x, tz = z, top = y;
		for (int i = 0; i < h; ++i) {
			if (i >= bend && lean > 0) { tx += DIR[d][0]; tz += DIR[d][1]; --lean; }
			trunk(l, tx, y + i, tz); top = y + i;
		}
		crown(l, tx, top, tz, 3);
		const int e = r->nextInt(4);
		if (e != d) {
			int from = bend - r->nextInt(2) - 1, reach = 1 + r->nextInt(3);
			tx = x; tz = z; top = 0;
			for (int i = from; i < h && reach > 0; ++i, --reach) {
				if (i < 1) continue;
				tx += DIR[e][0]; tz += DIR[e][1];
				trunk(l, tx, y + i, tz); top = y + i;
			}
			if (top > 0) crown(l, tx, top, tz, 2);
		}
		return true;
	}
private:
	void crown(Level* l, int x, int y, int z, int n) {
		for (int xx = -n; xx <= n; ++xx) for (int zz = -n; zz <= n; ++zz) if (abs(xx) != n || abs(zz) != n) leaves(l, x + xx, y, z + zz);
		for (int xx = -(n - 2); xx <= n - 2; ++xx) for (int zz = -(n - 2); zz <= n - 2; ++zz) leaves(l, x + xx, y + 1, z + zz);
		leaves(l, x + n - 1, y + 1, z); leaves(l, x - n + 1, y + 1, z); leaves(l, x, y + 1, z + n - 1); leaves(l, x, y + 1, z - n + 1);
	}
};

/** Roofed forest: 2x2 trunk under a broad roof. */
class DarkOakFeature: public BiomeTree
{
public:
	DarkOakFeature(): BiomeTree(Tile::log2->id, 1, ((Tile*)Tile::leaves2)->id, 1) {}
	bool place(Level* l, Random* r, int x, int y, int z) {
		const int h = r->nextInt(3) + r->nextInt(2) + 6;
		if (y + h + 2 > Level::DEPTH) return false;
		for (int i = 0; i < 4; ++i) {
			if (!soil(l, x + (i & 1), y - 1, z + (i >> 1))) return false;
			for (int yy = y; yy < y + h; ++yy) if (!open(l, x + (i & 1), yy, z + (i >> 1))) return false;
		}
		for (int i = 0; i < 4; ++i) placeBlock(l, x + (i & 1), y - 1, z + (i >> 1), Tile::dirt->id);
		for (int xx = -3; xx <= 4; ++xx)
			for (int zz = -3; zz <= 4; ++zz) {
				const bool cx = xx == -3 || xx == 4, cz = zz == -3 || zz == 4;
				if (!(cx && cz)) leaves(l, x + xx, y + h - 1, z + zz);
				if (xx >= -2 && xx <= 3 && zz >= -2 && zz <= 3) {
					leaves(l, x + xx, y + h - 2, z + zz);
					if (!((xx == -2 || xx == 3) && (zz == -2 || zz == 3))) leaves(l, x + xx, y + h, z + zz);
				}
			}
		for (int yy = y; yy < y + h; ++yy) for (int i = 0; i < 4; ++i) trunk(l, x + (i & 1), yy, z + (i >> 1));
		return true;
	}
};

/** An oak with limbs. */
class BigOakFeature: public BiomeTree
{
public:
	BigOakFeature(): BiomeTree(Tile::treeTrunk->id, 0, ((Tile*)Tile::leaves)->id, 0) {}
	bool place(Level* l, Random* r, int x, int y, int z) {
		const int h = 7 + r->nextInt(6);
		if (!soil(l, x, y - 1, z) || !room(l, x, y, z, h, 1)) return false;
		placeBlock(l, x, y - 1, z, Tile::dirt->id);
		for (int i = 0; i < h; ++i) trunk(l, x, y + i, z);
		tuft(l, x, y + h, z);
		for (int i = h / 2; i < h - 1; ++i) {
			const float a = r->nextFloat() * Mth::TWO_PI, reach = 1.5f + r->nextFloat() * (h - i) * 0.5f;
			int bx = x, bz = z;
			for (float t = 1; t <= reach; ++t) { bx = x + Mth::floor(Mth::cos(a) * t + 0.5f); bz = z + Mth::floor(Mth::sin(a) * t + 0.5f); trunk(l, bx, y + i, bz); }
			if (i & 1) tuft(l, bx, y + i + 1, bz);
		}
		return true;
	}
private:
	void tuft(Level* l, int x, int y, int z) { disc(l, x, y - 1, z, 2); disc(l, x, y, z, 2); disc(l, x, y + 1, z, 1); }
};

/** Huge mushrooms: 0 red, 1 brown, as in Java. */
class BigMushroomFeature: public BiomeTree
{
public:
	/// kind 1 is brown, 0 red, -1 either
	BigMushroomFeature(int kind = -1): BiomeTree(0, 0, 0, 0), kind(kind) {}
	bool place(Level* l, Random* r, int x, int y, int z) {
		const bool brown = kind < 0 ? r->nextInt(2) == 0 : kind == 1;
		const int h = r->nextInt(3) + 4, below = l->getTile(x, y - 1, z);
		if (!soil(l, x, y - 1, z) && below != Tile::mycelium->id) return false;
		if (y + h + 1 > Level::DEPTH) return false;
		for (int yy = y; yy <= y + h; ++yy) {
			const int n = yy <= y + 3 ? 0 : 3;
			for (int xx = x - n; xx <= x + n; ++xx) for (int zz = z - n; zz <= z + n; ++zz) if (!open(l, xx, yy, zz)) return false;
		}
		const int id = brown ? Tile::bigMushroom1->id : Tile::bigMushroom2->id;
		for (int yy = brown ? y + h : y + h - 3; yy <= y + h; ++yy) {
			const int n = brown ? 3 : yy < y + h ? 2 : 1;
			for (int xx = -n; xx <= n; ++xx)
				for (int zz = -n; zz <= n; ++zz) {
					const bool ex = abs(xx) == n, ez = abs(zz) == n;
					if (brown && ex && ez) continue;
					if (!brown && yy < y + h && ((ex && ez) || (!ex && !ez))) continue;
					// data 1-9: which of the nine places of the cap this is
					const int nx = xx <= -n + ((brown || yy < y + h) && ez ? 1 : 0) ? 0 : xx >= n - ((brown || yy < y + h) && ez ? 1 : 0) ? 2 : 1;
					const int nz = zz <= -n + ((brown || yy < y + h) && ex ? 1 : 0) ? 0 : zz >= n - ((brown || yy < y + h) && ex ? 1 : 0) ? 2 : 1;
					placeBlock(l, x + xx, yy, z + zz, id, 1 + nx + nz * 3);
				}
		}
		for (int i = 0; i < h; ++i) placeBlock(l, x, y + i, z, id, 10);
		return true;
	}
private:
	int kind;
};

#endif
