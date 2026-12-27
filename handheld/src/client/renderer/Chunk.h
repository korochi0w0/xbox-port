#ifndef NET_MINECRAFT_CLIENT_RENDERER__Chunk_H__
#define NET_MINECRAFT_CLIENT_RENDERER__Chunk_H__

//package net.minecraft.client.renderer;

#include "RenderChunk.h"
#ifdef XBOX
#include "TerrainMesher.h"
#endif
#include "../../world/phys/AABB.h"

class Level;
class Entity;
class Culler;
class Tesselator;

// @note: TileEntity stuff is stripped away
class Chunk
{
    static const int NumLayers = 3;
public:
    Chunk(Level* level_, int x, int y, int z, int size, int lists_, GLuint* ptrBuf = NULL);

    void setPos(int x, int y, int z);

	void rebuild();
	void setDirty();
	void setClean();
	bool isDirty();
	void reset();

    float distanceToSqr(const Entity* player) const;
    float squishedDistanceToSqr(const Entity* player) const;

	//@todo @fix
    int getAllLists(int displayLists[], int p, int layer);
	int getList(int layer);

	RenderChunk& getRenderChunk(int layer);

	bool isEmpty() const { return compiled && _empty; }
    void cull(Culler* culler);

    void renderBB();
	static void resetUpdates();

private:
	void translateToPos();
public:
	Level* level;

	static int updates;// = 0;
#ifdef XBOX
	~Chunk();
	/// Terrain mesh memory in use, all chunks together
	static int meshBytes;
	static int changes; // goes up whenever a section gets or loses its mesh
	static TerrainMesher mesher; // the one chunk being built
	void setMesh(int layer, const RenderChunk& mesh, const void* data, int bytes);
	void meshDone(bool sky) { ++changes; skyLit = sky; compiled = true; }
	bool hasMesh() const { return compiled; }
#endif

	int x, y, z, xs, ys, zs;
	unsigned char links[6]; // from each side (down up north south west east) which others show; all of them until it is built
	unsigned short seenFrom; int seenAt; // for LevelRenderer::cull()
	bool empty[NumLayers];
	int xm, ym, zm;
	float radius;
	AABB bb;

	int id;
	bool visible;
	bool occlusion_visible;
	bool occlusion_querying;
	int occlusion_id;
	bool skyLit;
	bool asleep; // all under the ground and too far to be seen: not built

	RenderChunk renderChunk[NumLayers];
private:
#ifdef XBOX
	void setMeshBytes(int layer, int bytes);
	int layerBytes[NumLayers];
#endif
	Tesselator& t;
	int lists;
	GLuint* vboBuffers;
	bool compiled;
	bool dirty;
    bool _empty;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__Chunk_H__*/
