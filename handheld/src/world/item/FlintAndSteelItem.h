#ifndef NET_MINECRAFT_WORLD_ITEM__FlintAndSteelItem_H__
#define NET_MINECRAFT_WORLD_ITEM__FlintAndSteelItem_H__

//package net.minecraft.world.item;

#include "Item.h"
#include "../level/Level.h"
#include "../level/tile/Tile.h"
#include "../entity/player/Player.h"
#include "../level/tile/FireTile.h"
#include "../Facing.h"

class FlintAndSteelItem: public Item
{
    typedef Item super;
public:
    FlintAndSteelItem(int id)
    :   super(id)
    {
		setMaxStackSize(1);
		setMaxDamage(64);
    }

	/// Fire on the side of the block; inside an obsidian frame it becomes a portal (FireTile::onPlace)
	bool useOn(ItemInstance* instance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ) {
		x += Facing::STEP_X[face]; y += Facing::STEP_Y[face]; z += Facing::STEP_Z[face];
		if (level->isClientSide || !level->isEmptyTile(x, y, z)) return false;
		if (!Tile::fire->light(level, x, y, z)) return false;
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "fire.ignite", 1, level->random.nextFloat() * 0.4f + 0.8f);
		if (player && !player->abilities.instabuild) instance->hurt(1);
		return true;
	}
};

#endif /*NET_MINECRAFT_WORLD_ITEM__FlintAndSteelItem_H__*/
