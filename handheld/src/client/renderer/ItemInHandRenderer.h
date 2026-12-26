#ifndef NET_MINECRAFT_CLIENT_RENDERER__ItemInHandRenderer_H__
#define NET_MINECRAFT_CLIENT_RENDERER__ItemInHandRenderer_H__

//package net.minecraft.client.renderer;

#include "TileRenderer.h"
#include "../renderer/RenderChunk.h"
#include "../../world/item/ItemInstance.h"

class Minecraft;

typedef struct RenderCall {
	int key;
	unsigned used;
	RenderChunk chunk;
	std::string	texture;
	bool		isFlat;
} RenderCall;


class ItemInHandRenderer
{
public:
    ItemInHandRenderer(Minecraft* mc);

	void tick();

	void render(float a);
	/// The bare item: a block around the origin, or a slice of its picture with its lower left corner there
    void renderItem(Mob* player, ItemInstance* item);
	/// The same where Java Edition's models have it, from the middle of a hand on
	enum View { FIRST, FIRST_LEFT, THIRD, THIRD_LEFT };
	void renderHeld(Mob* player, ItemInstance* item, View view);
    void renderOffHand( float a, float br );
    void renderScreenEffect(float a);

	void itemPlaced();
	void itemUsed();

	void onGraphicsReset();

private:
	void renderGlint(const RenderChunk& chunk);
	void renderTex(float a, int tex);
    void renderWater(float a);
    void renderFire(float a);

private:
	unsigned useCount;
	int lastSlot;
	ItemInstance item;

	Minecraft* mc;
	//ItemInstance* selectedItem;
	float height;
	float oHeight;
	TileRenderer tileRenderer;

	static const int MaxNumRenderObjects = 64;
	RenderCall renderObjects[MaxNumRenderObjects];
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__ItemInHandRenderer_H__*/
