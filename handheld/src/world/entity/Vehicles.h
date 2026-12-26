#ifndef NET_MINECRAFT_WORLD_ENTITY__Vehicles_H__
#define NET_MINECRAFT_WORLD_ENTITY__Vehicles_H__
#include "Entity.h"
#include "EntityTypes.h"
#include "projectile/Throwable.h"
class ChestTileEntity;

/** What a boat and a minecart share: they carry one player, and a few blows break them. */
class Vehicle: public Entity
{
	typedef Entity super;
public:
	Vehicle(Level* level): super(level), rider(0), hurtTicks(0), damage(0) { blocksBuilding = true; }
	bool isPickable() { return !removed; }
	bool isPushable() { return true; }
	bool hurt(Entity* source, int dmg);
	bool interact(Player* player);
	void addAdditonalSaveData(CompoundTag* tag) {}
	void readAdditionalSaveData(CompoundTag* tag) {}
	Player* driver();
	void setRider(int id) { rider = id; }
	int rider, hurtTicks, damage;
protected:
	virtual void drop() = 0;
	void baseVehicle();
};

class Boat: public Vehicle
{
public:
	Boat(Level* level, int wood = 0);
	int getEntityTypeId() const { return EntityTypes::IdBoat; }
	void tick();
	void steer(Player* player, float xa, float ya, bool jump);
	float seat() { return 0.25f + 0.1f; }
	/// How far an oar has gone round
	float paddle(int side, float a) const { return oar[side]; }
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);
	int wood;
protected:
	void drop();
private:
	float turn, ahead, oar[2], spin;
};

class Minecart: public Vehicle
{
public:
	enum { EMPTY, CHEST, FURNACE, TNT, HOPPER, COMMANDS };
	Minecart(Level* level, int load = 0);
	int getEntityTypeId() const { return EntityTypes::IdMinecart; }
	void tick();
	void steer(Player* player, float xa, float ya, bool jump);
	bool interact(Player* player);
	float seat() { return 0.35f; }
	void addAdditonalSaveData(CompoundTag* tag);
	void readAdditionalSaveData(CompoundTag* tag);
	void setLoad(int load);
	int load, fuse;
	unsigned short words; // a command (ItemInstance::words)
	ChestTileEntity* box; // for the ones that hold something
	~Minecart();
protected:
	void drop();
private:
	void rails(int xt, int yt, int zt, int tile, int data);
	bool turned;
	float push;
};

class FishingHook: public Throwable
{
	typedef Throwable super;
public:
	FishingHook(Level* level, Mob* mob = NULL);
	int getEntityTypeId() const { return EntityTypes::IdFishingHook; }
	void tick();
	void onHit(const HitResult& res);
	/// Pulls it in; how much the rod wears
	int reel(Player* player);
	Entity* owner();
	void addAdditonalSaveData(CompoundTag* tag) {}
	void readAdditionalSaveData(CompoundTag* tag) { remove(); }
	int hooked, bite, wait;
	float wander;
	bool floating;
protected:
	float getGravity() { return floating ? 0 : 0.03f; }
	float getThrowPower() { return 0.75f; }
};
#endif
