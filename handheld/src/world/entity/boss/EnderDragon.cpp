#include "../projectile/Fireball.h"
#include "EnderDragon.h"
#include "../player/Player.h"
#include "../ExperienceOrb.h"
#include "../EntityTypes.h"
#include "../item/ItemEntity.h"
#include "../../item/Item.h"
#include "../../level/Level.h"
#include "../../level/dimension/OtherDimensions.h"
#include "../../level/levelgen/StructureBuilder.h"

//
// Crystal
//
EnderCrystal::EnderCrystal(Level* level): super(level), time(0)
{
	entityRendererId = ER_ENDERCRYSTAL_RENDERER;
	blocksBuilding = true;
	heightOffset = 0;
	setSize(2, 2);
}

void EnderCrystal::tick() {
	xo = xOld = x; yo = yOld = y; zo = zOld = z;
	++time;
}

bool EnderCrystal::hurt(Entity* source, int dmg) {
	if (removed || level->isClientSide) return false;
	remove(); // first, so the blast can't set it off again
	for (unsigned i = 0; i < level->entities.size(); ++i) {
		Entity* e = level->entities[i];
		if (e->isEntityType(MobTypes::EnderDragon) && ((EnderDragon*)e)->crystalId == entityId) e->hurt(source, 10);
	}
	level->explode(NULL, x, y + 1, z, 5);
	return true;
}

//
// Dragon
//
EnderDragon::EnderDragon(Level* level)
:	super(level), flap(0), oFlap(0), crystalId(0),
	tx((float)EndDimension::center()), ty(80), tz((float)EndDimension::center()), targetTime(0), dying(0), contactDelay(0), diving(false), orbit(0)
{
	entityRendererId = ER_ENDERDRAGON_RENDERER;
	textureName = "mob/dragon.png";
	health = getMaxHealth();
	fireImmune = true;
	noPhysics = true;
	heightOffset = 0;
	setSize(6, 4);
}

/// Mostly circles the towers; now and then goes for the player
void EnderDragon::pickTarget() {
	Player* p = level->getNearestTarget(this, 150);
	diving = p && !diving && random.nextInt(3) == 0;
	targetTime = diving ? 90 : 80 + random.nextInt(60);
	if (!diving) {
		orbit += 0.9f + random.nextFloat() * 0.8f;
		const float r = 28 + random.nextFloat() * 26;
		tx = EndDimension::center() + Mth::cos(orbit) * r;
		tz = EndDimension::center() + Mth::sin(orbit) * r;
		ty = 76 + random.nextFloat() * 18;
	}
}

