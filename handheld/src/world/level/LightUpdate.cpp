#include "Level.h"
#include "LightUpdate.h"
#include "tile/Tile.h"

namespace {
	enum { X = 17, Z = 7, LEVEL = 27, CELL = (1 << LEVEL) - 1 };
	const int DX[6] = { 0, 0, 0, 0, -1, 1 }, DY[6] = { -1, 1, 0, 0, 0, 0 }, DZ[6] = { 0, 0, -1, 1, 0, 0 };

	/// Looks up chunks, remembering the last one: neighbours are mostly in it too
	struct Land {
		Level* level; bool sky; LevelChunk* c;
		Land(Level* level, bool sky): level(level), sky(sky), c(NULL) {}
		bool go(int x, int z) {
			const int xc = x >> 4, zc = z >> 4;
			if (!c || c->x != xc || c->z != zc) { LevelChunk* n = level->inMemory(xc, zc); if (!n) return false; c = n; }
			return true;
		}
		static int pos(int x, int y, int z) { return (x & 15) << 11 | (z & 15) << 7 | y; }
		int light(int p) const { return sky ? c->skyLight.get(p) : c->blockLight.get(p); }
		void set(int p, int l) { if (sky) c->skyLight.set(p, l); else c->blockLight.set(p, l); }
		int emits(int x, int y, int z) const { return sky ? (y >= c->heightAt(x & 15, z & 15) ? 15 : 0) : Tile::lightEmission[c->tileAt(x & 15, y, z & 15)]; }
		int stops(int x, int y, int z) const { const int b = Tile::lightBlock[c->tileAt(x & 15, y, z & 15)]; return b ? b : 1; }
	};
}

void LightEngine::run() {
	if (!checks[0].empty()) run(false);
	if (!checks[1].empty()) run(true);
}

void LightEngine::run(bool sky) {
	Land at(level, sky), to(level, sky);
	removed.clear(); added.clear(); lamps.clear();
	Cells& todo = checks[sky];

	for (unsigned i = 0; i < todo.size(); ++i) {
		const unsigned cell = todo[i];
		const int x = cell >> X & 1023, z = cell >> Z & 1023, y = cell & 127;
		if (!at.go(x, z)) continue;
		const int p = Land::pos(x, y, z), old = at.light(p), emit = at.emits(x, y, z), stop = at.stops(x, y, z);
		int target = 0;
		if (emit < 15 && stop < 15) {
			for (int d = 0; d < 6; ++d) {
				const int ny = y + DY[d];
				if (ny < 0 || ny > 127 || !to.go(x + DX[d], z + DZ[d])) continue;
				target = Mth::Max(target, to.light(Land::pos(x + DX[d], ny, z + DZ[d])));
			}
			target -= stop;
		}
		if (emit > target) target = emit;
		if (target == old) continue;
		changed(x, y, z);
		if (target > old) { at.set(p, target); added.push_back(cell); continue; }
		at.set(p, 0);
		removed.push_back(cell | old << LEVEL);
		if (emit) lamps.push_back(cell);
		for (int d = 0; d < 6; ++d) { // what still shines on it comes back in at the end
			const int nx = x + DX[d], nz = z + DZ[d], ny = y + DY[d];
			if (ny >= 0 && ny < 128 && to.go(nx, nz) && to.light(Land::pos(nx, ny, nz)) > 1) added.push_back(nx << X | nz << Z | ny);
		}
	}
	todo.clear();

	for (unsigned i = 0; i < removed.size(); ++i) {
		const unsigned cell = removed[i];
		const int x = cell >> X & 1023, z = cell >> Z & 1023, y = cell & 127, had = cell >> LEVEL;
		for (int d = 0; d < 6; ++d) {
			const int nx = x + DX[d], nz = z + DZ[d], ny = y + DY[d];
			if (ny < 0 || ny > 127 || !to.go(nx, nz)) continue;
			const int p = Land::pos(nx, ny, nz), light = to.light(p);
			if (light == 0) continue;
			const unsigned n = nx << X | nz << Z | ny;
			if (light >= had) { added.push_back(n); continue; }
			to.set(p, 0);
			changed(nx, ny, nz);
			removed.push_back(n | light << LEVEL);
			if (to.emits(nx, ny, nz)) lamps.push_back(n);
		}
	}

	for (unsigned i = 0; i < lamps.size(); ++i) {
		const int x = lamps[i] >> X & 1023, z = lamps[i] >> Z & 1023, y = lamps[i] & 127;
		if (!at.go(x, z)) continue;
		const int p = Land::pos(x, y, z), emit = at.emits(x, y, z);
		if (at.light(p) < emit) { at.set(p, emit); added.push_back(lamps[i]); }
	}

	for (unsigned i = 0; i < added.size(); ++i) {
		const unsigned cell = added[i];
		const int x = cell >> X & 1023, z = cell >> Z & 1023, y = cell & 127;
		if (!at.go(x, z)) continue;
		const int light = at.light(Land::pos(x, y, z));
		if (light < 2) continue;
		for (int d = 0; d < 6; ++d) {
			const int nx = x + DX[d], nz = z + DZ[d], ny = y + DY[d];
			if (ny < 0 || ny > 127 || nx < 0 || nz < 0 || !to.go(nx, nz)) continue;
			const int p = Land::pos(nx, ny, nz), have = to.light(p);
			if (have >= light - 1) continue;
			const int now = light - to.stops(nx, ny, nz);
			if (now <= have) continue;
			to.set(p, now);
			changed(nx, ny, nz);
			if (now > 1) added.push_back(nx << X | nz << Z | ny);
		}
	}
	tellRenderer();
	// a great change should not keep its memory for good
	if (removed.capacity() > 32768) Cells().swap(removed);
	if (added.capacity() > 32768) Cells().swap(added);
	if (todo.capacity() > 32768) Cells().swap(todo);
}

void LightEngine::changed(int x, int y, int z) {
	const int key = (x >> 4) << 9 | (z >> 4) << 3 | y >> 4;
	Box* b = NULL;
	for (int i = (int)boxes.size() - 1; i >= 0 && !b; --i) if (boxes[i].key == key) {
		b = &boxes[i];
		if (i != (int)boxes.size() - 1) { std::swap(boxes[i], boxes.back()); b = &boxes.back(); } // the next one is likely here too
	}
	if (!b) {
		if (boxes.size() >= 48) tellRenderer();
		const Box n = { key, x, y, z, x, y, z };
		boxes.push_back(n);
		return;
	}
	if (x < b->x0) b->x0 = x; if (x > b->x1) b->x1 = x;
	if (y < b->y0) b->y0 = y; if (y > b->y1) b->y1 = y;
	if (z < b->z0) b->z0 = z; if (z > b->z1) b->z1 = z;
}

void LightEngine::tellRenderer() {
	for (unsigned i = 0; i < boxes.size(); ++i) { const Box& b = boxes[i]; level->setTilesDirty(b.x0, b.y0, b.z0, b.x1, b.y1, b.z1); }
	boxes.clear();
}
