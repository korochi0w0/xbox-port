#ifndef NET_MINECRAFT_WORLD_ITEM__BowItem_H__
#define NET_MINECRAFT_WORLD_ITEM__BowItem_H__

//package net.minecraft.world.item;

#include "Item.h"
#include "enchantment/Enchant.h"

#include "../entity/player/Player.h"
#include "../entity/projectile/Arrow.h"
#include "../level/Level.h"
#include "../entity/player/Inventory.h"

class BowItem: public Item
{
    typedef Item super;
public:
    static const int MAX_DRAW_DURATION = 20 * 1;

    BowItem(int id)
    :   super(id)
    {
        maxStackSize = 1;
        this->setMaxDamage(384);
    }
    void releaseUsing( ItemInstance* itemInstance, Level* level, Player* player, int durationLeft ) {
		int timeHeld = getUseDuration(itemInstance) - durationLeft;
		float pow = timeHeld / (float) MAX_DRAW_DURATION;
		pow = ((pow * pow) + pow * 2) / 3;
		if (pow < 0.1) return;
		if (pow > 1) pow = 1;


		itemInstance->hurt(1);
		level->playSound(player, "random.bow", 1.0f, 1.0f / (random.nextFloat() * 0.4f + 1.2f) + pow * 0.5f);
		const int power = itemInstance->enchant(Enchant::POWER), punch = itemInstance->enchant(Enchant::PUNCH);
		const bool endless = itemInstance->enchant(Enchant::INFINITY_ARROWS) > 0;
		// arrows with something on them go first
		int tip = -1;
		for (int i = 0; i < player->inventory->getContainerSize() && tip < 0; ++i) {
			ItemInstance* a = player->inventory->getItem(i);
			if (a && !a->isNull() && a->id == 440) { tip = a->getAuxValue(); if (!player->abilities.instabuild && --a->count <= 0) player->inventory->clearSlot(i); }
		}
		bool spectral = false;
		for (int i = 0; i < player->inventory->getContainerSize() && tip < 0 && !spectral; ++i) {
			ItemInstance* a = player->inventory->getItem(i);
			if (a && !a->isNull() && a->id == 439) { spectral = true; if (!player->abilities.instabuild && --a->count <= 0) player->inventory->clearSlot(i); }
		}
		if (!endless && tip < 0 && !spectral) player->inventory->removeResource(Item::arrow->id);
		if (!level->isClientSide) {
			Arrow* arrow =	new Arrow(level, player, pow * 2.0f);
			if (pow == 1)
				arrow->critArrow = true;
			if (power) arrow->baseDamage += power * 0.5f + 0.5f;
			arrow->punch = punch;
			arrow->pickup = !endless && tip < 0 && !spectral;
			arrow->glows = spectral;
			arrow->potion = tip;
			if (itemInstance->enchant(Enchant::FLAME)) arrow->onFire = 100;
			level->addEntity(arrow);
		}
    }

    int getUseDuration(ItemInstance* itemInstance) {
        return 20 * 60 * 60;
    }

    ItemInstance* use(ItemInstance* instance, Level* level, Player* player) {
		if(player->abilities.instabuild || player->hasResource(Item::arrow->id) || player->hasResource(440) || player->hasResource(439)) {
			player->startUsingItem(*instance, getUseDuration(instance));
		}
        return instance;
    }
	UseAnim::UseAnimation getUseAnimation() {return UseAnim::bow;}

    // /*public*/ ItemInstance use(ItemInstance instance, Level* level, Player* player) {
//            level->playSound(player, "random.bow", 1.0f, 1 / (random.nextFloat() * 0.4f + 0.8f));
//            if (!level->isOnline) level->addEntity(/*new*/ Arrow(level, player));
//        }
//        return instance;
//    }
};

#endif /*NET_MINECRAFT_WORLD_ITEM__BowItem_H__*/
