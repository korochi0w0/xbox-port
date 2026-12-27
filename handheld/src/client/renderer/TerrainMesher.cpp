#include "TerrainMesher.h"
#include "Chunk.h"
#include "Tesselator.h"
#include "TileRenderer.h"
#include "../../world/level/Region.h"
#include "../../world/level/Level.h"
#include "../../world/level/chunk/LevelChunk.h"
#include "../../world/level/tile/Tile.h"
#include "../../util/Mth.h"
#include <cstring>

bool TerrainMesher::cullFacings = true;
int TerrainMesher::quadsDrawn = 0, TerrainMesher::quadsSkipped = 0;

// Groups: 0 slanted (plants, always drawn), then up, west, east, north, south, down.
enum { ANY, UP, WEST, EAST, NORTH, SOUTH, DOWN };

static inline short toShort(float f) { return (short)Mth::floor(f + 0.5f); }

/// The side a flat, axis-aligned quad faces (counter-clockwise is the front)
static int facingOf(const TerrainVertex* v) {
	const int ax = v[1].x - v[0].x, ay = v[1].y - v[0].y, az = v[1].z - v[0].z;
	const int bx = v[2].x - v[0].x, by = v[2].y - v[0].y, bz = v[2].z - v[0].z;
	if (v[0].x == v[1].x && v[0].x == v[2].x && v[0].x == v[3].x) return (float)ay * bz - (float)az * by > 0 ? EAST : WEST;
	if (v[0].y == v[1].y && v[0].y == v[2].y && v[0].y == v[3].y) return (float)az * bx - (float)ax * bz > 0 ? UP : DOWN;
	if (v[0].z == v[1].z && v[0].z == v[2].z && v[0].z == v[3].z) return (float)ax * by - (float)ay * bx > 0 ? SOUTH : NORTH;
	return ANY;
}

void TerrainMesher::begin(Chunk* chunk) {
	target = chunk;
	slice = 0;
	sawSky = false;
	solids = 0;
	memset(solidId, -1, sizeof(solidId));
	for (int l = 0; l < LAYERS; ++l) { used[l] = false; layers[l].quads.clear(); layers[l].facing.clear(); }
	chunk->setClean(); // a change from here on makes it dirty again, and it is built once more
}

/// Moves what the tesselator holds into a layer
void TerrainMesher::take(Layer& layer) {
	Tesselator& t = Tesselator::instance;
	const int n = t.pendingVertices() / 4;
	const VERTEX* in = t.pending();
	const size_t at = layer.quads.size();
	layer.quads.resize(at + n);
	layer.facing.resize(at + n);
	for (int q = 0; q < n; ++q) {
		TerrainVertex* v = layer.quads[at + q].v;
		for (int i = 0; i < 4; ++i, ++in) {
			v[i].x = toShort(in->x * TerrainVertex::POS_SCALE);
			v[i].y = toShort(in->y * TerrainVertex::POS_SCALE);
			v[i].z = toShort(in->z * TerrainVertex::POS_SCALE);
			v[i].pad = 0;
			v[i].u = toShort(in->u * TerrainVertex::UV_SCALE);
			v[i].v = toShort(in->v * TerrainVertex::UV_SCALE);
			v[i].color = in->color;
		}
		layer.facing[at + q] = (unsigned char)facingOf(v);
	}
}

bool TerrainMesher::step() {
	if (!target) return true;
	Chunk& c = *target;
	const int y = c.y + slice;
	// Looked up afresh every time: between two frames the world may have let go of a chunk
	Region region(c.level, c.x - 1, y - 1, c.z - 1, c.x + c.xs + 1, y + 1, c.z + c.zs + 1);
	unsigned char ids[256], layerOf[256];
	const LevelChunk* land = c.level->inMemory(c.x >> 4, c.z >> 4);
	int wanted = 0;
	for (int z = 0; z < 16; ++z)
		for (int x = 0; x < 16; ++x) {
			const int i = z << 4 | x, id = land ? land->tileAt(x, y, z) : region.getTile(c.x + x, y, c.z + z);
			ids[i] = (unsigned char)id;
			signed char& full = solidId[id & 255];
			if (full < 0) full = id && Tile::tiles[id] && Tile::tiles[id]->isSolidRender();
			solid[slice << 8 | i] = full;
			solids += full;
			if (!id) continue;
			layerOf[i] = (unsigned char)Tile::tiles[id]->getRenderLayer();
			wanted |= 1 << layerOf[i];
		}

	// A full block with full blocks on all sides shows nothing: most of what is under the ground
	if (wanted && slice > 0 && land && y + 1 < 128) {
		const unsigned char* here = solid + (slice << 8), * under = here - 256;
		unsigned char over[256];
		for (int i = 0; i < 256; ++i) {
			over[i] = 0;
			if (!here[i] || !under[i]) continue;
			const int id = land->tileAt(i & 15, y + 1, i >> 4);
			signed char& full = solidId[id];
			if (full < 0) full = id && Tile::tiles[id] && Tile::tiles[id]->isSolidRender();
			over[i] = full;
		}
		for (int z = 1; z < 15; ++z) for (int x = 1; x < 15; ++x) {
			const int i = z << 4 | x;
			if (over[i] && here[i - 1] && here[i + 1] && here[i - 16] && here[i + 16] && Tile::tiles[ids[i]]->isCubeShaped()) ids[i] = 0;
		}
	}

	if (wanted) {
		const bool sky = LevelChunk::touchedSky;
		LevelChunk::touchedSky = false;
		TileRenderer renderer(&region);
		Tesselator& t = Tesselator::instance;
		t.setNativeQuads(true);
		for (int l = 0; l < LAYERS; ++l) {
			if (!(wanted & 1 << l)) continue;
			t.begin();
			t.offset((float)-c.x, (float)-c.y, (float)-c.z);
			for (int i = 0; i < 256; ++i)
				if (ids[i] && layerOf[i] == l && renderer.tesselateInWorld(Tile::tiles[ids[i]], c.x + (i & 15), y, c.z + (i >> 4))) used[l] = true;
			take(layers[l]);
			t.discard();
		}
		t.offset(0, 0, 0);
		t.setNativeQuads(false);
		sawSky = sawSky || LevelChunk::touchedSky;
		LevelChunk::touchedSky = sky;
	}
	if (++slice < SLICES) return false;
	finish();
	return true;
}

