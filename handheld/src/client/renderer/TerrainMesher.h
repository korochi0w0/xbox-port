#ifndef NET_MINECRAFT_CLIENT_RENDERER__TerrainMesher_H__
#define NET_MINECRAFT_CLIENT_RENDERER__TerrainMesher_H__
#include <vector>
#include "RenderChunk.h"
#include "gles.h"
class Chunk;

/// 16 bytes where the game's own vertex takes 24
struct TerrainVertex
{
	static const int POS_SCALE = 1024, UV_SCALE = 32767;
	short x, y, z, pad;     // within the chunk, 1/1024 block
	short u, v;             // 0..32767 across terrain.png
	unsigned color;
};

/**
 * Builds the mesh of one 16x16x16 chunk a layer of blocks at a time, so that the work can
 * be spread over frames. The chunk goes on showing its old mesh until the new one is whole.
 *
 * Quads are sorted by the way they face, after Sodium. Whole groups that face away from
 * the camera are then never sent: the GPU would throw them away, but only after it had
 * read and transformed every vertex.
 */
class TerrainMesher
{
public:
	static const int LAYERS = 3, SLICES = 16;

	TerrainMesher(): target(NULL), slice(0) {}
	/// Drops whatever was being built
	void begin(Chunk* chunk);
	void cancel(Chunk* chunk) { if (target == chunk) target = NULL; }
	Chunk* building() const { return target; }
	/// One layer of blocks; true when the mesh is finished and in place
	bool step();

	/// Draws the groups of a mesh that can face an eye at this place, in blocks from the chunk's corner
	static void draw(const RenderChunk& rc, float ex, float ey, float ez, bool twoSided);
	static bool cullFacings;
	static int quadsDrawn, quadsSkipped; // for the test build
private:
	struct Quad { TerrainVertex v[4]; };
	struct Layer { std::vector<Quad> quads; std::vector<unsigned char> facing; };
	void take(Layer& layer);
	void finish();

	/// Which sides of the section can be seen from which others: a flood fill through what is not solid
	void connect(unsigned char* links);
	unsigned char solid[4096];
	signed char solidId[256];
	int solids;
	Chunk* target;
	int slice;
	bool sawSky, used[LAYERS];
	Layer layers[LAYERS];
	std::vector<Quad> sorted;
};
#endif
