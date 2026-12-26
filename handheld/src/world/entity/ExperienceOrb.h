#ifndef NET_MINECRAFT_WORLD_ENTITY__ExperienceOrb_H__
#define NET_MINECRAFT_WORLD_ENTITY__ExperienceOrb_H__
#include "projectile/Throwable.h"

/** Falls, then flies to the player and turns into experience. */
class ExperienceOrb: public Entity
{
	typedef Entity super;
public:
	ExperienceOrb(Level* level);
	ExperienceOrb(Level* level, float x, float y, float z, int value);
	/// Splits an amount into orbs of Java's sizes
	static void spawn(Level* level, float x, float y, float z, int amount);

	int getEntityTypeId() const;
	void tick();
	void playerTouch(Player* player);
	int icon() const;
	int age, value;
protected:
	void readAdditionalSaveData(CompoundTag* tag);
	void addAdditonalSaveData(CompoundTag* tag);
private:
	void init();
	int wait;
};

/** A Bottle o' Enchanting in the air: 3 to 11 points where it breaks. */
class ThrownXpBottle: public Throwable
{
public:
	ThrownXpBottle(Level* level): Throwable(level) { init(); }
	ThrownXpBottle(Level* level, Mob* mob): Throwable(level, mob) { init(); }
	int getEntityTypeId() const;
	void onHit(const HitResult& res);
private:
	void init();
};
#endif
