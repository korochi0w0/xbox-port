#include "BigStructures.h"
#include "../Level.h"
#include "../chunk/LevelChunk.h"
#include "../tile/Tile.h"
#include "../tile/JavaTiles.h"
#include "../material/Material.h"
#include "../../entity/JavaMobs.h"
#include "../../entity/MobFactory.h"
#include "../../../util/Mth.h"
#include <algorithm>

/*
 * The ocean monument, after StructureOceanMonumentPieces. The measures of its rooms were taken over from
 * Java by a script, box by box; only the names around them are new.
 */
namespace BigStructures {

enum { ROUGH = 168, BRICK = 168 | 1 << 8, DARK = 168 | 2 << 8, LAMP = 169, WET = 19 | 1 << 8, GOLD = 41, WATER = 9, SEA = 63 };
enum { DOWN, UP, NORTH, SOUTH, WEST, EAST };

/** One cell of the maze: 5 by 5 by 3 of them, not all in use. */
struct Node {
	Node(): a(-1), d(false), e(false), f(0) { for (int i = 0; i < 6; ++i) { b[i] = NULL; c[i] = false; } }
	int a;       // which one
	Node* b[6];  // next to it
	bool c[6];   // open that way
	bool d, e;   // taken; the way in
	int f;
	void join(int face, Node* n) { b[face] = n; n->b[face ^ 1] = this; }
	void open() { for (int i = 0; i < 6; ++i) c[i] = b[i] != NULL; }
	bool leadsOut(int mark) {
		if (e) return true;
		f = mark;
		for (int i = 0; i < 6; ++i) if (b[i] && c[i] && b[i]->f != mark && b[i]->leadsOut(mark)) return true;
		return false;
	}
	int ways() const { int n = 0; for (int i = 0; i < 6; ++i) n += c[i]; return n; }
	bool free(int face) const { return c[face] && !b[face]->d; }
};

struct Room {
	Level* level;
	Clip clip;
	int dir, x0, y0, z0, x1, z1;
	Node* k;
	int n;
	void (Room::*what)(Random&);

	// from the room's own measures to the world's
	int wx(int x, int z) const { return dir == WEST ? x1 - z : dir == EAST ? x0 + z : x0 + x; }
	int wz(int x, int z) const { return dir == NORTH ? z1 - z : dir == SOUTH ? z0 + z : z0 + x; }

	void block(int x, int y, int z, int s) {
		if (y < 1 || y > 126) return;
		const int id = s & 255, data = s >> 8;
		if (level->getTile(x, y, z) == id && level->getData(x, y, z) == data) return;
		LevelChunk::quiet = true;
		level->setTileAndDataNoUpdate(x, y, z, id, data);
		LevelChunk::quiet = false;
	}
	void put(int s, int x, int y, int z) {
		const int a = wx(x, z), c = wz(x, z);
		if (a >= clip.x0 && a <= clip.x1 && c >= clip.z0 && c <= clip.z1) block(a, y0 + y, c, s);
	}
	void down(int s, int x, int y, int z) {
		const int a = wx(x, z), c = wz(x, z);
		if (a < clip.x0 || a > clip.x1 || c < clip.z0 || c > clip.z1) return;
		for (int yy = y0 + y; yy > 1 && (level->getTile(a, yy, c) == 0 || level->getMaterial(a, yy, c)->isLiquid()); --yy) block(a, yy, c, s);
	}
	enum How { ALL, OVER_WATER };
	void range(int a0, int b0, int c0, int a1, int b1, int c1, int s, How how) {
		if (a0 > a1 || b0 > b1 || c0 > c1) return;
		const int p = wx(a0, c0), q = wx(a1, c1), u = wz(a0, c0), v = wz(a1, c1);
		const int xa = Mth::Max(clip.x0, Mth::Min(p, q)), xb = Mth::Min(clip.x1, Mth::Max(p, q)), za = Mth::Max(clip.z0, Mth::Min(u, v)), zb = Mth::Min(clip.z1, Mth::Max(u, v));
		for (int x = xa; x <= xb; ++x) for (int z = za; z <= zb; ++z) for (int y = y0 + b0; y <= y0 + b1; ++y) {
			if (how == OVER_WATER && level->getTile(x, y, z) != WATER) continue;
			block(x, y, z, s < 0 ? (y >= SEA ? 0 : (int)WATER) : s);
		}
	}
	void fill(int a0, int b0, int c0, int a1, int b1, int c1, int s) { range(a0, b0, c0, a1, b1, c1, s, ALL); }
	void cover(int a0, int b0, int c0, int a1, int b1, int c1, int s) { range(a0, b0, c0, a1, b1, c1, s, OVER_WATER); }
	/// Water, and air above the sea
	void carve(int a0, int b0, int c0, int a1, int b1, int c1) { range(a0, b0, c0, a1, b1, c1, -1, ALL); }
	bool touches(int a, int b, int c, int d) const {
		const int p = wx(a, b), q = wx(c, d), u = wz(a, b), v = wz(c, d);
		return Mth::Max(p, q) >= clip.x0 && Mth::Min(p, q) <= clip.x1 && Mth::Max(u, v) >= clip.z0 && Mth::Min(u, v) <= clip.z1;
	}
	void elder(int x, int y, int z) {
		const int a = wx(x, z), c = wz(x, z);
		if (a < clip.x0 || a > clip.x1 || c < clip.z0 || c > clip.z1) return;
		Mob* m = MobFactory::CreateMob(MobTypes::ElderGuardian, level);
		if (!m) return;
		m->moveTo(a + 0.5f, (float)(y0 + y), c + 0.5f, 0, 0);
		level->addEntity(m);
	}

