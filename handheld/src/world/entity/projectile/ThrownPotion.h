#ifndef NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownPotion_H__
#define NET_MINECRAFT_WORLD_ENTITY_PROJECTILE__ThrownPotion_H__

#include "Throwable.h"
#include "../Mob.h"
#include "../../level/Level.h"
#include "../../level/tile/Tile.h"
#include "../../phys/HitResult.h"
#include "../../../nbt/CompoundTag.h"

/** What a lingering potion leaves behind: it shrinks, and faster each time it touches somebody. */
class PotionCloud: public Entity
{
	typedef Entity super;
public:
	PotionCloud(Level* level, int potion = 0): super(level), potion(potion), age(0), radius(3), breath(false) { entityRendererId = ER_NONE_RENDERER; setSize(0.5f, 0.5f); heightOffset = 0; }
	int getEntityTypeId() const { return EntityTypes::IdPotionCloud; }
	void tick() {
		++tickCount; ++age;
		const int c = Potion::color(potion);
		for (int i = 0; i < 4; ++i) {
			const float a = level->random.nextFloat() * 6.283f, r = Mth::sqrt(level->random.nextFloat()) * radius;
			if (breath) level->addParticle(PARTICLETYPE(dragonbreath), x + Mth::cos(a) * r, y + 0.1f, z + Mth::sin(a) * r, 0.15f * (0.5f - level->random.nextFloat()), 0.01f, 0.15f * (0.5f - level->random.nextFloat()));
			else level->addParticle(PARTICLETYPE(mobSpell), x + Mth::cos(a) * r, y + 0.1f, z + Mth::sin(a) * r, 0, 0, 0, c);
		}
		if (level->isClientSide) return;
		radius += breath ? 4.0f / 600 : -0.005f; // a dragon's grows from 3 to 7
		if (age > 10 && age % 20 == 0) {
			EntityList& list = level->getEntities(this, AABB(x - radius, y, z - radius, x + radius, y + 1, z + radius));
			for (unsigned i = 0; i < list.size() && radius > 0.5f; ++i)
				if (list[i]->isMob() && list[i]->isAlive() && !(breath && list[i]->isEntityType(MobTypes::EnderDragon))) { Potion::apply(potion, (Mob*)list[i], NULL, 0.5f, 0.5f); if (!breath) radius -= 0.5f; }
		}
		if (radius < 0.5f || age > 600) remove();
	}
	void addAdditonalSaveData(CompoundTag* tag) {}
	void readAdditionalSaveData(CompoundTag* tag) { remove(); }
	int potion, age;
	float radius;
	bool breath;     ///< the dragon's; a glass bottle takes some of it along (JavaItems)
};

/** A splash or lingering potion on its way. */
class ThrownPotion: public Throwable
{
	typedef Throwable super;
public:
	ThrownPotion(Level* level): super(level), potion(0), lingers(false) { entityRendererId = ER_POTION_RENDERER; }
	ThrownPotion(Level* level, Mob* mob, int potion, bool lingers): super(level, mob), potion(potion), lingers(lingers) { entityRendererId = ER_POTION_RENDERER; }
	int getEntityTypeId() const { return EntityTypes::IdPotion; }

	void onHit(const HitResult& res) {
		if (removed) return;
		level->playSound(this, "entity.splash_potion.break", 1, level->random.nextFloat() * 0.1f + 0.9f);
		const int c = Potion::color(potion);
		for (int i = 0; i < 8; ++i) level->addParticle(PARTICLETYPE(iconcrack), x, y, z, level->random.nextGaussian() * 0.15f, level->random.nextFloat() * 0.2f, level->random.nextGaussian() * 0.15f, 438);
		// 100 of them, thrown out in a ring in the potion's colour
		const bool instant = potion >= 20 && potion <= 23;
		for (int i = 0; i < 100; ++i) {
			const float a = level->random.nextFloat() * 6.283f, r = level->random.nextFloat() * 4, px = x + Mth::cos(a) * r * 0.1f, pz = z + Mth::sin(a) * r * 0.1f, up = 0.01f + level->random.nextFloat() * 0.5f;
			const int how = (c & 0xFFFFFF) | (int)(r * 16) << 24;
			if (instant) level->addParticle(PARTICLETYPE(instantSpell), px, y + 0.3f, pz, Mth::cos(a) * r, up, Mth::sin(a) * r, how);
			else level->addParticle(PARTICLETYPE(spell), px, y + 0.3f, pz, Mth::cos(a) * r, up, Mth::sin(a) * r, how);
		}
		if (level->isClientSide) { remove(); return; }
		if (potion == Potion::WATER) {
			const int xx = Mth::floor(x), yy = Mth::floor(y), zz = Mth::floor(z);
			for (int i = 0; i < 5; ++i) {
				const int fx = xx + (i == 1) - (i == 2), fz = zz + (i == 3) - (i == 4);
				if (level->getTile(fx, yy, fz) == ((Tile*)Tile::fire)->id) level->setTile(fx, yy, fz, 0);
			}
		} else if (lingers) {
			PotionCloud* cloud = new PotionCloud(level, potion);
			cloud->moveTo(x, y, z, 0, 0);
			level->addEntity(cloud);
		} else {
			EntityList list = level->getEntities(this, bb.grow(4, 2, 4));
			Entity* owner = level->getEntity(ownerId);
			for (unsigned i = 0; i < list.size(); ++i) {
				if (!list[i]->isMob() || !list[i]->isAlive()) continue;
				const float d = distanceTo(list[i]);
				if (d < 4) Potion::apply(potion, (Mob*)list[i], owner && owner->isMob() ? (Mob*)owner : NULL, res.type == ENTITY && res.entity == list[i] ? 1 : 1 - d / 4);
			}
		}
		remove();
	}
	void addAdditonalSaveData(CompoundTag* tag) { super::addAdditonalSaveData(tag); tag->putInt("Potion", potion); tag->putInt("Lingers", lingers); }
	void readAdditionalSaveData(CompoundTag* tag) { super::readAdditionalSaveData(tag); potion = tag->getInt("Potion"); lingers = tag->getInt("Lingers") != 0; }
	int potion;
	bool lingers;
protected:
	float getGravity() { return 0.05f; }
	float getThrowPower() { return 0.5f; }
	float getThrowUpAngleOffset() { return -20; }
};

