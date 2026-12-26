#ifndef NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownEnderpearl_H__
#define NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownEnderpearl_H__

#include "Throwable.h"
#include "../Mob.h"
#include "../../level/Level.h"
#include "../../phys/HitResult.h"
#include "../../item/JavaItems.h"
#include "../../level/tile/JavaTiles.h"
#include "../../level/levelgen/BigStructures.h"

/** Lands, and brings the thrower along for 5 damage. */
class ThrownEnderpearl: public Throwable
{
	typedef Throwable super;
public:
	ThrownEnderpearl(Level* level): super(level) { entityRendererId = ER_ENDERPEARL_RENDERER; }
	ThrownEnderpearl(Level* level, Mob* mob): super(level, mob) { entityRendererId = ER_ENDERPEARL_RENDERER; }
	int getEntityTypeId() const { return EntityTypes::IdEnderPearl; }

	void onHit(const HitResult& res) {
		if (res.type == ENTITY) res.entity->hurt(this, 0);
		for (int i = 0; i < 32; ++i)
			level->addParticle(PARTICLETYPE(portal), x, y + level->random.nextFloat() * 2, z, level->random.nextGaussian(), 0, level->random.nextGaussian());
		if (level->isClientSide || removed) return;
		Entity* owner = level->getEntity(ownerId);
		if (owner && owner->isAlive() && res.type == TILE && level->getTile(res.x, res.y, res.z) == JavaId::END_GATEWAY) BigStructures::through(level, res.x, res.z, owner);
		else if (owner && owner->isAlive()) {
			// step back out of the surface that was hit
			owner->moveTo(x - xd * 0.5f, y + 0.1f, z - zd * 0.5f, owner->yRot, owner->xRot);
			owner->fallDistance = 0;
			owner->xd = owner->yd = owner->zd = 0;
			for (int i = 0; i < 4 && !level->getCubes(owner, owner->bb).empty(); ++i)
				owner->setPos(owner->x, owner->y + 0.5f, owner->z);
			owner->hurt(NULL, 5);
			if (level->random.nextInt(20) == 0) JavaItems::hatch(level, MobTypes::Endermite, owner->x, owner->bb.y0, owner->z);
		}
		remove();
	}
};

/** Floats off towards the portal room, then drops back as an item. */
class EyeOfEnderSignal: public Entity
{
	typedef Entity super;
public:
	EyeOfEnderSignal(Level* level): super(level), life(0), tx(0), tz(0), keep(true) { init(); }
	EyeOfEnderSignal(Level* level, float x_, float y_, float z_, float tx, float tz)
	:	super(level), life(0), tx(tx), tz(tz), keep(level->random.nextInt(5) != 0)
	{
		init();
		setPos(x_, y_, z_);
		xOld = xo = x; yOld = yo = y; zOld = zo = z;
	}
	int getEntityTypeId() const { return EntityTypes::IdEyeOfEnder; }

	void tick() {
		super::tick();
		xOld = xo = x; yOld = yo = y; zOld = zo = z;
		const float dx = tx - x, dz = tz - z;
		const float dist = Mth::sqrt(dx * dx + dz * dz);
		const float speed = dist > 1 ? 0.22f : 0;
		if (dist > 0.01f) { xd = dx / dist * speed; zd = dz / dist * speed; }
		// up to look around, or down if it is right overhead
		yd = dist < 12 ? -0.08f : (life < 25 ? 0.12f : 0);
		setPos(x + xd, y + yd, z + zd);
		level->addParticle(PARTICLETYPE(portal), x + level->random.nextFloat() * 0.6f - 0.3f, y - 0.5f, z + level->random.nextFloat() * 0.6f - 0.3f, xd, yd, zd);
		if (++life > 70 && !level->isClientSide) {
			if (keep) spawnAtLocation(Item::eyeOfEnder->id, 1);
			else level->playSound(this, "entity.endereye.death", 1.3f, 1);
			for (int i = 0; i < 8; ++i) level->addParticle(PARTICLETYPE(iconcrack), x, y, z, level->random.nextGaussian() * 0.15f, level->random.nextFloat() * 0.2f, level->random.nextGaussian() * 0.15f, Item::eyeOfEnder->id);
			for (int i = 0; i < 40; ++i) {
				const float a = i * 0.15708f, c = Mth::cos(a), s = Mth::sin(a);
				level->addParticle(PARTICLETYPE(portal), x + c * 5, y - 0.4f, z + s * 5, c * -5, 0, s * -5);
				level->addParticle(PARTICLETYPE(portal), x + c * 5, y - 0.4f, z + s * 5, c * -7, 0, s * -7);
			}
			remove();
		}
	}
	float getBrightness(float a) { return 1; }
protected:
	void readAdditionalSaveData(CompoundTag* tag) { remove(); }
	void addAdditonalSaveData(CompoundTag* tag) {}
private:
	void init() { entityRendererId = ER_EYEOFENDER_RENDERER; setSize(0.25f, 0.25f); heightOffset = 0; }
	int life;
	float tx, tz;
	bool keep;
};

#endif
