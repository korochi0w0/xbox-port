#ifndef NET_MINECRAFT_CLIENT_RENDERER__RenderChunk_H__
#define NET_MINECRAFT_CLIENT_RENDERER__RenderChunk_H__

//package net.minecraft.client.renderer;

#include "gles.h"
#include "../../world/phys/Vec3.h"

class RenderChunk
{
public:
	RenderChunk();
	RenderChunk(GLuint vboId_, int vertexCount_);

	GLuint vboId;
	GLsizei vertexCount;
	int id;
	/// Quads sorted by facing: group f is first[f] up to first[f + 1], see TerrainMesher
	static const int FACINGS = 7;
	int first[FACINGS + 1];
	short nearest[FACINGS];
	Vec3 pos;

private:
	static int runningId;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__RenderChunk_H__*/
