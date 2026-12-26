#ifndef NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Animal_H__
#define NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Animal_H__

//package net.minecraft.world.entity.animal;

#include "../AgableMob.h"
#include "../Creature.h"

class Level;
class Entity;
class CompoundTag;

class Animal:   public AgableMob,
                public Creature
{
	typedef AgableMob super;

public:
    Animal(Level* level);

	//@Override
	bool hurt(Entity* source, int dmg);

    bool canSpawn();

    int getAmbientSoundInterval();

	int getCreatureBaseType() const;

	bool removeWhenFarAway();

	/// Given what it likes it looks for a partner, or a young one grows; false when it doesn't want the item
	virtual bool feed(Player* player);
	bool isFood(int item, int aux) const;
	void aiStep();

protected:
	float getWalkTargetValue(int x, int y, int z);
	Entity* findAttackTarget();
private:
	int inLove, partner, together;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Animal_H__*/
