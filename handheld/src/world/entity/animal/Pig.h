#ifndef NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Pig_H__
#define NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Pig_H__

//package net.minecraft.world.entity.animal;

#include "Animal.h"

class Player;

class Pig: public Animal
{
	typedef Animal super;
    static const int DATA_SADDLE_ID = 16;

public:
    Pig(Level* level);

	int getEntityTypeId() const;

    //void addAdditonalSaveData(CompoundTag* tag) {
    //    super::addAdditonalSaveData(tag);
    //    tag->putBoolean("Saddle", hasSaddle());
    //}

    //void readAdditionalSaveData(CompoundTag* tag) {
    //    super::readAdditionalSaveData(tag);
    //    setSaddle(tag->getBoolean("Saddle"));
    //}

    bool interact(Player* player);

	int getMaxHealth();

    bool hasSaddle() { return saddle; }
    void setSaddle(bool value) { saddle = value; }
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);
	/// Goes where the rider looks while he holds a carrot on a stick
	void steer(Player* player, float xa, float ya, bool jump);
	float seat() { return bbHeight * 0.75f; }
	void tick();
	void travel(float xa, float ya);
	void updateAi() { if (rider) noActionTime = 0; else super::updateAi(); }
	void dropDeathLoot() { super::dropDeathLoot(); if (saddle) spawnAtLocation(329, 1); }
	bool saddle, driven;
	int rider, boost;

protected:
    const char* getAmbientSound();
    std::string getHurtSound();
    std::string getDeathSound();

	int getDeathLoot();

    //@Override
    Animal* getBreedOffspring(Animal* target);
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_ANIMAL__Pig_H__*/