	void penthouse(Random& random);
	void wingRoom(Random& random);
	void coreRoom(Random& random);
	void doubleYZ(Random& random);
	void doubleXY(Random& random);
	void doubleZ(Random& random);
	void doubleX(Random& random);
	void doubleY(Random& random);
	void simpleTop(Random& random);
	void simple(Random& random);
	void entry(Random& random);
	void floor_(int n2, int n3, bool bl);
	void wing(bool bl, int n2);
	void outsideB(); void outsideC(); void outsideD(); void outsideE(); void outsideF(); void outsideG();
};

void Room::penthouse(Random& random) {
	int n2;
	fill(2, -1, 2, 11, -1, 11, BRICK);
	fill(0, -1, 0, 1, -1, 11, ROUGH);
	fill(12, -1, 0, 13, -1, 11, ROUGH);
	fill(2, -1, 0, 11, -1, 1, ROUGH);
	fill(2, -1, 12, 11, -1, 13, ROUGH);
	fill(0, 0, 0, 0, 0, 13, BRICK);
	fill(13, 0, 0, 13, 0, 13, BRICK);
	fill(1, 0, 0, 12, 0, 0, BRICK);
	fill(1, 0, 13, 12, 0, 13, BRICK);
	for (n2 = 2; n2 <= 11; n2 += 3) {
		put(LAMP, 0, 0, n2);
		put(LAMP, 13, 0, n2);
		put(LAMP, n2, 0, 0);
	}
	fill(2, 0, 3, 4, 0, 9, BRICK);
	fill(9, 0, 3, 11, 0, 9, BRICK);
	fill(4, 0, 9, 9, 0, 11, BRICK);
	put(BRICK, 5, 0, 8);
	put(BRICK, 8, 0, 8);
	put(BRICK, 10, 0, 10);
	put(BRICK, 3, 0, 10);
	fill(3, 0, 3, 3, 0, 7, DARK);
	fill(10, 0, 3, 10, 0, 7, DARK);
	fill(6, 0, 10, 7, 0, 10, DARK);
	n2 = 3;
	for (int i2 = 0; i2 < 2; ++i2) {
		for (int i3 = 2; i3 <= 8; i3 += 3) {
			fill(n2, 0, i3, n2, 2, i3, BRICK);
		}
		n2 = 10;
	}
	fill(5, 0, 10, 5, 2, 10, BRICK);
	fill(8, 0, 10, 8, 2, 10, BRICK);
	fill(6, -1, 7, 7, -1, 8, DARK);
	carve(6, -1, 3, 7, -1, 4);
	elder(6, 1, 6);
}

void Room::wingRoom(Random& random) {
	if (n == 0) {
		int n2;
		for (n2 = 0; n2 < 4; ++n2) {
			fill(10 - n2, 3 - n2, 20 - n2, 12 + n2, 3 - n2, 20, BRICK);
		}
		fill(7, 0, 6, 15, 0, 16, BRICK);
		fill(6, 0, 6, 6, 3, 20, BRICK);
		fill(16, 0, 6, 16, 3, 20, BRICK);
		fill(7, 1, 7, 7, 1, 20, BRICK);
		fill(15, 1, 7, 15, 1, 20, BRICK);
		fill(7, 1, 6, 9, 3, 6, BRICK);
		fill(13, 1, 6, 15, 3, 6, BRICK);
		fill(8, 1, 7, 9, 1, 7, BRICK);
		fill(13, 1, 7, 14, 1, 7, BRICK);
		fill(9, 0, 5, 13, 0, 5, BRICK);
		fill(10, 0, 7, 12, 0, 7, DARK);
		fill(8, 0, 10, 8, 0, 12, DARK);
		fill(14, 0, 10, 14, 0, 12, DARK);
		for (n2 = 18; n2 >= 7; n2 -= 3) {
			put(LAMP, 6, 3, n2);
			put(LAMP, 16, 3, n2);
		}
		put(LAMP, 10, 0, 10);
		put(LAMP, 12, 0, 10);
		put(LAMP, 10, 0, 12);
		put(LAMP, 12, 0, 12);
		put(LAMP, 8, 3, 6);
		put(LAMP, 14, 3, 6);
		put(BRICK, 4, 2, 4);
		put(LAMP, 4, 1, 4);
		put(BRICK, 4, 0, 4);
		put(BRICK, 18, 2, 4);
		put(LAMP, 18, 1, 4);
		put(BRICK, 18, 0, 4);
		put(BRICK, 4, 2, 18);
		put(LAMP, 4, 1, 18);
		put(BRICK, 4, 0, 18);
		put(BRICK, 18, 2, 18);
		put(LAMP, 18, 1, 18);
		put(BRICK, 18, 0, 18);
		put(BRICK, 9, 7, 20);
		put(BRICK, 13, 7, 20);
		fill(6, 0, 21, 7, 4, 21, BRICK);
		fill(15, 0, 21, 16, 4, 21, BRICK);
		elder(11, 2, 16);
	} else if (n == 1) {
		int n3;
		fill(9, 3, 18, 13, 3, 20, BRICK);
		fill(9, 0, 18, 9, 2, 18, BRICK);
		fill(13, 0, 18, 13, 2, 18, BRICK);
		int n4 = 9;
		int n5 = 20;
		int n6 = 5;
		for (n3 = 0; n3 < 2; ++n3) {
			put(BRICK, n4, 6, 20);
			put(LAMP, n4, 5, 20);
			put(BRICK, n4, 4, 20);
			n4 = 13;
		}
		fill(7, 3, 7, 15, 3, 14, BRICK);
		n4 = 10;
		for (n3 = 0; n3 < 2; ++n3) {
			fill(n4, 0, 10, n4, 6, 10, BRICK);
			fill(n4, 0, 12, n4, 6, 12, BRICK);
			put(LAMP, n4, 0, 10);
			put(LAMP, n4, 0, 12);
			put(LAMP, n4, 4, 10);
			put(LAMP, n4, 4, 12);
			n4 = 12;
		}
		n4 = 8;
		for (n3 = 0; n3 < 2; ++n3) {
			fill(n4, 0, 7, n4, 2, 7, BRICK);
			fill(n4, 0, 14, n4, 2, 14, BRICK);
			n4 = 14;
		}
		fill(8, 3, 8, 8, 3, 13, DARK);
		fill(14, 3, 8, 14, 3, 13, DARK);
		elder(11, 5, 13);
	}
}

void Room::coreRoom(Random& random) {
	cover(1, 8, 0, 14, 8, 14, ROUGH);
	int n2 = 7;
	int awt2 = BRICK;
	fill(0, 7, 0, 0, 7, 15, awt2);
	fill(15, 7, 0, 15, 7, 15, awt2);
	fill(1, 7, 0, 15, 7, 0, awt2);
	fill(1, 7, 15, 14, 7, 15, awt2);
	for (n2 = 1; n2 <= 6; ++n2) {
		awt2 = BRICK;
		if (n2 == 2 || n2 == 6) {
			awt2 = ROUGH;
		}
		for (int i2 = 0; i2 <= 15; i2 += 15) {
			fill(i2, n2, 0, i2, n2, 1, awt2);
			fill(i2, n2, 6, i2, n2, 9, awt2);
			fill(i2, n2, 14, i2, n2, 15, awt2);
		}
		fill(1, n2, 0, 1, n2, 0, awt2);
		fill(6, n2, 0, 9, n2, 0, awt2);
		fill(14, n2, 0, 14, n2, 0, awt2);
		fill(1, n2, 15, 14, n2, 15, awt2);
	}
	fill(6, 3, 6, 9, 6, 9, DARK);
	fill(7, 4, 7, 8, 5, 8, GOLD);
	for (n2 = 3; n2 <= 6; n2 += 3) {
		for (int i3 = 6; i3 <= 9; i3 += 3) {
			put(LAMP, i3, n2, 6);
			put(LAMP, i3, n2, 9);
		}
	}
	fill(5, 1, 6, 5, 2, 6, BRICK);
	fill(5, 1, 9, 5, 2, 9, BRICK);
	fill(10, 1, 6, 10, 2, 6, BRICK);
	fill(10, 1, 9, 10, 2, 9, BRICK);
	fill(6, 1, 5, 6, 2, 5, BRICK);
	fill(9, 1, 5, 9, 2, 5, BRICK);
	fill(6, 1, 10, 6, 2, 10, BRICK);
	fill(9, 1, 10, 9, 2, 10, BRICK);
	fill(5, 2, 5, 5, 6, 5, BRICK);
	fill(5, 2, 10, 5, 6, 10, BRICK);
	fill(10, 2, 5, 10, 6, 5, BRICK);
	fill(10, 2, 10, 10, 6, 10, BRICK);
	fill(5, 7, 1, 5, 7, 6, BRICK);
	fill(10, 7, 1, 10, 7, 6, BRICK);
	fill(5, 7, 9, 5, 7, 14, BRICK);
	fill(10, 7, 9, 10, 7, 14, BRICK);
	fill(1, 7, 5, 6, 7, 5, BRICK);
	fill(1, 7, 10, 6, 7, 10, BRICK);
	fill(9, 7, 5, 14, 7, 5, BRICK);
	fill(9, 7, 10, 14, 7, 10, BRICK);
	fill(2, 1, 2, 2, 1, 3, BRICK);
	fill(3, 1, 2, 3, 1, 2, BRICK);
	fill(13, 1, 2, 13, 1, 3, BRICK);
	fill(12, 1, 2, 12, 1, 2, BRICK);
	fill(2, 1, 12, 2, 1, 13, BRICK);
	fill(3, 1, 13, 3, 1, 13, BRICK);
	fill(13, 1, 12, 13, 1, 13, BRICK);
	fill(12, 1, 13, 12, 1, 13, BRICK);
}

void Room::doubleYZ(Random& random) {
	int awt2;
	int n2;
	Node* v2 = k->b[2];
	Node* v3 = k;
	Node* v4 = v2->b[1];
	Node* v5 = v3->b[1];
	if (k->a / 25 > 0) {
		floor_(0, 8, v2->c[0]);
		floor_(0, 0, v3->c[0]);
	}
	if (v5->b[1] == NULL) {
		cover(1, 8, 1, 6, 8, 7, ROUGH);
	}
	if (v4->b[1] == NULL) {
		cover(1, 8, 8, 6, 8, 14, ROUGH);
	}
	for (n2 = 1; n2 <= 7; ++n2) {
		awt2 = BRICK;
		if (n2 == 2 || n2 == 6) {
			awt2 = ROUGH;
		}
		fill(0, n2, 0, 0, n2, 15, awt2);
		fill(7, n2, 0, 7, n2, 15, awt2);
		fill(1, n2, 0, 6, n2, 0, awt2);
		fill(1, n2, 15, 6, n2, 15, awt2);
	}
	for (n2 = 1; n2 <= 7; ++n2) {
		awt2 = DARK;
		if (n2 == 2 || n2 == 6) {
			awt2 = LAMP;
		}
		fill(3, n2, 7, 4, n2, 8, awt2);
	}
	if (v3->c[3]) {
		carve(3, 1, 0, 4, 2, 0);
	}
	if (v3->c[5]) {
		carve(7, 1, 3, 7, 2, 4);
	}
	if (v3->c[4]) {
		carve(0, 1, 3, 0, 2, 4);
	}
	if (v2->c[2]) {
		carve(3, 1, 15, 4, 2, 15);
	}
	if (v2->c[4]) {
		carve(0, 1, 11, 0, 2, 12);
	}
	if (v2->c[5]) {
		carve(7, 1, 11, 7, 2, 12);
	}
	if (v5->c[3]) {
		carve(3, 5, 0, 4, 6, 0);
	}
	if (v5->c[5]) {
		carve(7, 5, 3, 7, 6, 4);
		fill(5, 4, 2, 6, 4, 5, BRICK);
		fill(6, 1, 2, 6, 3, 2, BRICK);
		fill(6, 1, 5, 6, 3, 5, BRICK);
	}
	if (v5->c[4]) {
		carve(0, 5, 3, 0, 6, 4);
		fill(1, 4, 2, 2, 4, 5, BRICK);
		fill(1, 1, 2, 1, 3, 2, BRICK);
		fill(1, 1, 5, 1, 3, 5, BRICK);
	}
	if (v4->c[2]) {
		carve(3, 5, 15, 4, 6, 15);
	}
	if (v4->c[4]) {
		carve(0, 5, 11, 0, 6, 12);
		fill(1, 4, 10, 2, 4, 13, BRICK);
		fill(1, 1, 10, 1, 3, 10, BRICK);
		fill(1, 1, 13, 1, 3, 13, BRICK);
	}
	if (v4->c[5]) {
		carve(7, 5, 11, 7, 6, 12);
		fill(5, 4, 10, 6, 4, 13, BRICK);
		fill(6, 1, 10, 6, 3, 10, BRICK);
		fill(6, 1, 13, 6, 3, 13, BRICK);
	}
}

void Room::doubleXY(Random& random) {
	Node* v2 = k->b[5];
	Node* v3 = k;
	Node* v4 = v3->b[1];
	Node* v5 = v2->b[1];
	if (k->a / 25 > 0) {
		floor_(8, 0, v2->c[0]);
		floor_(0, 0, v3->c[0]);
	}
	if (v4->b[1] == NULL) {
		cover(1, 8, 1, 7, 8, 6, ROUGH);
	}
	if (v5->b[1] == NULL) {
		cover(8, 8, 1, 14, 8, 6, ROUGH);
	}
	for (int i2 = 1; i2 <= 7; ++i2) {
		int awt2 = BRICK;
		if (i2 == 2 || i2 == 6) {
			awt2 = ROUGH;
		}
		fill(0, i2, 0, 0, i2, 7, awt2);
		fill(15, i2, 0, 15, i2, 7, awt2);
		fill(1, i2, 0, 15, i2, 0, awt2);
		fill(1, i2, 7, 14, i2, 7, awt2);
	}
	fill(2, 1, 3, 2, 7, 4, BRICK);
	fill(3, 1, 2, 4, 7, 2, BRICK);
	fill(3, 1, 5, 4, 7, 5, BRICK);
	fill(13, 1, 3, 13, 7, 4, BRICK);
	fill(11, 1, 2, 12, 7, 2, BRICK);
	fill(11, 1, 5, 12, 7, 5, BRICK);
	fill(5, 1, 3, 5, 3, 4, BRICK);
	fill(10, 1, 3, 10, 3, 4, BRICK);
	fill(5, 7, 2, 10, 7, 5, BRICK);
	fill(5, 5, 2, 5, 7, 2, BRICK);
	fill(10, 5, 2, 10, 7, 2, BRICK);
	fill(5, 5, 5, 5, 7, 5, BRICK);
	fill(10, 5, 5, 10, 7, 5, BRICK);
	put(BRICK, 6, 6, 2);
	put(BRICK, 9, 6, 2);
	put(BRICK, 6, 6, 5);
	put(BRICK, 9, 6, 5);
	fill(5, 4, 3, 6, 4, 4, BRICK);
	fill(9, 4, 3, 10, 4, 4, BRICK);
	put(LAMP, 5, 4, 2);
	put(LAMP, 5, 4, 5);
	put(LAMP, 10, 4, 2);
	put(LAMP, 10, 4, 5);
	if (v3->c[3]) {
		carve(3, 1, 0, 4, 2, 0);
	}
	if (v3->c[2]) {
		carve(3, 1, 7, 4, 2, 7);
	}
	if (v3->c[4]) {
		carve(0, 1, 3, 0, 2, 4);
	}
	if (v2->c[3]) {
		carve(11, 1, 0, 12, 2, 0);
	}
	if (v2->c[2]) {
		carve(11, 1, 7, 12, 2, 7);
	}
	if (v2->c[5]) {
		carve(15, 1, 3, 15, 2, 4);
	}
	if (v4->c[3]) {
		carve(3, 5, 0, 4, 6, 0);
	}
	if (v4->c[2]) {
		carve(3, 5, 7, 4, 6, 7);
	}
	if (v4->c[4]) {
		carve(0, 5, 3, 0, 6, 4);
	}
	if (v5->c[3]) {
		carve(11, 5, 0, 12, 6, 0);
	}
	if (v5->c[2]) {
		carve(11, 5, 7, 12, 6, 7);
	}
	if (v5->c[5]) {
		carve(15, 5, 3, 15, 6, 4);
	}
}

void Room::doubleZ(Random& random) {
	Node* v2 = k->b[2];
	Node* v3 = k;
	if (k->a / 25 > 0) {
		floor_(0, 8, v2->c[0]);
		floor_(0, 0, v3->c[0]);
	}
	if (v3->b[1] == NULL) {
		cover(1, 4, 1, 6, 4, 7, ROUGH);
	}
	if (v2->b[1] == NULL) {
		cover(1, 4, 8, 6, 4, 14, ROUGH);
	}
	fill(0, 3, 0, 0, 3, 15, BRICK);
	fill(7, 3, 0, 7, 3, 15, BRICK);
	fill(1, 3, 0, 7, 3, 0, BRICK);
	fill(1, 3, 15, 6, 3, 15, BRICK);
	fill(0, 2, 0, 0, 2, 15, ROUGH);
	fill(7, 2, 0, 7, 2, 15, ROUGH);
	fill(1, 2, 0, 7, 2, 0, ROUGH);
	fill(1, 2, 15, 6, 2, 15, ROUGH);
	fill(0, 1, 0, 0, 1, 15, BRICK);
	fill(7, 1, 0, 7, 1, 15, BRICK);
	fill(1, 1, 0, 7, 1, 0, BRICK);
	fill(1, 1, 15, 6, 1, 15, BRICK);
	fill(1, 1, 1, 1, 1, 2, BRICK);
	fill(6, 1, 1, 6, 1, 2, BRICK);
	fill(1, 3, 1, 1, 3, 2, BRICK);
	fill(6, 3, 1, 6, 3, 2, BRICK);
	fill(1, 1, 13, 1, 1, 14, BRICK);
	fill(6, 1, 13, 6, 1, 14, BRICK);
	fill(1, 3, 13, 1, 3, 14, BRICK);
	fill(6, 3, 13, 6, 3, 14, BRICK);
	fill(2, 1, 6, 2, 3, 6, BRICK);
	fill(5, 1, 6, 5, 3, 6, BRICK);
	fill(2, 1, 9, 2, 3, 9, BRICK);
	fill(5, 1, 9, 5, 3, 9, BRICK);
	fill(3, 2, 6, 4, 2, 6, BRICK);
	fill(3, 2, 9, 4, 2, 9, BRICK);
	fill(2, 2, 7, 2, 2, 8, BRICK);
	fill(5, 2, 7, 5, 2, 8, BRICK);
	put(LAMP, 2, 2, 5);
	put(LAMP, 5, 2, 5);
	put(LAMP, 2, 2, 10);
	put(LAMP, 5, 2, 10);
	put(BRICK, 2, 3, 5);
	put(BRICK, 5, 3, 5);
	put(BRICK, 2, 3, 10);
	put(BRICK, 5, 3, 10);
	if (v3->c[3]) {
		carve(3, 1, 0, 4, 2, 0);
	}
	if (v3->c[5]) {
		carve(7, 1, 3, 7, 2, 4);
	}
	if (v3->c[4]) {
		carve(0, 1, 3, 0, 2, 4);
	}
	if (v2->c[2]) {
		carve(3, 1, 15, 4, 2, 15);
	}
	if (v2->c[4]) {
		carve(0, 1, 11, 0, 2, 12);
	}
	if (v2->c[5]) {
		carve(7, 1, 11, 7, 2, 12);
	}
}

void Room::doubleX(Random& random) {
	Node* v2 = k->b[5];
	Node* v3 = k;
	if (k->a / 25 > 0) {
		floor_(8, 0, v2->c[0]);
		floor_(0, 0, v3->c[0]);
	}
	if (v3->b[1] == NULL) {
		cover(1, 4, 1, 7, 4, 6, ROUGH);
	}
	if (v2->b[1] == NULL) {
		cover(8, 4, 1, 14, 4, 6, ROUGH);
	}
	fill(0, 3, 0, 0, 3, 7, BRICK);
	fill(15, 3, 0, 15, 3, 7, BRICK);
	fill(1, 3, 0, 15, 3, 0, BRICK);
	fill(1, 3, 7, 14, 3, 7, BRICK);
	fill(0, 2, 0, 0, 2, 7, ROUGH);
	fill(15, 2, 0, 15, 2, 7, ROUGH);
	fill(1, 2, 0, 15, 2, 0, ROUGH);
	fill(1, 2, 7, 14, 2, 7, ROUGH);
	fill(0, 1, 0, 0, 1, 7, BRICK);
	fill(15, 1, 0, 15, 1, 7, BRICK);
	fill(1, 1, 0, 15, 1, 0, BRICK);
	fill(1, 1, 7, 14, 1, 7, BRICK);
	fill(5, 1, 0, 10, 1, 4, BRICK);
	fill(6, 2, 0, 9, 2, 3, ROUGH);
	fill(5, 3, 0, 10, 3, 4, BRICK);
	put(LAMP, 6, 2, 3);
	put(LAMP, 9, 2, 3);
	if (v3->c[3]) {
		carve(3, 1, 0, 4, 2, 0);
	}
	if (v3->c[2]) {
		carve(3, 1, 7, 4, 2, 7);
	}
	if (v3->c[4]) {
		carve(0, 1, 3, 0, 2, 4);
	}
	if (v2->c[3]) {
		carve(11, 1, 0, 12, 2, 0);
	}
	if (v2->c[2]) {
		carve(11, 1, 7, 12, 2, 7);
	}
	if (v2->c[5]) {
		carve(15, 1, 3, 15, 2, 4);
	}
}

void Room::doubleY(Random& random) {
	if (k->a / 25 > 0) {
		floor_(0, 0, k->c[0]);
	}
	Node* v2 = k->b[1];
	if (v2->b[1] == NULL) {
		cover(1, 8, 1, 6, 8, 6, ROUGH);
	}
	fill(0, 4, 0, 0, 4, 7, BRICK);
	fill(7, 4, 0, 7, 4, 7, BRICK);
	fill(1, 4, 0, 6, 4, 0, BRICK);
	fill(1, 4, 7, 6, 4, 7, BRICK);
	fill(2, 4, 1, 2, 4, 2, BRICK);
	fill(1, 4, 2, 1, 4, 2, BRICK);
	fill(5, 4, 1, 5, 4, 2, BRICK);
	fill(6, 4, 2, 6, 4, 2, BRICK);
	fill(2, 4, 5, 2, 4, 6, BRICK);
	fill(1, 4, 5, 1, 4, 5, BRICK);
	fill(5, 4, 5, 5, 4, 6, BRICK);
	fill(6, 4, 5, 6, 4, 5, BRICK);
	Node* v3 = k;
	for (int i2 = 1; i2 <= 5; i2 += 4) {
		int n2 = 0;
		if (v3->c[3]) {
			fill(2, i2, n2, 2, i2 + 2, n2, BRICK);
			fill(5, i2, n2, 5, i2 + 2, n2, BRICK);
			fill(3, i2 + 2, n2, 4, i2 + 2, n2, BRICK);
		} else {
			fill(0, i2, n2, 7, i2 + 2, n2, BRICK);
			fill(0, i2 + 1, n2, 7, i2 + 1, n2, ROUGH);
		}
		n2 = 7;
		if (v3->c[2]) {
			fill(2, i2, n2, 2, i2 + 2, n2, BRICK);
			fill(5, i2, n2, 5, i2 + 2, n2, BRICK);
			fill(3, i2 + 2, n2, 4, i2 + 2, n2, BRICK);
		} else {
			fill(0, i2, n2, 7, i2 + 2, n2, BRICK);
			fill(0, i2 + 1, n2, 7, i2 + 1, n2, ROUGH);
		}
		int n3 = 0;
		if (v3->c[4]) {
			fill(n3, i2, 2, n3, i2 + 2, 2, BRICK);
			fill(n3, i2, 5, n3, i2 + 2, 5, BRICK);
			fill(n3, i2 + 2, 3, n3, i2 + 2, 4, BRICK);
		} else {
			fill(n3, i2, 0, n3, i2 + 2, 7, BRICK);
			fill(n3, i2 + 1, 0, n3, i2 + 1, 7, ROUGH);
		}
		n3 = 7;
		if (v3->c[5]) {
			fill(n3, i2, 2, n3, i2 + 2, 2, BRICK);
			fill(n3, i2, 5, n3, i2 + 2, 5, BRICK);
			fill(n3, i2 + 2, 3, n3, i2 + 2, 4, BRICK);
		} else {
			fill(n3, i2, 0, n3, i2 + 2, 7, BRICK);
			fill(n3, i2 + 1, 0, n3, i2 + 1, 7, ROUGH);
		}
		v3 = v2;
	}
}

void Room::simpleTop(Random& random) {
	if (k->a / 25 > 0) {
		floor_(0, 0, k->c[0]);
	}
	if (k->b[1] == NULL) {
		cover(1, 4, 1, 6, 4, 6, ROUGH);
	}
	for (int i2 = 1; i2 <= 6; ++i2) {
		for (int i3 = 1; i3 <= 6; ++i3) {
			if (random.nextInt(3) == 0) continue;
			int n2 = 2 + (random.nextInt(4) == 0 ? 0 : 1);
			fill(i2, n2, i3, i2, 3, i3, WET);
		}
	}
	fill(0, 1, 0, 0, 1, 7, BRICK);
	fill(7, 1, 0, 7, 1, 7, BRICK);
	fill(1, 1, 0, 6, 1, 0, BRICK);
	fill(1, 1, 7, 6, 1, 7, BRICK);
	fill(0, 2, 0, 0, 2, 7, DARK);
	fill(7, 2, 0, 7, 2, 7, DARK);
	fill(1, 2, 0, 6, 2, 0, DARK);
	fill(1, 2, 7, 6, 2, 7, DARK);
	fill(0, 3, 0, 0, 3, 7, BRICK);
	fill(7, 3, 0, 7, 3, 7, BRICK);
	fill(1, 3, 0, 6, 3, 0, BRICK);
	fill(1, 3, 7, 6, 3, 7, BRICK);
	fill(0, 1, 3, 0, 2, 4, DARK);
	fill(7, 1, 3, 7, 2, 4, DARK);
	fill(3, 1, 0, 4, 2, 0, DARK);
	fill(3, 1, 7, 4, 2, 7, DARK);
	if (k->c[3]) {
		carve(3, 1, 0, 4, 2, 0);
	}
}

void Room::simple(Random& random) {
	bool bl;
	if (k->a / 25 > 0) {
		floor_(0, 0, k->c[0]);
	}
	if (k->b[1] == NULL) {
		cover(1, 4, 1, 6, 4, 6, ROUGH);
	}
	bl = n != 0 && random.nextBoolean() && !k->c[0] && !k->c[1] && k->ways() > 1;
	if (n == 0) {
		fill(0, 1, 0, 2, 1, 2, BRICK);
		fill(0, 3, 0, 2, 3, 2, BRICK);
		fill(0, 2, 0, 0, 2, 2, ROUGH);
		fill(1, 2, 0, 2, 2, 0, ROUGH);
		put(LAMP, 1, 2, 1);
		fill(5, 1, 0, 7, 1, 2, BRICK);
		fill(5, 3, 0, 7, 3, 2, BRICK);
		fill(7, 2, 0, 7, 2, 2, ROUGH);
		fill(5, 2, 0, 6, 2, 0, ROUGH);
		put(LAMP, 6, 2, 1);
		fill(0, 1, 5, 2, 1, 7, BRICK);
		fill(0, 3, 5, 2, 3, 7, BRICK);
		fill(0, 2, 5, 0, 2, 7, ROUGH);
		fill(1, 2, 7, 2, 2, 7, ROUGH);
		put(LAMP, 1, 2, 6);
		fill(5, 1, 5, 7, 1, 7, BRICK);
		fill(5, 3, 5, 7, 3, 7, BRICK);
		fill(7, 2, 5, 7, 2, 7, ROUGH);
		fill(5, 2, 7, 6, 2, 7, ROUGH);
		put(LAMP, 6, 2, 6);
		if (k->c[3]) {
			fill(3, 3, 0, 4, 3, 0, BRICK);
		} else {
			fill(3, 3, 0, 4, 3, 1, BRICK);
			fill(3, 2, 0, 4, 2, 0, ROUGH);
			fill(3, 1, 0, 4, 1, 1, BRICK);
		}
		if (k->c[2]) {
			fill(3, 3, 7, 4, 3, 7, BRICK);
		} else {
			fill(3, 3, 6, 4, 3, 7, BRICK);
			fill(3, 2, 7, 4, 2, 7, ROUGH);
			fill(3, 1, 6, 4, 1, 7, BRICK);
		}
		if (k->c[4]) {
			fill(0, 3, 3, 0, 3, 4, BRICK);
		} else {
			fill(0, 3, 3, 1, 3, 4, BRICK);
			fill(0, 2, 3, 0, 2, 4, ROUGH);
			fill(0, 1, 3, 1, 1, 4, BRICK);
		}
		if (k->c[5]) {
			fill(7, 3, 3, 7, 3, 4, BRICK);
		} else {
			fill(6, 3, 3, 7, 3, 4, BRICK);
			fill(7, 2, 3, 7, 2, 4, ROUGH);
			fill(6, 1, 3, 7, 1, 4, BRICK);
		}
	} else if (n == 1) {
		fill(2, 1, 2, 2, 3, 2, BRICK);
		fill(2, 1, 5, 2, 3, 5, BRICK);
		fill(5, 1, 5, 5, 3, 5, BRICK);
		fill(5, 1, 2, 5, 3, 2, BRICK);
		put(LAMP, 2, 2, 2);
		put(LAMP, 2, 2, 5);
		put(LAMP, 5, 2, 5);
		put(LAMP, 5, 2, 2);
		fill(0, 1, 0, 1, 3, 0, BRICK);
		fill(0, 1, 1, 0, 3, 1, BRICK);
		fill(0, 1, 7, 1, 3, 7, BRICK);
		fill(0, 1, 6, 0, 3, 6, BRICK);
		fill(6, 1, 7, 7, 3, 7, BRICK);
		fill(7, 1, 6, 7, 3, 6, BRICK);
		fill(6, 1, 0, 7, 3, 0, BRICK);
		fill(7, 1, 1, 7, 3, 1, BRICK);
		put(ROUGH, 1, 2, 0);
		put(ROUGH, 0, 2, 1);
		put(ROUGH, 1, 2, 7);
		put(ROUGH, 0, 2, 6);
		put(ROUGH, 6, 2, 7);
		put(ROUGH, 7, 2, 6);
		put(ROUGH, 6, 2, 0);
		put(ROUGH, 7, 2, 1);
		if (!k->c[3]) {
			fill(1, 3, 0, 6, 3, 0, BRICK);
			fill(1, 2, 0, 6, 2, 0, ROUGH);
			fill(1, 1, 0, 6, 1, 0, BRICK);
		}
		if (!k->c[2]) {
			fill(1, 3, 7, 6, 3, 7, BRICK);
			fill(1, 2, 7, 6, 2, 7, ROUGH);
			fill(1, 1, 7, 6, 1, 7, BRICK);
		}
		if (!k->c[4]) {
			fill(0, 3, 1, 0, 3, 6, BRICK);
			fill(0, 2, 1, 0, 2, 6, ROUGH);
			fill(0, 1, 1, 0, 1, 6, BRICK);
		}
		if (!k->c[5]) {
			fill(7, 3, 1, 7, 3, 6, BRICK);
			fill(7, 2, 1, 7, 2, 6, ROUGH);
			fill(7, 1, 1, 7, 1, 6, BRICK);
		}
	} else if (n == 2) {
		fill(0, 1, 0, 0, 1, 7, BRICK);
		fill(7, 1, 0, 7, 1, 7, BRICK);
		fill(1, 1, 0, 6, 1, 0, BRICK);
		fill(1, 1, 7, 6, 1, 7, BRICK);
		fill(0, 2, 0, 0, 2, 7, DARK);
		fill(7, 2, 0, 7, 2, 7, DARK);
		fill(1, 2, 0, 6, 2, 0, DARK);
		fill(1, 2, 7, 6, 2, 7, DARK);
		fill(0, 3, 0, 0, 3, 7, BRICK);
		fill(7, 3, 0, 7, 3, 7, BRICK);
		fill(1, 3, 0, 6, 3, 0, BRICK);
		fill(1, 3, 7, 6, 3, 7, BRICK);
		fill(0, 1, 3, 0, 2, 4, DARK);
		fill(7, 1, 3, 7, 2, 4, DARK);
		fill(3, 1, 0, 4, 2, 0, DARK);
		fill(3, 1, 7, 4, 2, 7, DARK);
		if (k->c[3]) {
			carve(3, 1, 0, 4, 2, 0);
		}
		if (k->c[2]) {
			carve(3, 1, 7, 4, 2, 7);
		}
		if (k->c[4]) {
			carve(0, 1, 3, 0, 2, 4);
		}
		if (k->c[5]) {
			carve(7, 1, 3, 7, 2, 4);
		}
	}
	if (bl) {
		fill(3, 1, 3, 4, 1, 4, BRICK);
		fill(3, 2, 3, 4, 2, 4, ROUGH);
		fill(3, 3, 3, 4, 3, 4, BRICK);
	}
}

void Room::entry(Random& random) {
	fill(0, 3, 0, 2, 3, 7, BRICK);
	fill(5, 3, 0, 7, 3, 7, BRICK);
	fill(0, 2, 0, 1, 2, 7, BRICK);
	fill(6, 2, 0, 7, 2, 7, BRICK);
	fill(0, 1, 0, 0, 1, 7, BRICK);
	fill(7, 1, 0, 7, 1, 7, BRICK);
	fill(0, 1, 7, 7, 3, 7, BRICK);
	fill(1, 1, 0, 2, 3, 0, BRICK);
	fill(5, 1, 0, 6, 3, 0, BRICK);
	if (k->c[2]) {
		carve(3, 1, 7, 4, 2, 7);
	}
	if (k->c[4]) {
		carve(0, 1, 3, 1, 2, 4);
	}
	if (k->c[5]) {
		carve(6, 1, 3, 7, 2, 4);
	}
}

void Room::floor_(int n2, int n3, bool bl) {
	if (bl) {
		fill(n2 + 0, 0, n3 + 0, n2 + 2, 0, n3 + 8 - 1, ROUGH);
		fill(n2 + 5, 0, n3 + 0, n2 + 8 - 1, 0, n3 + 8 - 1, ROUGH);
		fill(n2 + 3, 0, n3 + 0, n2 + 4, 0, n3 + 2, ROUGH);
		fill(n2 + 3, 0, n3 + 5, n2 + 4, 0, n3 + 8 - 1, ROUGH);
		fill(n2 + 3, 0, n3 + 2, n2 + 4, 0, n3 + 2, BRICK);
		fill(n2 + 3, 0, n3 + 5, n2 + 4, 0, n3 + 5, BRICK);
		fill(n2 + 2, 0, n3 + 3, n2 + 2, 0, n3 + 4, BRICK);
		fill(n2 + 5, 0, n3 + 3, n2 + 5, 0, n3 + 4, BRICK);
	} else {
		fill(n2 + 0, 0, n3 + 0, n2 + 8 - 1, 0, n3 + 8 - 1, ROUGH);
	}
}

void Room::wing(bool bl, int n2) {
	int n3 = 24;
	if (touches(n2, 0, n2 + 23, 20)) {
		int n4;
		int n5;
		fill(n2 + 0, 0, 0, n2 + 24, 0, 20, ROUGH);
		carve(n2 + 0, 1, 0, n2 + 24, 10, 20);
		for (n5 = 0; n5 < 4; ++n5) {
			fill(n2 + n5, n5 + 1, n5, n2 + n5, n5 + 1, 20, BRICK);
			fill(n2 + n5 + 7, n5 + 5, n5 + 7, n2 + n5 + 7, n5 + 5, 20, BRICK);
			fill(n2 + 17 - n5, n5 + 5, n5 + 7, n2 + 17 - n5, n5 + 5, 20, BRICK);
			fill(n2 + 24 - n5, n5 + 1, n5, n2 + 24 - n5, n5 + 1, 20, BRICK);
			fill(n2 + n5 + 1, n5 + 1, n5, n2 + 23 - n5, n5 + 1, n5, BRICK);
			fill(n2 + n5 + 8, n5 + 5, n5 + 7, n2 + 16 - n5, n5 + 5, n5 + 7, BRICK);
		}
		fill(n2 + 4, 4, 4, n2 + 6, 4, 20, ROUGH);
		fill(n2 + 7, 4, 4, n2 + 17, 4, 6, ROUGH);
		fill(n2 + 18, 4, 4, n2 + 20, 4, 20, ROUGH);
		fill(n2 + 11, 8, 11, n2 + 13, 8, 20, ROUGH);
		put(BRICK, n2 + 12, 9, 12);
		put(BRICK, n2 + 12, 9, 15);
		put(BRICK, n2 + 12, 9, 18);
		n5 = n2 + (bl ? 19 : 5);
		int n6 = n2 + (bl ? 5 : 19);
		for (n4 = 20; n4 >= 5; n4 -= 3) {
			put(BRICK, n5, 5, n4);
		}
		for (n4 = 19; n4 >= 7; n4 -= 3) {
			put(BRICK, n6, 5, n4);
		}
		for (n4 = 0; n4 < 4; ++n4) {
			int n7 = bl ? n2 + (24 - (17 - n4 * 3)) : n2 + 17 - n4 * 3;
			put(BRICK, n7, 5, 5);
		}
		put(BRICK, n6, 5, 5);
		fill(n2 + 11, 1, 12, n2 + 13, 7, 12, ROUGH);
		fill(n2 + 12, 1, 11, n2 + 12, 7, 13, ROUGH);
	}
}

void Room::outsideB() {
	if (touches(22, 5, 35, 17)) {
		carve(25, 0, 0, 32, 8, 20);
		for (int i2 = 0; i2 < 4; ++i2) {
			fill(24, 2, 5 + i2 * 4, 24, 4, 5 + i2 * 4, BRICK);
			fill(22, 4, 5 + i2 * 4, 23, 4, 5 + i2 * 4, BRICK);
			put(BRICK, 25, 5, 5 + i2 * 4);
			put(BRICK, 26, 6, 5 + i2 * 4);
			put(LAMP, 26, 5, 5 + i2 * 4);
			fill(33, 2, 5 + i2 * 4, 33, 4, 5 + i2 * 4, BRICK);
			fill(34, 4, 5 + i2 * 4, 35, 4, 5 + i2 * 4, BRICK);
			put(BRICK, 32, 5, 5 + i2 * 4);
			put(BRICK, 31, 6, 5 + i2 * 4);
			put(LAMP, 31, 5, 5 + i2 * 4);
			fill(27, 6, 5 + i2 * 4, 30, 6, 5 + i2 * 4, ROUGH);
		}
	}
}

void Room::outsideC() {
	if (touches(15, 20, 42, 21)) {
		int n2;
		fill(15, 0, 21, 42, 0, 21, ROUGH);
		carve(26, 1, 21, 31, 3, 21);
		fill(21, 12, 21, 36, 12, 21, ROUGH);
		fill(17, 11, 21, 40, 11, 21, ROUGH);
		fill(16, 10, 21, 41, 10, 21, ROUGH);
		fill(15, 7, 21, 42, 9, 21, ROUGH);
		fill(16, 6, 21, 41, 6, 21, ROUGH);
		fill(17, 5, 21, 40, 5, 21, ROUGH);
		fill(21, 4, 21, 36, 4, 21, ROUGH);
		fill(22, 3, 21, 26, 3, 21, ROUGH);
		fill(31, 3, 21, 35, 3, 21, ROUGH);
		fill(23, 2, 21, 25, 2, 21, ROUGH);
		fill(32, 2, 21, 34, 2, 21, ROUGH);
		fill(28, 4, 20, 29, 4, 21, BRICK);
		put(BRICK, 27, 3, 21);
		put(BRICK, 30, 3, 21);
		put(BRICK, 26, 2, 21);
		put(BRICK, 31, 2, 21);
		put(BRICK, 25, 1, 21);
		put(BRICK, 32, 1, 21);
		for (n2 = 0; n2 < 7; ++n2) {
			put(DARK, 28 - n2, 6 + n2, 21);
			put(DARK, 29 + n2, 6 + n2, 21);
		}
		for (n2 = 0; n2 < 4; ++n2) {
			put(DARK, 28 - n2, 9 + n2, 21);
			put(DARK, 29 + n2, 9 + n2, 21);
		}
		put(DARK, 28, 12, 21);
		put(DARK, 29, 12, 21);
		for (n2 = 0; n2 < 3; ++n2) {
			put(DARK, 22 - n2 * 2, 8, 21);
			put(DARK, 22 - n2 * 2, 9, 21);
			put(DARK, 35 + n2 * 2, 8, 21);
			put(DARK, 35 + n2 * 2, 9, 21);
		}
		carve(15, 13, 21, 42, 15, 21);
		carve(15, 1, 21, 15, 6, 21);
		carve(16, 1, 21, 16, 5, 21);
		carve(17, 1, 21, 20, 4, 21);
		carve(21, 1, 21, 21, 3, 21);
		carve(22, 1, 21, 22, 2, 21);
		carve(23, 1, 21, 24, 1, 21);
		carve(42, 1, 21, 42, 6, 21);
		carve(41, 1, 21, 41, 5, 21);
		carve(37, 1, 21, 40, 4, 21);
		carve(36, 1, 21, 36, 3, 21);
		carve(33, 1, 21, 34, 1, 21);
		carve(35, 1, 21, 35, 2, 21);
	}
}

void Room::outsideD() {
	if (touches(21, 21, 36, 36)) {
		fill(21, 0, 22, 36, 0, 36, ROUGH);
		carve(21, 1, 22, 36, 23, 36);
		for (int i2 = 0; i2 < 4; ++i2) {
			fill(21 + i2, 13 + i2, 21 + i2, 36 - i2, 13 + i2, 21 + i2, BRICK);
			fill(21 + i2, 13 + i2, 36 - i2, 36 - i2, 13 + i2, 36 - i2, BRICK);
			fill(21 + i2, 13 + i2, 22 + i2, 21 + i2, 13 + i2, 35 - i2, BRICK);
			fill(36 - i2, 13 + i2, 22 + i2, 36 - i2, 13 + i2, 35 - i2, BRICK);
		}
		fill(25, 16, 25, 32, 16, 32, ROUGH);
		fill(25, 17, 25, 25, 19, 25, BRICK);
		fill(32, 17, 25, 32, 19, 25, BRICK);
		fill(25, 17, 32, 25, 19, 32, BRICK);
		fill(32, 17, 32, 32, 19, 32, BRICK);
		put(BRICK, 26, 20, 26);
		put(BRICK, 27, 21, 27);
		put(LAMP, 27, 20, 27);
		put(BRICK, 26, 20, 31);
		put(BRICK, 27, 21, 30);
		put(LAMP, 27, 20, 30);
		put(BRICK, 31, 20, 31);
		put(BRICK, 30, 21, 30);
		put(LAMP, 30, 20, 30);
		put(BRICK, 31, 20, 26);
		put(BRICK, 30, 21, 27);
		put(LAMP, 30, 20, 27);
		fill(28, 21, 27, 29, 21, 27, ROUGH);
		fill(27, 21, 28, 27, 21, 29, ROUGH);
		fill(28, 21, 30, 29, 21, 30, ROUGH);
		fill(30, 21, 28, 30, 21, 29, ROUGH);
	}
}

void Room::outsideE() {
	int n2;
	if (touches(0, 21, 6, 58)) {
		fill(0, 0, 21, 6, 0, 57, ROUGH);
		carve(0, 1, 21, 6, 7, 57);
		fill(4, 4, 21, 6, 4, 53, ROUGH);
		for (n2 = 0; n2 < 4; ++n2) {
			fill(n2, n2 + 1, 21, n2, n2 + 1, 57 - n2, BRICK);
		}
		for (n2 = 23; n2 < 53; n2 += 3) {
			put(BRICK, 5, 5, n2);
		}
		put(BRICK, 5, 5, 52);
		for (n2 = 0; n2 < 4; ++n2) {
			fill(n2, n2 + 1, 21, n2, n2 + 1, 57 - n2, BRICK);
		}
		fill(4, 1, 52, 6, 3, 52, ROUGH);
		fill(5, 1, 51, 5, 3, 53, ROUGH);
	}
	if (touches(51, 21, 58, 58)) {
		fill(51, 0, 21, 57, 0, 57, ROUGH);
		carve(51, 1, 21, 57, 7, 57);
		fill(51, 4, 21, 53, 4, 53, ROUGH);
		for (n2 = 0; n2 < 4; ++n2) {
			fill(57 - n2, n2 + 1, 21, 57 - n2, n2 + 1, 57 - n2, BRICK);
		}
		for (n2 = 23; n2 < 53; n2 += 3) {
			put(BRICK, 52, 5, n2);
		}
		put(BRICK, 52, 5, 52);
		fill(51, 1, 52, 53, 3, 52, ROUGH);
		fill(52, 1, 51, 52, 3, 53, ROUGH);
	}
	if (touches(0, 51, 57, 57)) {
		fill(7, 0, 51, 50, 0, 57, ROUGH);
		carve(7, 1, 51, 50, 10, 57);
		for (n2 = 0; n2 < 4; ++n2) {
			fill(n2 + 1, n2 + 1, 57 - n2, 56 - n2, n2 + 1, 57 - n2, BRICK);
		}
	}
}

void Room::outsideF() {
	int n2;
	if (touches(7, 21, 13, 50)) {
		fill(7, 0, 21, 13, 0, 50, ROUGH);
		carve(7, 1, 21, 13, 10, 50);
		fill(11, 8, 21, 13, 8, 53, ROUGH);
		for (n2 = 0; n2 < 4; ++n2) {
			fill(n2 + 7, n2 + 5, 21, n2 + 7, n2 + 5, 54, BRICK);
		}
		for (n2 = 21; n2 <= 45; n2 += 3) {
			put(BRICK, 12, 9, n2);
		}
	}
	if (touches(44, 21, 50, 54)) {
		fill(44, 0, 21, 50, 0, 50, ROUGH);
		carve(44, 1, 21, 50, 10, 50);
		fill(44, 8, 21, 46, 8, 53, ROUGH);
		for (n2 = 0; n2 < 4; ++n2) {
			fill(50 - n2, n2 + 5, 21, 50 - n2, n2 + 5, 54, BRICK);
		}
		for (n2 = 21; n2 <= 45; n2 += 3) {
			put(BRICK, 45, 9, n2);
		}
	}
	if (touches(8, 44, 49, 54)) {
		fill(14, 0, 44, 43, 0, 50, ROUGH);
		carve(14, 1, 44, 43, 10, 50);
		for (n2 = 12; n2 <= 45; n2 += 3) {
			put(BRICK, n2, 9, 45);
			put(BRICK, n2, 9, 52);
			if (n2 != 12 && n2 != 18 && n2 != 24 && n2 != 33 && n2 != 39 && n2 != 45) continue;
			put(BRICK, n2, 9, 47);
			put(BRICK, n2, 9, 50);
			put(BRICK, n2, 10, 45);
			put(BRICK, n2, 10, 46);
			put(BRICK, n2, 10, 51);
			put(BRICK, n2, 10, 52);
			put(BRICK, n2, 11, 47);
			put(BRICK, n2, 11, 50);
			put(BRICK, n2, 12, 48);
			put(BRICK, n2, 12, 49);
		}
		for (n2 = 0; n2 < 3; ++n2) {
			fill(8 + n2, 5 + n2, 54, 49 - n2, 5 + n2, 54, ROUGH);
		}
		fill(11, 8, 54, 46, 8, 54, BRICK);
		fill(14, 8, 44, 43, 8, 53, ROUGH);
	}
}

void Room::outsideG() {
	int n2;
	if (touches(14, 21, 20, 43)) {
		fill(14, 0, 21, 20, 0, 43, ROUGH);
		carve(14, 1, 22, 20, 14, 43);
		fill(18, 12, 22, 20, 12, 39, ROUGH);
		fill(18, 12, 21, 20, 12, 21, BRICK);
		for (n2 = 0; n2 < 4; ++n2) {
			fill(n2 + 14, n2 + 9, 21, n2 + 14, n2 + 9, 43 - n2, BRICK);
		}
		for (n2 = 23; n2 <= 39; n2 += 3) {
			put(BRICK, 19, 13, n2);
		}
	}
	if (touches(37, 21, 43, 43)) {
		fill(37, 0, 21, 43, 0, 43, ROUGH);
		carve(37, 1, 22, 43, 14, 43);
		fill(37, 12, 22, 39, 12, 39, ROUGH);
		fill(37, 12, 21, 39, 12, 21, BRICK);
		for (n2 = 0; n2 < 4; ++n2) {
			fill(43 - n2, n2 + 9, 21, 43 - n2, n2 + 9, 43 - n2, BRICK);
		}
		for (n2 = 23; n2 <= 39; n2 += 3) {
			put(BRICK, 38, 13, n2);
		}
	}
	if (touches(15, 37, 42, 43)) {
		fill(21, 0, 37, 36, 0, 43, ROUGH);
		carve(21, 1, 37, 36, 14, 43);
		fill(21, 12, 37, 36, 12, 39, ROUGH);
		for (n2 = 0; n2 < 4; ++n2) {
			fill(15 + n2, n2 + 9, 43 - n2, 42 - n2, n2 + 9, 43 - n2, BRICK);
		}
		for (n2 = 21; n2 <= 36; n2 += 3) {
			put(BRICK, n2, 13, 38);
		}
	}
}

/** The whole of it: which cells are open to which, and what stands in them. */
class Monument {
public:
	Monument(Level* level, int x, int z, unsigned seed): r(seed) {
		main.level = level; main.dir = 2 + r.nextInt(4); main.k = NULL; main.n = 0;
		main.x0 = x; main.z0 = z; main.x1 = x + 57; main.z1 = z + 57; main.y0 = 39;
		maze();
		in->d = true;
		add(&Room::entry, in, 1, 1);
		add(&Room::coreRoom, core, 2, 2);
		for (unsigned i = 0; i < order.size(); ++i) {
			Node* v = order[i];
			if (v->d || v->a >= 75) continue;
			if (v->free(EAST) && v->free(UP) && v->b[EAST]->free(UP)) { v->d = v->b[EAST]->d = v->b[UP]->d = v->b[EAST]->b[UP]->d = true; add(&Room::doubleXY, v, 2, 1); }
			else if (v->free(NORTH) && v->free(UP) && v->b[NORTH]->free(UP)) { v->d = v->b[NORTH]->d = v->b[UP]->d = v->b[NORTH]->b[UP]->d = true; add(&Room::doubleYZ, v, 1, 2); }
			else if (v->free(NORTH)) { v->d = v->b[NORTH]->d = true; add(&Room::doubleZ, v, 1, 2); }
			else if (v->free(EAST)) { v->d = v->b[EAST]->d = true; add(&Room::doubleX, v, 2, 1); }
			else if (v->free(UP)) { v->d = v->b[UP]->d = true; add(&Room::doubleY, v, 1, 1); }
			else if (!v->c[WEST] && !v->c[EAST] && !v->c[NORTH] && !v->c[SOUTH] && !v->c[UP]) { v->d = true; add(&Room::simpleTop, v, 1, 1); }
			else { v->d = true; add(&Room::simple, v, 1, 1); rooms.back().n = r.nextInt(3); }
		}
		const int turn = r.nextInt();
		box(&Room::wingRoom, 1, 1, 23, 21, 1, turn & 1);
		box(&Room::wingRoom, 34, 1, 56, 21, 1, (turn + 1) & 1);
		box(&Room::penthouse, 22, 22, 35, 35, 13, 0);
	}
	void build(const Clip& clip) {
		main.clip = clip;
		main.carve(0, 0, 0, 58, 25, 58);
		main.wing(false, 0);
		main.wing(true, 33);
		main.outsideB(); main.outsideC(); main.outsideD(); main.outsideE(); main.outsideF(); main.outsideG();
		// what it stands on: pillars round the edge, down to the sea bed
		for (int i = 0; i < 7; ++i) for (int j = 0; j < 7; j += i == 0 || i == 6 ? 1 : 6) {
			if (j == 0 && i == 3) j = 6;
			for (int a = 0; a < 4; ++a) for (int b = 0; b < 4; ++b) { main.put(BRICK, i * 9 + a, 0, j * 9 + b); main.down(BRICK, i * 9 + a, -1, j * 9 + b); }
			if (i == 3 && j == 6) break;
		}
		for (int i = 0; i < 5; ++i) {
			main.carve(-1 - i, i * 2, -1 - i, -1 - i, 23, 58 + i);
			main.carve(58 + i, i * 2, -1 - i, 58 + i, 23, 58 + i);
			main.carve(-i, i * 2, -1 - i, 57 + i, 23, -1 - i);
			main.carve(-i, i * 2, 58 + i, 57 + i, 23, 58 + i);
		}
		for (unsigned i = 0; i < rooms.size(); ++i) {
			Room& q = rooms[i];
			if (q.x1 < clip.x0 || q.x0 > clip.x1 || q.z1 < clip.z0 || q.z0 > clip.z1) continue;
			q.clip = clip;
			Random random(q.x0 * 341 + q.z0 * 132 + q.y0); // the same whichever part of the room is being built
			(q.*q.what)(random);
		}
	}
private:
	Random r;
	Room main;
	Node cells[75], extra[3];
	Node *in, *core;
	std::vector<Node*> order;
	std::vector<Room> rooms;

