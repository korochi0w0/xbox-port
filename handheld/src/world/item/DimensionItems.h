#ifndef NET_MINECRAFT_WORLD_ITEM__DimensionItems_H__
#define NET_MINECRAFT_WORLD_ITEM__DimensionItems_H__

#include "Item.h"
#include "../entity/player/Player.h"
#include "../entity/projectile/ThrownEnderpearl.h"
#include "../level/Level.h"
#include "../level/dimension/Dimension.h"
#include "../level/levelgen/StructureBuilder.h"

class EnderpearlItem: public Item
{
public:
	EnderpearlItem(int id): Item(id) { maxStackSize = 16; }
	ItemInstance* use(ItemInstance* instance, Level* level, Player* player) {
		if (!player->abilities.instabuild) instance->count--;
		level->playSound(player, "random.bow", 0.5f, 0.4f);
		if (!level->isClientSide) level->addEntity(new ThrownEnderpearl(level, player));
		return instance;
	}
};

/** Used in the air it points at the portal room; on a frame it fills it. */
class EyeOfEnderItem: public Item
{
public:
	EyeOfEnderItem(int id): Item(id) {}
	ItemInstance* use(ItemInstance* instance, Level* level, Player* player) {
		if (level->isClientSide || !level->dimension->mayRespawn()) return instance;
		if (!player->abilities.instabuild) instance->count--;
		const Pos room = StructureBuilder::getPortalRoom(level);
		level->addEntity(new EyeOfEnderSignal(level, player->x, player->y - 0.2f, player->z, room.x + 0.5f, room.z + 0.5f));
		level->playSound(player, "random.bow", 0.5f, 0.4f);
		return instance;
	}
};

#endif
