#ifndef NET_MINECRAFT_WORLD_ENTITY_BOSS__EnderDragon_H__
#define NET_MINECRAFT_WORLD_ENTITY_BOSS__EnderDragon_H__

#include "../Mob.h"

/** Sits on an obsidian tower and heals the dragon until something hits it. */
class EnderCrystal: public Entity
{
	typedef Entity super;
public:
	EnderCrystal(Level* level);
	int getEntityTypeId() const { return EntityTypes::IdEnderCrystal; }
	void tick();
	bool isPickable() { return true; }
	int getXpReward() { return 0; } // it leaves its own
	bool hurt(Entity* source, int dmg);
	float getBrightness(float a) { return 1; }
	bool shouldRenderAtSqrDistance(float d) { return d < 128 * 128; }
	int time;
protected:
	void readAdditionalSaveData(CompoundTag* tag) {}
	void addAdditonalSaveData(CompoundTag* tag) {}
};

class EnderDragon: public Mob
{
	typedef Mob super;
public:
	EnderDragon(Level* level);
	int getEntityTypeId() const { return MobTypes::EnderDragon; }
	int getMaxHealth() { return 200; }
	void aiStep();
	bool hurt(Entity* source, int dmg);
	bool shouldRenderAtSqrDistance(float d) { return d < 160 * 160; }
	std::string getTexture() { return "mob/dragon.png"; }
	float getBrightness(float a) { return Mth::Max(0.55f, super::getBrightness(a)); }

	float flap, oFlap;
	int crystalId; // the one healing it now, 0 if none
protected:
	bool removeWhenFarAway() { return false; }
	void outOfWorld() {}
	void causeFallDamage(float distance) {}
	bool isPushable() { return false; }
	float getSoundVolume() { return 4; }
	const char* getAmbientSound() { return "mob.dragon"; }
	std::string getHurtSound() { return "mob.dragonhurt"; }
	std::string getDeathSound() { return "mob.dragonhurt"; }
private:
	void pickTarget();
	void tickDying();
	float tx, ty, tz;
	int targetTime, dying, contactDelay;
	bool diving;
	float orbit;
};

#endif
