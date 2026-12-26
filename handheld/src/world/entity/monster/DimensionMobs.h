#ifndef NET_MINECRAFT_WORLD_ENTITY_MONSTER__DimensionMobs_H__
#define NET_MINECRAFT_WORLD_ENTITY_MONSTER__DimensionMobs_H__

#include "Monster.h"
#include "../FlyingMob.h"

/** Drifts around the caverns and shoots from a long way off. */
class Ghast: public FlyingMob
{
	typedef FlyingMob super;
public:
	Ghast(Level* level);
	int getEntityTypeId() const { return MobTypes::Ghast; }
	int getCreatureBaseType() const { return MobTypes::BaseEnemy; }
	int getMaxHealth() { return 10; }
	int getMaxSpawnClusterSize() { return 1; }
	bool canSpawn();
	void tick();
	std::string getTexture() { return charge > 0 ? "mob/ghast_fire.png" : "mob/ghast.png"; }
	bool shouldRenderAtSqrDistance(float d) { return d < 100 * 100; }

	int charge;
protected:
	void updateAi();
	void dropDeathLoot();
	float getSoundVolume() { return 2; }
	const char* getAmbientSound() { return "mob.ghast"; }
	std::string getHurtSound() { return "mob.ghasthurt"; }
	std::string getDeathSound() { return "mob.ghasthurt"; }
private:
	bool canReach(float tx, float ty, float tz, float dist);
	float xTarget, yTarget, zTarget;
	int wander;
};

/** Hovers over the fortress and fires in bursts of three. */
class Blaze: public Monster
{
	typedef Monster super;
public:
	Blaze(Level* level);
	int getEntityTypeId() const { return MobTypes::Blaze; }
	int getMaxHealth() { return 20; }
	bool canSpawn();
	void aiStep();
	float getBrightness(float a) { return 1; }
	std::string getTexture() { return "mob/blaze.png"; }
protected:
	void causeFallDamage(float distance) {}
	void checkHurtTarget(Entity* target, float d);
	void dropDeathLoot();
	const char* getAmbientSound() { return "mob.blaze"; }
	std::string getHurtSound() { return "mob.blazehurt"; }
	std::string getDeathSound() { return "mob.blazehurt"; }
private:
	int burst;
};

/** A hopping cube of lava that splits when it dies. */
class MagmaCube: public Mob
{
	typedef Mob super;
public:
	MagmaCube(Level* level);
	void setCubeSize(int size);
	int getEntityTypeId() const { return MobTypes::MagmaCube; }
	int getCreatureBaseType() const { return MobTypes::BaseEnemy; }
	int getMaxHealth() { return size * size + 3; }
	bool canSpawn();
	void tick();
	void die(Entity* source);
	void playerTouch(Player* player);
	float getBrightness(float a) { return 1; }
	std::string getTexture() { return "mob/magmacube.png"; }

	int size;
	float squish, oSquish;
protected:
	void updateAi();
	void causeFallDamage(float distance) {}
	void jumpFromGround() { yd = 0.42f + size * 0.08f; }
	void dropDeathLoot();
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);
	std::string getHurtSound() { return "mob.magmacube"; }
	std::string getDeathSound() { return "mob.magmacube"; }
private:
	int jumpDelay;
};

/** Leaves you alone until you hit it or look it in the eye. */
class Enderman: public Monster
{
	typedef Monster super;
public:
	Enderman(Level* level);
	int getEntityTypeId() const { return MobTypes::Enderman; }
	int getMaxHealth() { return 40; }
	int getMaxSpawnClusterSize() { return 2; }
	void aiStep();
	bool hurt(Entity* source, int dmg);
	std::string getTexture() { return "mob/enderman.png"; }
	float getHeadHeight() { return 2.55f; }
	bool isAngry() const { return anger > 0; }
	bool canSpawn();
protected:
	Entity* findAttackTarget();
	void dropDeathLoot();
	const char* getAmbientSound() { return "mob.enderman"; }
	std::string getHurtSound() { return "mob.endermanhurt"; }
	std::string getDeathSound() { return "mob.endermanhurt"; }
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);
private:
	bool isStaredAtBy(Player* player);
	bool teleport();
	bool teleportNear(Entity* e);
	bool teleportTo(float tx, float ty, float tz);
	int anger, stare;
};

#endif