/** The evoker's jaws, snapping up out of the ground one after another. */
class EvokerFangs: public Entity
{
	typedef Entity super;
public:
	EvokerFangs(Level* level): super(level), owner(0), step(0), age(0), dx(0), dz(0) { init(); }
	EvokerFangs(Level* level, Mob* mob, float dx, float dz, int step = 0): super(level), owner(mob->entityId), step(step), age(-step), dx(dx), dz(dz) {
		init();
		moveTo(mob->x + dx * 1.25f * (step + 1), mob->bb.y0, mob->z + dz * 1.25f * (step + 1), Mth::atan2(dz, dx) * Mth::RADDEG, 0);
		if (step == 0) for (int i = 1; i < 16; ++i) level->addEntity(new EvokerFangs(level, mob, dx, dz, i));
	}
	int getEntityTypeId() const { return EntityTypes::IdFangs; }
	void tick() {
		++tickCount; ++age;
		if (age == 1) for (int i = 0; i < 3 && level->isSolidBlockingTile(Mth::floor(x), Mth::floor(y), Mth::floor(z)); ++i) setPos(x, y + 1, z);
		if (age == 8) level->playSound(this, "entity.evocation_fangs.attack", 1, 1);
		if (age == 14 && !level->isClientSide) {
			EntityList list = level->getEntities(this, bb.grow(0.2f, 0, 0.2f));
			Entity* by = level->getEntity(owner);
			for (unsigned i = 0; i < list.size(); ++i)
				if (list[i] != by && list[i]->isMob() && list[i]->getEntityTypeId() != MobTypes::Vex) { ((Mob*)list[i])->bypassArmor = true; list[i]->hurt(by, 6); ((Mob*)list[i])->bypassArmor = false; }
		}
		if (age > 24) remove();
	}
	/// 0 while still under the ground, 1 when shut again
	float bite(float a) const { return age < 0 ? 0 : Mth::clamp((age + a) / 22, 0.0f, 1.0f); }
	void addAdditonalSaveData(CompoundTag* tag) {}
	void readAdditionalSaveData(CompoundTag* tag) { remove(); }
	int age;
private:
	void init() { entityRendererId = ER_FANGS_RENDERER; setSize(0.5f, 0.8f); heightOffset = 0; }
	int owner, step;
	float dx, dz;
};

/** Follows its target one axis at a time and lifts it off the ground. */
class ShulkerBullet: public Entity
{
	typedef Entity super;
public:
	ShulkerBullet(Level* level, Mob* from = NULL, Entity* to = NULL): super(level), owner(from ? from->entityId : 0), target(to ? to->entityId : 0), life(0) {
		entityRendererId = ER_SHULKERBULLET_RENDERER;
		setSize(0.3125f, 0.3125f); heightOffset = 0;
		if (from) { moveTo(from->x, from->y + 0.8f, from->z, 0, 0); yd = 0.15f; }
	}
	int getEntityTypeId() const { return EntityTypes::IdShulkerBullet; }
	bool isPickable() { return true; }
	bool hurt(Entity*, int) { level->addParticles(PARTICLETYPE(crit), 15, x, y, z, 0.2f, 0.2f, 0.2f, 0); level->playSound(this, "entity.shulker_bullet.hurt", 1, 1); remove(); return true; }
	void tick() {
		++tickCount;
		xOld = xo = x; yOld = yo = y; zOld = zo = z;
		if (level->isClientSide) return;
		Entity* t = level->getEntity(target);
		if (!t || !t->isAlive() || ++life > 300) { remove(); return; }
		const float dx = t->x - x, dy = t->y - t->heightOffset + t->bbHeight * 0.5f - y, dz = t->z - z, d = Mth::Max(0.1f, Mth::sqrt(dx * dx + dy * dy + dz * dz));
		xd += (dx / d * 0.25f - xd) * 0.12f; yd += (dy / d * 0.25f - yd) * 0.12f; zd += (dz / d * 0.25f - zd) * 0.12f;
		move(xd, yd, zd);
		if (bb.grow(0.3f, 0.3f, 0.3f).intersects(t->bb)) {
			t->hurt(level->getEntity(owner), 4);
			if (t->isMob()) ((Mob*)t)->addEffect(MobEffect::LEVITATION, 200);
			level->playSound(this, "entity.shulker_bullet.hit", 1, 1);
			remove();
		} else if (collision && life > 10) {
			level->addParticles(PARTICLETYPE(largeexplode), 2, x, y, z, 0.2f, 0.2f, 0.2f, 0);
			level->playSound(this, "entity.shulker_bullet.hit", 1, 1);
			remove();
		}
		level->addParticle(PARTICLETYPE(endRod), x - xd, y - yd + 0.15f, z - zd, 0, 0, 0);
	}
	void addAdditonalSaveData(CompoundTag* tag) {}
	void readAdditionalSaveData(CompoundTag* tag) { remove(); }
private:
	int owner, target, life;
};
#endif
