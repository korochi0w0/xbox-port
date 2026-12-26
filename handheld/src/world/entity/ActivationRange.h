#ifndef NET_MINECRAFT_WORLD_ENTITY__ActivationRange_H__
#define NET_MINECRAFT_WORLD_ENTITY__ActivationRange_H__
#include "Entity.h"
#include "EntityTypes.h"
#include "Mob.h"

/**
 * Animals and monsters far from the player think and move less often, after ServerCore's
 * activation range. Everything else, and any mob in the middle of something, runs in full.
 */
class ActivationRange
{
public:
	/// distSqr: to the nearest player, across the ground
	static bool shouldTick(const Entity* e, float distSqr, long time) {
		if (distSqr < FULL_RATE * FULL_RATE || !((Entity*)e)->isMob() || ((Entity*)e)->isPlayer()) return true;
		const Mob* m = (const Mob*)e;
		// falling, swimming, flying, hurt, on fire or dying: never freeze these
		if (!m->onGround || m->hurtTime > 0 || m->health <= 0 || m->onFire > 0) return true;
		if (m->getEntityTypeId() == MobTypes::EnderDragon) return true;
		const int every = distSqr < HALF_RATE * HALF_RATE ? 2 : 4;
		return (time + m->entityId) % every == 0; // spread over the ticks
	}
private:
	static const int FULL_RATE = 24, HALF_RATE = 40;
};
#endif
