#include "MapStore.h"
#include "Level.h"
#include "dimension/Dimension.h"
#include "material/Material.h"
#include "storage/LevelStorage.h"
#include "tile/Tile.h"
#include "../entity/player/Player.h"
#include "../../util/Mth.h"
#include <cstdio>
#include <cstring>

static const unsigned FACE_COLOR[1024] = {
#include "MapColors.inl"
};

static MapData* s_maps[4];
static int s_use = 0;

static std::string fileOf(Level* level, int id) {
	char n[32]; sprintf(n, "/map_%d.dat", id);
	return level->getLevelStorage()->folder() + n;
}

static void write(Level* level, MapData* m) {
	if (!m->changed || !level->getLevelStorage()) return;
	FILE* f = fopen(fileOf(level, m->id).c_str(), "wb");
	if (!f) return;
	const int head[4] = { 0x4D415031, m->x, m->z, m->dimension };
	fwrite(head, 4, 4, f);
	fwrite(m->px, 2, MapData::SIZE * MapData::SIZE, f);
	fclose(f);
	m->changed = false;
}

static MapData* room(Level* level) {
	int k = 0;
	for (int i = 0; i < 4; ++i) { if (!s_maps[i]) { s_maps[i] = new MapData(); s_maps[i]->id = -1; s_maps[i]->changed = false; k = i; break; } if (s_maps[i]->used < s_maps[k]->used) k = i; }
	write(level, s_maps[k]);
	return s_maps[k];
}

MapData* MapStore::get(Level* level, int id) {
	if (!level->getLevelStorage() || id < 0) return NULL;
	for (int i = 0; i < 4; ++i) if (s_maps[i] && s_maps[i]->id == id) { s_maps[i]->used = ++s_use; return s_maps[i]; }
	FILE* f = fopen(fileOf(level, id).c_str(), "rb");
	if (!f) return NULL;
	int head[4];
	MapData* m = room(level);
	const bool ok = fread(head, 4, 4, f) == 4 && head[0] == 0x4D415031 && fread(m->px, 2, MapData::SIZE * MapData::SIZE, f) == MapData::SIZE * MapData::SIZE;
	fclose(f);
	if (!ok) { m->id = -1; return NULL; }
	m->id = id; m->x = head[1]; m->z = head[2]; m->dimension = head[3];
	++m->version; m->changed = false; m->used = ++s_use;
	return m;
}

int MapStore::create(Level* level, Player* player) {
	if (!level->getLevelStorage()) return -1;
	int id = 0;
	for (; id < 1000; ++id) {
		bool open = false;
		for (int i = 0; i < 4; ++i) if (s_maps[i] && s_maps[i]->id == id) open = true;
		FILE* f = open ? NULL : fopen(fileOf(level, id).c_str(), "rb");
		if (!f && !open) break;
		if (f) fclose(f);
	}
	MapData* m = room(level);
	const int span = MapData::SIZE * MapData::SCALE;
	m->id = id;
	m->x = Mth::floor(player->x / 64) * 64 + 32 - span / 2; m->z = Mth::floor(player->z / 64) * 64 + 32 - span / 2;
	m->dimension = level->dimension->id;
	memset(m->px, 0, sizeof(m->px));
	++m->version; m->changed = true; m->used = ++s_use;
	for (int i = 0; i < 65; ++i) explore(level, player, id); // what can be seen from here
	write(level, m);
	return id;
}

void MapStore::explore(Level* level, Player* player, int id) {
	MapData* m = get(level, id);
	if (!m || m->dimension != level->dimension->id) return;
	static int step = 0;
	const int R = 32, col = step++ % (2 * R + 1) - R;
	const int cx = Mth::floor((player->x - m->x) / MapData::SCALE), cz = Mth::floor((player->z - m->z) / MapData::SCALE), px = cx + col;
	if (px < 0 || px >= MapData::SIZE) return;
	const bool under = level->dimension->id == Dimension::NETHER; // under a roof: what is level with the player
	int before = -1;
	for (int i = -R - 1; i <= R; ++i) {
		const int pz = cz + i;
		if (pz < 0 || pz >= MapData::SIZE || i * i + col * col > R * R + 2 * R + 1) { before = -1; continue; }
		const int bx = m->x + px * MapData::SCALE + MapData::SCALE / 2, bz = m->z + pz * MapData::SCALE + MapData::SCALE / 2;
		if (!level->hasChunkAt(bx, 64, bz)) { before = -1; continue; }
		int y = under ? Mth::floor(player->y) + 8 : Mth::Min(level->getHeightmap(bx, bz) + 1, 127), t = 0, deep = 0;
		if (under) while (y > 1 && level->getTile(bx, y, bz)) --y;
		for (; y > 0; --y) { t = level->getTile(bx, y, bz); if (t && Tile::tiles[t] && Tile::tiles[t]->getRenderShape() != Tile::SHAPE_INVISIBLE) break; }
		unsigned c = 0;
		int light = 1;
		if (y > 0 && Tile::tiles[t]) {
			const int d = level->getData(bx, y, bz);
			c = FACE_COLOR[Tile::tiles[t]->getTexture(1, d) & 1023];
			const unsigned tint = (unsigned)Tile::tiles[t]->getColor(level, bx, y, bz);
			if ((tint & 0xffffff) != 0xffffff) c = ((c >> 16 & 255) * (tint >> 16 & 255) / 255) << 16 | ((c >> 8 & 255) * (tint >> 8 & 255) / 255) << 8 | (c & 255) * (tint & 255) / 255;
			if (Tile::tiles[t]->material == Material::water) {
				c = 0x3F5FE0;
				while (deep < 12 && y - deep > 0 && level->getMaterial(bx, y - deep, bz) == Material::water) ++deep;
				light = deep < 4 ? 2 : deep < 9 ? 1 : 0;
			} else if (before >= 0) light = y > before ? 2 : y < before ? 0 : 1;
		}
		before = y;
		if (i < -R) continue;
		static const int K[] = { 180, 220, 255 };
		const int r = (c >> 16 & 255) * K[light] / 255, g = (c >> 8 & 255) * K[light] / 255, b = (c & 255) * K[light] / 255;
		unsigned short v = (unsigned short)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3);
		if (!v) v = 0x0841;
		unsigned short& at = m->px[pz * MapData::SIZE + px];
		if (at != v) { at = v; ++m->version; m->changed = true; }
	}
}

void MapStore::save(Level* level) { for (int i = 0; i < 4; ++i) if (s_maps[i] && s_maps[i]->id >= 0) write(level, s_maps[i]); }
void MapStore::forget() { for (int i = 0; i < 4; ++i) if (s_maps[i]) { s_maps[i]->id = -1; s_maps[i]->changed = false; } }