void EnderDragon::aiStep() {
	oFlap = flap;
	if (health <= 0) { tickDying(); return; }
	flap += 0.045f + Mth::Max(0.0f, yd) * 0.12f;
	if (Mth::floor(flap) != Mth::floor(oFlap)) level->playSound(this, "mob.dragonwing", 2, 0.7f);
	if (level->isClientSide) return;
	if (contactDelay > 0) --contactDelay;

	if (diving) {
		Player* p = level->getNearestTarget(this, 150);
		if (p) { tx = p->x; ty = p->y; tz = p->z; } else targetTime = 0;
	}
	if (!diving && tickCount % 20 == 0 && random.nextInt(20) == 0) if (Player* p = level->getNearestTarget(this, 64)) { // spits its breath from afar
		Fireball* ball = new Fireball(level, this, false);
		ball->setBreath();
		const float yr = yRot * Mth::PI / 180;
		ball->setPos(x - Mth::sin(yr) * 5, y + 1, z + Mth::cos(yr) * 5);
		ball->shoot(p->x - ball->x, p->y - 1 - ball->y, p->z - ball->z, 1.1f, 1);
		level->addEntity(ball);
		level->playSound(this, "entity.enderdragon_fireball.shoot", 10, 1);
	}
	const float dx = tx - x, dy = ty - y, dz = tz - z;
	const float dist = Mth::sqrt(dx * dx + dy * dy + dz * dz);
	if (--targetTime <= 0 || dist < (diving ? 3 : 8)) pickTarget();

	// Steer: turn towards the target, always moving forwards
	float want = Mth::atan2(dz, dx) * 180 / Mth::PI - 90, turn = want - yRot;
	while (turn < -180) turn += 360;
	while (turn >= 180) turn -= 360;
	const float rate = diving ? 7.0f : 4.5f;
	yRot += Mth::clamp(turn, -rate, rate);
	yBodyRot = yRot;
	const float speed = diving ? 0.85f : 0.62f, yr = yRot * Mth::PI / 180;
	xd += (-Mth::sin(yr) * speed - xd) * 0.12f;
	zd += (Mth::cos(yr) * speed - zd) * 0.12f;
	yd += (Mth::clamp(dy * 0.05f, -0.5f, 0.4f) - yd) * 0.12f;
	xRot = Mth::clamp(-yd * 60, -35.0f, 35.0f);
	setPos(x + xd, y + yd, z + zd);

	// Heal from the nearest crystal in range
	if (tickCount % 10 == 0) {
		Entity* best = NULL;
		float bestDist = 48 * 48;
		for (unsigned i = 0; i < level->entities.size(); ++i) {
			Entity* e = level->entities[i];
			if (!e->isEntityType(EntityTypes::IdEnderCrystal) || e->removed) continue;
			const float d = e->distanceToSqr(this);
			if (d < bestDist) { bestDist = d; best = e; }
		}
		crystalId = best ? best->entityId : 0;
		if (best && health < getMaxHealth()) ++health;
	}

	// Anything it flies through gets thrown
	if (contactDelay == 0) {
		for (unsigned i = 0; i < level->players.size(); ++i) {
			Player* p = level->players[i];
			if (!p->isAlive() || p->abilities.invulnerable || !bb.grow(1, 0.5f, 1).intersects(p->bb)) continue;
			p->hurt(this, 8);
			const float px = p->x - x, pz = p->z - z, d = Mth::sqrt(px * px + pz * pz) + 0.1f;
			p->xd += px / d * 0.9f; p->zd += pz / d * 0.9f; p->yd = 0.45f;
			contactDelay = 20;
			diving = false;
			targetTime = 0;
		}
	}
}

bool EnderDragon::hurt(Entity* source, int dmg) {
	if (source == NULL || dmg <= 0) return false; // only fights count, not the void or explosions
	const bool hit = super::hurt(source, dmg);
	if (hit) { diving = false; targetTime = 0; }
	return hit;
}

/// Rises, comes apart, and leaves the way home
void EnderDragon::tickDying() {
	crystalId = 0;
	deathTime = 0; // Mob would delete it after a second; this takes longer
	++dying;
	flap += 0.02f;
	setPos(x, y + 0.1f, z);
	yRot += 6; yBodyRot = yRot;
	{
		const float px = x + (random.nextFloat() - 0.5f) * 8, py = y + 2 + (random.nextFloat() - 0.5f) * 4, pz = z + (random.nextFloat() - 0.5f) * 8;
		if (dying >= 140) level->addParticle(PARTICLETYPE(hugeexplosion), px, py, pz, 0, 0, 0);
		else level->addParticle(PARTICLETYPE(largeexplode), px, py, pz, 0, 0, 0);
	}
	if (dying % 20 == 0) level->playSound(this, "random.explode", 3, 0.6f + dying / 400.0f);
	// 12000 points for the dragon, most of them at the end
	if (!level->isClientSide && dying >= 100 && dying < 160 && dying % 5 == 0) ExperienceOrb::spawn(level, x, y, z, 960);
	if (dying < 160 || level->isClientSide) return;
	ExperienceOrb::spawn(level, x, y, z, 2400);
	StructureBuilder::openExitPortal(level);
	remove();
}