	static int at(int x, int y, int z) { return y * 25 + z * 5 + x; }
	void maze() {
		for (int i = 0; i < 75; ++i) {
			const int x = i % 5, y = i / 25, z = i / 5 % 5;
			if (y < 2 ? z < 4 : x > 0 && x < 4 && z < 2) cells[i].a = i;
		}
		in = &cells[at(2, 0, 0)];
		static const int S[6][3] = { { 0, -1, 0 }, { 0, 1, 0 }, { 0, 0, -1 }, { 0, 0, 1 }, { -1, 0, 0 }, { 1, 0, 0 } };
		for (int x = 0; x < 5; ++x) for (int z = 0; z < 5; ++z) for (int y = 0; y < 3; ++y) {
			Node& me = cells[at(x, y, z)];
			if (me.a < 0) continue;
			for (int f = 0; f < 6; ++f) {
				const int nx = x + S[f][0], ny = y + S[f][1], nz = z + S[f][2];
				if (nx < 0 || nx > 4 || nz < 0 || nz > 4 || ny < 0 || ny > 2 || cells[at(nx, ny, nz)].a < 0) continue;
				me.join(nz == z ? f : f ^ 1, &cells[at(nx, ny, nz)]);
			}
		}
		for (int i = 0; i < 3; ++i) extra[i].a = i == 0 ? 1003 : 1000 + i;
		cells[at(2, 2, 0)].join(UP, &extra[0]);
		cells[at(0, 1, 0)].join(SOUTH, &extra[1]);
		cells[at(4, 1, 0)].join(SOUTH, &extra[2]);
		for (int i = 0; i < 3; ++i) extra[i].d = true;
		in->e = true;
		core = &cells[at(r.nextInt(4), 0, 2)];
		Node *e = core->b[EAST], *n = core->b[NORTH], *en = e->b[NORTH];
		core->d = e->d = n->d = en->d = core->b[UP]->d = e->b[UP]->d = n->b[UP]->d = en->b[UP]->d = true;
		for (int i = 0; i < 75; ++i) if (cells[i].a >= 0) { cells[i].open(); order.push_back(&cells[i]); }
		extra[0].open();
		for (int i = (int)order.size(); i > 1; --i) std::swap(order[i - 1], order[r.nextInt(i)]);
		// walls go up wherever both sides can still find the way out
		int mark = 1;
		for (unsigned i = 0; i < order.size(); ++i) {
			Node* v = order[i];
			for (int shut = 0, tries = 0; shut < 2 && tries < 5; ++tries) {
				const int f = r.nextInt(6);
				if (!v->c[f]) continue;
				v->c[f] = v->b[f]->c[f ^ 1] = false;
				if (v->leadsOut(mark++) && v->b[f]->leadsOut(mark++)) { ++shut; continue; }
				v->c[f] = v->b[f]->c[f ^ 1] = true;
			}
		}
	}
	void add(void (Room::*what)(Random&), Node* v, int across, int deep) {
		Room q = main;
		q.what = what; q.k = v; q.n = 0;
		const int x = v->a % 5, z = v->a / 5 % 5, w = across * 8 - 1, l = deep * 8 - 1;
		switch (main.dir) {
			case NORTH: q.x0 = x * 8; q.z0 = -(z + deep) * 8 + 1; break;
			case SOUTH: q.x0 = x * 8; q.z0 = z * 8; break;
			case WEST:  q.x0 = -(z + deep) * 8 + 1; q.z0 = x * 8; break;
			default:    q.x0 = z * 8; q.z0 = x * 8;
		}
		const bool straight = main.dir == NORTH || main.dir == SOUTH;
		q.x0 += main.wx(9, 22); q.z0 += main.wz(9, 22); q.y0 = 39 + v->a / 25 * 4;
		q.x1 = q.x0 + (straight ? w : l); q.z1 = q.z0 + (straight ? l : w);
		rooms.push_back(q);
	}
	void box(void (Room::*what)(Random&), int a, int b, int c, int d, int y, int n) {
		Room q = main;
		q.what = what; q.k = NULL; q.n = n; q.y0 = 39 + y;
		q.x0 = Mth::Min(main.wx(a, b), main.wx(c, d)); q.x1 = Mth::Max(main.wx(a, b), main.wx(c, d));
		q.z0 = Mth::Min(main.wz(a, b), main.wz(c, d)); q.z1 = Mth::Max(main.wz(a, b), main.wz(c, d));
		rooms.push_back(q);
	}
};

void monument(Level* level, int x, int z, unsigned seed, const Clip& clip) {
	Monument* m = new Monument(level, x, z, seed);
	m->build(clip);
	delete m;
}

}
