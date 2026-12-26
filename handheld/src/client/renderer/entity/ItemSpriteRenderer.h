#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__ItemSpriteRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__ItemSpriteRenderer_H__

//package net.minecraft.client.renderer.entity;

#include "EntityRenderer.h"

class ItemSpriteRenderer: public EntityRenderer
{
public:
    ItemSpriteRenderer(int icon, float size = 1.0f);

	void render(Entity* e, float x, float y, float z, float rot, float a);
protected:
	int icon;
	float size;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER_ENTITY__ItemSpriteRenderer_H__*/
