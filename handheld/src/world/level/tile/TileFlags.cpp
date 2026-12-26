#include "TileFlags.h"
#include "Tile.h"
#include "../Level.h"
#include "../material/Material.h"

unsigned char TileFlags::of[256];
bool TileFlags::ready = false;

void TileFlags::init(Level* level) {
	std::vector<AABB> found;
	const int x = 8, y = 64, z = 8;
	const AABB around(x - 1.0f, y - 1.0f, z - 1.0f, x + 2.0f, y + 2.0f, z + 2.0f);
	for (int id = 0; id < 256; ++id) {
		Tile* t = Tile::tiles[id];
		of[id] = 0;
		if (!t) continue;
		int f = EXISTS;
		if (t->material->isLiquid()) f |= LIQUID;
		if (t->isSolidRender()) f |= SOLID;
		if (t->isCubeShaped()) {
			f |= CUBE;
			found.clear();
			t->addAABBs(level, x, y, z, &around, found);
			if (found.size() == 1) {
				const AABB& b = found[0];
				if (b.x0 == x && b.y0 == y && b.z0 == z && b.x1 == x + 1 && b.y1 == y + 1 && b.z1 == z + 1) f |= FULL_BOX;
			}
		}
		of[id] = (unsigned char)f;
	}
	ready = true;
}
