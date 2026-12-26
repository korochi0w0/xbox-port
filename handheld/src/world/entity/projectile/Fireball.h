#ifndef NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__Fireball_H__
#define NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__Fireball_H__

#include "Throwable.h"
#include "ThrownPotion.h"
#include "../Mob.h"
#include "../../level/Level.h"
#include "../../level/tile/FireTile.h"
#include "../../Facing.h"
#include "../../phys/HitResult.h"

/** Ghast fireballs explode and can be batted back; blaze ones just burn. */
class Fireball: public Throwable
{
	typedef Throwable super;
public:
	Fireball(Level* level, bool large = false): super(level), large(large), skull(false), breath(false), age(0) { init(); }
	Fireball(Level* level, Mob* owner, bool large): super(level, owner), large(large), skull(false), breath(false), age(0) { init(); }

	int getEntityTypeId() const { return large ? EntityTypes::IdLargeFireball : EntityTypes::IdSmallFireball; }
	bool isPickable() { return large; }
	/// The wither's: a small blast, and it withers what it hits
	void setSkull() { skull = true; entityRendererId = ER_SKULLSHOT_RENDERER; }
	/// The dragon's: leaves a cloud of its breath where it lands
	void setBreath() { breath = true; }
	bool isOnFire() { return false; }

	void tick() {
		super::tick();
		if (++age > 20 * 10) remove();
		level->addParticle(breath ? "dragonbreath" : "smoke", x, y + 0.2f, z, 0, 0, 0);
	}

	bool hurt(Entity* source, int dmg) {
		if (!large || !source) return false;
		// goes back the way the attacker is facing
		const float yr = source->yRot * Mth::PI / 180, xr = source->xRot * Mth::PI / 180;
		shoot(-Mth::sin(yr) * Mth::cos(xr), -Mth::sin(xr), Mth::cos(yr) * Mth::cos(xr), 1.4f, 0);
		ownerId = source->entityId;
		return true;
	}

	void onHit(const HitResult& res) {
		if (level->isClientSide || removed) return;
		if (breath) {
			if (res.type == ENTITY && res.entity->entityId == ownerId) return;
			PotionCloud* cloud = new PotionCloud(level, 23); // harming II
			cloud->breath = true;
			cloud->moveTo(x, y, z, 0, 0);
			level->addEntity(cloud);
			for (int i = 0; i < 100; ++i) {
				const float a = level->random.nextFloat() * 6.283f, r = level->random.nextFloat() * 0.4f;
				level->addParticle(PARTICLETYPE(dragonbreath), x, y + 0.3f, z, Mth::cos(a) * r, 0.01f + level->random.nextFloat() * 0.2f, Mth::sin(a) * r);
			}
			level->playSound(this, "entity.enderdragon_fireball.explode", 2, level->random.nextFloat() * 0.1f + 0.9f);
			remove();
			return;
		}
		if (res.type == ENTITY) {
			if (skull) {
				if (res.entity->hurt(this, 8) && res.entity->isMob()) ((Mob*)res.entity)->addEffect(MobEffect::WITHER, level->difficulty == 3 ? 800 : 200, 2);
			} else if (!large) {
				res.entity->hurt(this, 5);
				if (!res.entity->isMob() || !((Mob*)res.entity)->isFireImmune()) res.entity->setOnFire(5);
			} else
				res.entity->hurt(this, res.entity->isPlayer() ? 6 : 20);
		}
		else if (!large) { // a blaze's or a dispenser's: sets the side it hits on fire
			Entity* from = level->getEntity(ownerId);
			if (!(from && from->isMob() && !from->isPlayer()) || level->rule(GameRule::MOB_GRIEFING)) {
				const int bx = res.x + Facing::STEP_X[res.f], by = res.y + Facing::STEP_Y[res.f], bz = res.z + Facing::STEP_Z[res.f];
				if (level->isEmptyTile(bx, by, bz)) level->setTile(bx, by, bz, Tile::fire->id);
			}
		}
		if (skull) level->explode(this, x, y, z, 1);
		if (large) level->explode(this, x, y, z, 1.6f, level->rule(GameRule::MOB_GRIEFING));
		remove();
	}
	void addAdditonalSaveData(CompoundTag* tag) {}
	void readAdditionalSaveData(CompoundTag* tag) { remove(); }

protected:
	float getGravity() { return 0; }
	float getThrowPower() { return 0.9f; }
private:
	void init() {
		entityRendererId = large ? ER_LARGEFIREBALL_RENDERER : ER_SMALLFIREBALL_RENDERER;
		if (large) setSize(1, 1);
	}
	bool large, skull, breath;
	int age;
};

#endif
