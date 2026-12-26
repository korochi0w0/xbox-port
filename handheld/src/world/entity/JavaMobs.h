#ifndef NET_MINECRAFT_WORLD_ENTITY__JavaMobs_H__
#define NET_MINECRAFT_WORLD_ENTITY__JavaMobs_H__
#include "animal/Animal.h"
#include "EntityTypes.h"

/** What sets one of Java 1.12.2's creatures apart, in its own numbers. */
struct MobKind {
	enum { HOSTILE = 1, NEUTRAL = 2, FLIES = 4, SWIMS = 8, UNDEAD = 16, BURNS = 32, RANGED = 64, RIDDEN = 128, TAMES = 256, FIREPROOF = 512, CREATURE = 1024, HOPS = 2048, FARM = 4096, GOLEM = 8192, STILL = 16384 };
	int id;
	const char *name, *sound, *texture;  // sound: entity.<sound>.ambient, .hurt, .death
	float width, height, shadow;
	int health, damage;
	float speed;
	int flags;
	int egg0, egg1;                      // the colours of its spawn egg
	short drop, dropMin, dropMax, drop2, drop2Min, drop2Max, xp;
	static const MobKind* get(int id);
	static const MobKind LIST[];
	static int count();
};

/** Every creature of Java 1.12.2 that this version never had. */
class JavaMob: public Animal
{
	typedef Animal super;
public:
	JavaMob(Level* level, int type);
	int getEntityTypeId() const { return kind.id; }
	int getCreatureBaseType() const;
	int getMaxHealth();
	std::string getTexture();
	bool canSpawn();
	void tick();
	void steer(Player* player, float xa, float ya, bool jump);
	float seat() { return bbHeight * 0.75f; }
	bool isUndead() { return is(MobKind::UNDEAD); }
	void aiStep();
	void travel(float xa, float ya);
	bool hurt(Entity* source, int dmg);
	void die(Entity* source);
	bool interact(Player* player);
	void playerTouch(Player* player);
	bool isWaterMob() { return is(MobKind::SWIMS) || is(MobKind::UNDEAD) || is(MobKind::GOLEM); }
	bool onLadder() { return kind.id == MobTypes::CaveSpider ? horizontalCollision : super::onLadder(); }
	int getXpReward();
	int getMaxSpawnClusterSize();
	bool removeWhenFarAway();
	ItemInstance* getCarriedItem();
	int getAmbientSoundInterval();
	float getHeadHeight();
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);
	bool is(int flag) const { return (kind.flags & flag) != 0; }

	// what the models ask for
	bool angry();
	bool sitting() const { return sit; }
	bool resting() const { return rest; }
	bool flying() const { return !onGround; }
	bool saddled() const { return saddle; }
	void setRider(int id) { rider = id; }
	bool ridden() const { return rider != 0; }
	bool hasChest() const { return false; }
	bool dancing() const { return false; }
	int pose();
	int punching() const { return attackTime > 10 ? attackTime - 10 : 0; }
	int flowering() const { return 0; }
	bool tailWag() const { return tickCount / 8 % 10 == 0; }
	float begging(float) const { return 0; }
	float size() const { return isBaby_() ? 0.5f : 1; }
	float rearing(float a) const { return oRear + (rear - oRear) * a; }
	float grazing(float a) const { return oGraze + (graze - oGraze) * a; }
	float mouth(float) const { return 0; }
	float hop(float a) const { return onGround ? 0 : Mth::clamp((airTime + a) / 10, 0.0f, 1.0f); }
	float spikes(float a) const { return oGraze + (graze - oGraze) * a; }
	float tail(float a) const { return tailTime + tailSpeed * a; }
	float peek(float a) const { return oGraze + (graze - oGraze) * a; }
	float headYaw(int) const { return yRot; }
	float headPitch(int) const { return xRot; }

	void setVariant(int v) { variant = v; }
	void setTame(bool t);
	void setCubeSize(int s);
	bool isTame() const { return tame; }

	static bool frozen; // for looking at them
	const MobKind& kind;
	int variant, cube, rider; // rider: entity id of the player on its back
	bool saddle, tame, sit, rest, passive;
	int barding;              // horse armor: 1 iron, 2 gold, 3 diamond
	int getArmorValue() { static const int A[] = { 0, 5, 7, 11 }; return A[barding & 3]; }
	float squish, oSquish;
	int trades;               // villager: how many it has made
	void startSpawning() { phase = 220; health = getMaxHealth() / 3; }
	int spawning() const { return phase; }
	int beam;                 // guardian: ticks it has been aiming
	int casting, spellColor;  // evoker, illusioner: ticks left with raised hands
	int sulk;                 // villager: ticks left of being cross
	float shaking; bool wetFur; // wolf
	void moodPuff(bool happy);
	Entity* target() { return attackTargetId ? level->getEntity(attackTargetId) : NULL; }
protected:
	Entity* findAttackTarget();
	void checkHurtTarget(Entity* target, float d);
	float getWalkTargetValue(int x, int y, int z);
	void updateAi();
	void causeFallDamage(float distance);
	void dropDeathLoot();
	int getDeathLoot() { return kind.drop; }
	const char* getAmbientSound();
	std::string getHurtSound() { return snd("hurt"); }
	std::string getDeathSound() { return snd("death"); }
	float getSoundVolume();
	void jumpFromGround();
	void burn(int dmg) { if (!is(MobKind::FIREPROOF)) super::burn(dmg); }
private:
	bool isBaby_() const { return ((JavaMob*)this)->isBaby(); }
	std::string snd(const char* what) const;
	void shoot(Entity* target);
	void flyTowards();
	bool blink();
	std::string ambient;
	float rear, oRear, graze, oGraze, tailTime, tailSpeed;
	float tx, ty, tz;
	int airTime, wander, phase, jumpDelay, loveTicks;
	int calm; // golems and wolves forget after a while
};
#endif
