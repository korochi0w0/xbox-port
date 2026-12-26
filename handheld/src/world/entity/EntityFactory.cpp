#include "EntityFactory.h"
#include "ExperienceOrb.h"
#include "MobFactory.h"
#include "../../nbt/CompoundTag.h"

#include "item/PrimedTnt.h"
#include "projectile/Arrow.h"
#include "projectile/ThrownEgg.h"
#include "projectile/Snowball.h"
#include "Painting.h"
#include "item/FallingTile.h"
#include "projectile/Fireball.h"
#include "projectile/ThrownEnderpearl.h"
#include "projectile/ThrownPotion.h"
#include "Vehicles.h"
#include "MoreThings.h"

Entity* EntityFactory::CreateEntity( int typeId, Level* level )
{
	switch (typeId) {
		case EntityTypes::IdItemEntity: return new ItemEntity(level);
        case EntityTypes::IdFallingTile:return new FallingTile(level);
		case EntityTypes::IdPrimedTnt:  return new PrimedTnt(level);
		case EntityTypes::IdArrow:      return new Arrow(level);
        case EntityTypes::IdThrownEgg:  return new ThrownEgg(level);
        case EntityTypes::IdSnowball:   return new Snowball(level);
		case EntityTypes::IdPainting:   return new Painting(level);
		case EntityTypes::IdSmallFireball: return new Fireball(level, false);
		case EntityTypes::IdLargeFireball: return new Fireball(level, true);
		case EntityTypes::IdEnderPearl: return new ThrownEnderpearl(level);
		case EntityTypes::IdEyeOfEnder: return new EyeOfEnderSignal(level);
		case EntityTypes::IdEnderCrystal: return new EnderCrystal(level);
		case EntityTypes::IdExperienceOrb: return new ExperienceOrb(level);
		case EntityTypes::IdPotion: return new ThrownPotion(level);
		case EntityTypes::IdPotionCloud: return new PotionCloud(level);
		case EntityTypes::IdFangs: return new EvokerFangs(level);
		case EntityTypes::IdShulkerBullet: return new ShulkerBullet(level);
		case EntityTypes::IdBoat: return new Boat(level);
		case EntityTypes::IdMinecart: return new Minecart(level);
		case EntityTypes::IdFishingHook: return new FishingHook(level);
		case EntityTypes::IdItemFrame: return new ItemFrame(level);
		case EntityTypes::IdArmorStand: return new ArmorStand(level);
		case EntityTypes::IdLeashKnot: return new LeashKnot(level);
		case EntityTypes::IdFirework: return new Firework(level);
		case EntityTypes::IdXpBottle: return new ThrownXpBottle(level);
	}
	return NULL;
}

Entity* EntityFactory::loadEntity( CompoundTag* tag, Level* level )
{
	if (!tag) return NULL;
	if (!tag->contains("id")) return NULL;
	int id = tag->getInt("id");

	Entity* e = NULL;

	if (id < 0) {
		LOGE("Negative ItemId: %d at MobFactory::loadEntity\n", id);
	} else if (id < 64) {
		e = MobFactory::CreateMob(id, level);
	} else {
		e = CreateEntity(id, level);
	}

	if (e) {
		e->load(tag);

		// Add "fixes" here :p
		if (e->isItemEntity()) {
			const ItemInstance& item = ((ItemEntity*)e)->item;
			// Remove items out of range, and now invalid
			if(item.isNull() || item.id < 0 || item.id >= Item::MAX_ITEMS || !Item::items[item.id]) {
				delete e;
				e = NULL;
			}
		}
	}

	return e;
}
