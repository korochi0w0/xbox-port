#ifndef NET_MINECRAFT_WORLD_ENTITY__MoreThings_H__
#define NET_MINECRAFT_WORLD_ENTITY__MoreThings_H__
#include "HangingEntity.h"
#include "EntityTypes.h"
#include "../item/ItemInstance.h"
class Player;
class Mob;

/** Shows one thing on a wall, turned in eighths. */
class ItemFrame: public HangingEntity
{
	typedef HangingEntity super;
public:
	ItemFrame(Level* level);
	ItemFrame(Level* level, int x, int y, int z, int dir);
	int getEntityTypeId() const { return EntityTypes::IdItemFrame; }
	int getWidth() { return 12; }
	int getHeight() { return 12; }
	void dropItem();
	bool interact(Player* player);
	bool hurt(Entity* source, int dmg);
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);
	ItemInstance item;
	int turn;
};

/** Wears armor; head first, as Player::armor has it. */
class ArmorStand: public Entity
{
	typedef Entity super;
public:
	ArmorStand(Level* level);
	int getEntityTypeId() const { return EntityTypes::IdArmorStand; }
	bool isPickable() { return !removed; }
	bool isPushable() { return false; }
	void tick();
	bool interact(Player* player);
	bool hurt(Entity* source, int dmg);
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);
	ItemInstance gear[4];
	int hitAt;
};

/** The end of a lead round a fence post. */
class LeashKnot: public Entity
{
	typedef Entity super;
public:
	LeashKnot(Level* level);
	int getEntityTypeId() const { return EntityTypes::IdLeashKnot; }
	bool isPickable() { return !removed; }
	void tick();
	bool interact(Player* player);
	bool hurt(Entity* source, int dmg) { letGo(); return true; }
	void addAdditonalSaveData(CompoundTag*) {}
	void readAdditionalSaveData(CompoundTag*) {}
	/// The one on that post, made when there is none
	static LeashKnot* at(Level* level, int x, int y, int z, bool make = true);
	/// Ties whatever the player leads to the post
	static bool tie(Player* player, Level* level, int x, int y, int z);
	void letGo();
};

/** A firework: flies up, or pulls a glider along, then bursts. */
class Firework: public Entity
{
	typedef Entity super;
public:
	Firework(Level* level);
	/// aux: bits 0 and 1 the flight, the rest one more than a star's number (0 is none)
	void set(int aux, Entity* pulls);
	int getEntityTypeId() const { return EntityTypes::IdFirework; }
	void tick();
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);
	static const int COLOR[16];
private:
	void burst();
	int aux, life, lasts, owner;
};
#endif