void TerrainMesher::connect(unsigned char* links) {
	// fewer than a whole layer of solid blocks can't part two sides
	memset(links, solids < 256 ? 63 : 0, 6);
	if (solids < 256 || solids == 4096) return;
	static unsigned short todo[4096];
	for (int start = 0; start < 4096; ++start) {
		if (solid[start]) continue;
		const int sx = start & 15, sz = start >> 4 & 15, sy = start >> 8;
		if (sx != 0 && sx != 15 && sy != 0 && sy != 15 && sz != 0 && sz != 15) continue; // only what touches a side counts
		int n = 0, faces = 0;
		todo[n++] = start; solid[start] = 1;
		while (n) {
			const int i = todo[--n], x = i & 15, z = i >> 4 & 15, y = i >> 8;
			if (y == 0)  faces |= 1;  else if (!solid[i - 256]) { solid[i - 256] = 1; todo[n++] = i - 256; }
			if (y == 15) faces |= 2;  else if (!solid[i + 256]) { solid[i + 256] = 1; todo[n++] = i + 256; }
			if (z == 0)  faces |= 4;  else if (!solid[i - 16])  { solid[i - 16] = 1;  todo[n++] = i - 16; }
			if (z == 15) faces |= 8;  else if (!solid[i + 16])  { solid[i + 16] = 1;  todo[n++] = i + 16; }
			if (x == 0)  faces |= 16; else if (!solid[i - 1])   { solid[i - 1] = 1;   todo[n++] = i - 1; }
			if (x == 15) faces |= 32; else if (!solid[i + 1])   { solid[i + 1] = 1;   todo[n++] = i + 1; }
		}
		for (int f = 0; f < 6; ++f) if (faces & 1 << f) links[f] |= faces;
	}
}

void TerrainMesher::finish() {
	Chunk& c = *target;
	for (int l = 0; l < LAYERS; ++l) {
		Layer& layer = layers[l];
		const int n = used[l] ? (int)layer.quads.size() : 0;
		RenderChunk rc;
		int start[RenderChunk::FACINGS + 1] = { 0 };
		if (n) {
			// a counting sort by facing
			for (int q = 0; q < n; ++q) ++start[layer.facing[q] + 1];
			for (int f = 0; f < RenderChunk::FACINGS; ++f) { start[f + 1] += start[f]; rc.first[f] = start[f]; rc.nearest[f] = 32767; }
			rc.first[RenderChunk::FACINGS] = n;
			sorted.resize(n);
			for (int q = 0; q < n; ++q) {
				const int f = layer.facing[q];
				const TerrainVertex& v = layer.quads[q].v[0];
				sorted[start[f]++] = layer.quads[q];
				// the plane an eye has to be beyond to see any of the group
				const int plane = f == UP ? v.y : f == DOWN ? -v.y : f == EAST ? v.x : f == WEST ? -v.x : f == SOUTH ? v.z : f == NORTH ? -v.z : -32767;
				if (plane < rc.nearest[f]) rc.nearest[f] = (short)plane;
			}
			rc.vertexCount = n * 4;
		}
		c.setMesh(l, rc, n ? &sorted[0] : NULL, n * sizeof(Quad));
	}
	connect(c.links);
	c.meshDone(sawSky);
	target = NULL;
	// one overgrown chunk should not keep its memory for good
	if (sorted.capacity() > 4096) std::vector<Quad>().swap(sorted);
	for (int l = 0; l < LAYERS; ++l) if (layers[l].quads.capacity() > 4096) std::vector<Quad>().swap(layers[l].quads);
}

void TerrainMesher::draw(const RenderChunk& rc, float ex, float ey, float ez, bool twoSided) {
	if (twoSided || !cullFacings) { glDrawArrays2(GL_QUADS, 0, rc.vertexCount); quadsDrawn += rc.vertexCount / 4; return; }
	const float s = TerrainVertex::POS_SCALE, slack = s * 0.25f;
	const float eye[RenderChunk::FACINGS] = { 0, ey * s, -ex * s, ex * s, -ez * s, ez * s, -ey * s };
	// neighbouring groups go out in one call
	int from = -1;
	for (int f = 0; f <= RenderChunk::FACINGS; ++f) {
		const bool any = f < RenderChunk::FACINGS && rc.first[f + 1] > rc.first[f];
		const bool seen = any && (f == ANY || eye[f] + slack > rc.nearest[f]);
		if (seen && from < 0) from = rc.first[f];
		if (from >= 0 && ((any && !seen) || f == RenderChunk::FACINGS)) {
			const int to = rc.first[f];
			glDrawArrays2(GL_QUADS, from * 4, (to - from) * 4);
			quadsDrawn += to - from;
			from = -1;
		}
		if (any && !seen) quadsSkipped += rc.first[f + 1] - rc.first[f];
	}
}
