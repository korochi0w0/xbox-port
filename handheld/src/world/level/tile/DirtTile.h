#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__DirtTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__DirtTile_H__

//package net.minecraft.world.level.tile;

#include "../material/Material.h"

#include "Tile.h"

class DirtTile: public Tile
{
public:
    /*protected*/
	DirtTile(int id, int tex)
	:	Tile(id, tex, Material::dirt)
    {
	}
	enum { COARSE = 1, PODZOL = 2 };
	int getTexture(int face, int data) {
		if (data == COARSE) return 30;
		if (data == PODZOL && face > 0) return face == 1 ? 153 : 170;
		return tex;
	}
protected:
	int getSpawnResourcesAuxValue(int data) { return data == COARSE ? data : 0; }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__DirtTile_H__*/
