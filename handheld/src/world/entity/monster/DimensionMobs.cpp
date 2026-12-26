#include "DimensionMobs.h"
#include "../player/Player.h"
#include "../projectile/Fireball.h"
#include "../../Difficulty.h"
#include "../../item/Item.h"
#include "../../level/Level.h"
#include "../../level/dimension/Dimension.h"
#include "../../level/tile/Tile.h"
#include "../../../nbt/CompoundTag.h"

//
// Ghast
//
Ghast::Ghast(Level* level)
:	super(level), charge(0), xTarget(0), yTarget(0), zTarget(0), wander(0)
{
	entityRendererId = ER_GHAST_RENDERER;
	textureName = "mob/ghast.png";
	fireImmune = true;
	setSize(4, 4);
}

bool Ghast::canSpawn() {
	return level->difficulty > Difficulty::PEACEFUL && random.nextInt(8) == 0
		&& level->isUnobstructed(bb) && level->getCubes(this, bb).empty() && !level->containsAnyLiquid(bb);
}

void Ghast::tick() {
	super::tick();
	if (!level->isClientSide && level->difficulty == Difficulty::PEACEFUL) remove();
}

bool Ghast::canReach(float tx, float ty, float tz, float dist) {
	const float sx = (tx - x) / dist, sy = (ty - y) / dist, sz = (tz - z) / dist;
	AABB box = bb;
	for (float d = 1; d < dist; d += 2) {
		if (!level->getCubes(this, box.cloneMove(sx * d, sy * d, sz * d)).empty()) return false;
	}
	return true;
}

void Ghast::updateAi() {
	noActionTime++;
	checkDespawn(level->getNearestPlayer(this, -1));

	float dx = xTarget - x, dy = yTarget - y, dz = zTarget - z;
	float dist = Mth::sqrt(dx * dx + dy * dy + dz * dz);
	if (dist < 1 || dist > 60) {
		xTarget = x + (random.nextFloat() * 2 - 1) * 16;
		yTarget = Mth::clamp(y + (random.nextFloat() * 2 - 1) * 12, 36.0f, 112.0f);
		zTarget = z + (random.nextFloat() * 2 - 1) * 16;
	} else if (wander-- <= 0) {
		wander = 2 + random.nextInt(5);
		if (canReach(xTarget, yTarget, zTarget, dist)) {
			xd += dx / dist * 0.1f;
			yd += dy / dist * 0.1f;
			zd += dz / dist * 0.1f;
		} else {
			xTarget = x; yTarget = y; zTarget = z;
		}
	}

	Player* target = level->getNearestTarget(this, 48);
	if (target && canSee(target)) {
		const float px = target->x - x, pz = target->z - z;
		yBodyRot = yRot = -Mth::atan2(px, pz) * 180 / Mth::PI;
		++charge;
		if (charge == 10) level->playSound(this, "mob.ghasthurt", getSoundVolume(), 1.4f);
		if (charge >= 20) {
			const float yr = yRot * Mth::PI / 180;
			Fireball* ball = new Fireball(level, this, true);
			ball->setPos(x - Mth::sin(yr) * 3, y + 1.5f, z + Mth::cos(yr) * 3);
			ball->xo = ball->xOld = ball->x; ball->yo = ball->yOld = ball->y; ball->zo = ball->zOld = ball->z;
			ball->shoot(target->x - ball->x, target->y - 0.8f - ball->y, target->z - ball->z, 0.9f, 0.5f);
			level->addEntity(ball);
			level->playSound(this, "mob.fireball", getSoundVolume(), 0.8f);
			charge = -40;
		}
	} else {
		yBodyRot = yRot = -Mth::atan2(xd, zd) * 180 / Mth::PI;
		if (charge > 0) --charge;
		if (charge < 0) ++charge;
	}
}

void Ghast::dropDeathLoot() {
	for (int i = random.nextInt(2); i > 0; --i) spawnAtLocation(Item::ghastTear->id, 1);
	for (int i = random.nextInt(3); i > 0; --i) spawnAtLocation(Item::sulphur->id, 1);
}

//
// Blaze
//
Blaze::Blaze(Level* level): super(level), burst(0)
{
	entityRendererId = ER_BLAZE_RENDERER;
	textureName = "mob/blaze.png";
	fireImmune = true;
	attackDamage = 6;
}

bool Blaze::canSpawn() {
	// fortress floors are lit by the blazes' own glow, so don't ask for darkness
	return level->difficulty > Difficulty::PEACEFUL && level->isUnobstructed(bb)
		&& level->getCubes(this, bb).empty() && !level->containsAnyLiquid(bb);
}

void Blaze::aiStep() {
	if (!level->isClientSide) {
		if (isInWater() || level->weather.wet(level, this)) hurt(NULL, 1);
		// float up to the target's eye level, and never fall fast
		Entity* target = getAttackTarget();
		if (target && target->y + 1 > y && yd < 0.3f) yd += (0.3f - yd) * 0.3f;
		if (!onGround && yd < 0) yd *= 0.6f;
	}
	if (random.nextInt(24) == 0) level->playSound(this, "entity.blaze.burn", 1 + random.nextFloat(), random.nextFloat() * 0.7f + 0.3f);
	for (int i = 0; i < 2; ++i)
		level->addParticle(PARTICLETYPE(largesmoke), x + (random.nextFloat() - 0.5f) * bbWidth, y - heightOffset + random.nextFloat() * bbHeight, z + (random.nextFloat() - 0.5f) * bbWidth, 0, 0, 0);
	super::aiStep();
}

void Blaze::checkHurtTarget(Entity* target, float d) {
	if (d < 2 && target->bb.y1 > bb.y0 && target->bb.y0 < bb.y1) {
		super::checkHurtTarget(target, d);
	} else if (d < 30 && attackTime <= 0) {
		if (++burst == 1) attackTime = 40;      // wind up
		else if (burst <= 4) attackTime = 6;
		else { attackTime = 80; burst = 0; }
		if (burst > 1) {
			Fireball* ball = new Fireball(level, this, false);
			ball->shoot(target->x - x, target->y - 0.4f - ball->y, target->z - z, 0.9f, 4);
			level->addEntity(ball);
			level->playSound(this, "mob.fireball", 0.8f, 1.2f);
		}
	}
	holdGround = d < 12;
}

void Blaze::dropDeathLoot() {
	for (int i = random.nextInt(2) + (random.nextInt(3) == 0); i > 0; --i) spawnAtLocation(Item::blazeRod->id, 1);
}

//
// Magma cube
//
MagmaCube::MagmaCube(Level* level)
:	super(level), size(1), squish(0), oSquish(0), jumpDelay(random.nextInt(20) + 10)
{
	entityRendererId = ER_MAGMACUBE_RENDERER;
	textureName = "mob/magmacube.png";
	fireImmune = true;
	setCubeSize(1 << random.nextInt(3));
}

void MagmaCube::setCubeSize(int s) {
	size = s;
	setSize(0.6f * s, 0.6f * s);
	setPos(x, y, z);
	health = getMaxHealth();
}

bool MagmaCube::canSpawn() {
	return level->difficulty > Difficulty::PEACEFUL && level->isUnobstructed(bb)
		&& level->getCubes(this, bb).empty() && !level->containsAnyLiquid(bb);
}

void MagmaCube::tick() {
	const bool wasOnGround = onGround;
	oSquish = squish;
	super::tick();
	if (onGround && !wasOnGround) {
		squish = -0.5f;
		level->playSound(this, "mob.magmacube", 0.4f * size, 1.0f);
		for (int i = 0; i < size * 8; ++i)
			level->addParticle(PARTICLETYPE(flame), x + (random.nextFloat() - 0.5f) * bbWidth, bb.y0 + 0.1f, z + (random.nextFloat() - 0.5f) * bbWidth, 0, 0, 0);
	} else if (!onGround && wasOnGround) squish = 1;
	squish *= 0.8f;
	if (!level->isClientSide && level->difficulty == Difficulty::PEACEFUL) remove();
}

void MagmaCube::updateAi() {
	noActionTime++;
	Player* player = level->getNearestTarget(this, 16);
	checkDespawn(level->getNearestPlayer(this, -1));
	if (player) lookAt(player, 20, 20);
	if (onGround && jumpDelay-- <= 0) {
		jumpDelay = random.nextInt(20) + 20;
		if (player) jumpDelay /= 2;
		else yRot += (random.nextFloat() - 0.5f) * 120;
		jumping = true;
		xxa = 1 - random.nextFloat() * 2;
		yya = (float)size;
	} else {
		jumping = false;
		if (onGround) xxa = yya = 0;
	}
}

void MagmaCube::playerTouch(Player* player) {
	if (health <= 0 || level->isClientSide) return;
	if (canSee(player) && distanceTo(player) < 0.6f * size + 1.2f)
		player->hurt(this, size + 2);
}

void MagmaCube::die(Entity* source) {
	if (size > 1 && !level->isClientSide) {
		for (int i = 0; i < 2 + random.nextInt(3); ++i) {
			MagmaCube* c = new MagmaCube(level);
			c->setCubeSize(size / 2);
			c->moveTo(x + ((i & 1) - 0.5f) * size / 4.0f, y + 0.5f, z + (i / 2 - 0.5f) * size / 4.0f, random.nextFloat() * 360, 0);
			level->addEntity(c);
		}
	}
	super::die(source);
}

void MagmaCube::dropDeathLoot() {
	if (size > 1 && random.nextInt(4) == 0) spawnAtLocation(Item::magmaCream->id, 1);
}

void MagmaCube::addAdditonalSaveData(CompoundTag* tag) {
	super::addAdditonalSaveData(tag);
	tag->putInt("Size", size);
}

void MagmaCube::readAdditionalSaveData(CompoundTag* tag) {
	setCubeSize(Mth::clamp(tag->getInt("Size"), 1, 4));
	super::readAdditionalSaveData(tag);
}

//
// Enderman
//
Enderman::Enderman(Level* level): super(level), anger(0), stare(0)
{
	entityRendererId = ER_ENDERMAN_RENDERER;
	textureName = "mob/enderman.png";
	runSpeed = 0.4f;
	attackDamage = 7;
	footSize = 1;
	setSize(0.6f, 2.9f);
}

/// The End has no ceiling, so the light engine calls it bright; they live there anyway
bool Enderman::canSpawn() {
	return level->dimension->id == Dimension::END ? Mob::canSpawn() && y > 40 : super::canSpawn();
}

bool Enderman::isStaredAtBy(Player* player) {
	Vec3 look = player->getViewVector(1).normalized();
	Vec3 to(x - player->x, bb.y0 + 2.55f - player->y, z - player->z);
	const float dist = to.length();
	if (dist < 0.1f) return false;
	const float dot = (look.x * to.x + look.y * to.y + look.z * to.z) / dist;
	return dot > 1 - 0.025f / dist && player->canSee(this);
}

Entity* Enderman::findAttackTarget() {
	Player* player = level->getNearestTarget(this, 48);
	if (!player) return NULL;
	if (anger > 0) return player;
	if (isStaredAtBy(player)) {
		if (++stare < 5) return NULL;
		stare = 0;
		anger = 20 * 30;
		level->playSound(this, "mob.endermanhurt", 1.5f, 0.6f);
		return player;
	}
	stare = 0;
	return NULL;
}

void Enderman::aiStep() {
	if (!level->isClientSide) {
		if (isInWater() || level->weather.wet(level, this)) { hurt(NULL, 1); anger = 0; attackTargetId = 0; teleport(); }
		if (level->isDay() && level->dimension->mayRespawn() && random.nextInt(100) == 0
			&& level->canSeeSky(Mth::floor(x), Mth::floor(y), Mth::floor(z))) {
			anger = 0; attackTargetId = 0; teleport();
		}
		if (anger > 0) {
			--anger;
			runSpeed = 1.1f;
			Entity* t = getAttackTarget();
			if (t && t->distanceTo(this) > 12 && random.nextInt(30) == 0) teleportNear(t);
			if (anger == 0) attackTargetId = 0;
		} else
			runSpeed = 0.4f;
	}
	for (int i = 0; i < 2; ++i)
		level->addParticle(PARTICLETYPE(portal), x + (random.nextFloat() - 0.5f) * bbWidth, bb.y0 + random.nextFloat() * bbHeight - 0.25f, z + (random.nextFloat() - 0.5f) * bbWidth, (random.nextFloat() - 0.5f) * 2, -random.nextFloat(), (random.nextFloat() - 0.5f) * 2);
	super::aiStep();
}

bool Enderman::hurt(Entity* source, int dmg) {
	// arrows and other missiles never connect
	if (source && !source->isMob()) {
		for (int i = 0; i < 32; ++i) if (teleport()) return false;
		return false;
	}
	if (!super::hurt(source, dmg)) return false;
	if (source && source->isPlayer()) anger = 20 * 30;
	if (random.nextInt(3) == 0) teleport();
	return true;
}

bool Enderman::teleport() {
	return teleportTo(x + (random.nextFloat() - 0.5f) * 48, y + random.nextInt(32) - 16, z + (random.nextFloat() - 0.5f) * 48);
}

bool Enderman::teleportNear(Entity* e) {
	return teleportTo(e->x + (random.nextFloat() - 0.5f) * 8, e->y + random.nextInt(8) - 2, e->z + (random.nextFloat() - 0.5f) * 8);
}

bool Enderman::teleportTo(float tx, float ty, float tz) {
	const float ox = x, oy = y, oz = z;
	const int xt = Mth::floor(tx), zt = Mth::floor(tz);
	int yt = Mth::clamp(Mth::floor(ty), 2, 120);
	if (xt < 2 || zt < 2 || xt > LEVEL_WIDTH - 2 || zt > LEVEL_DEPTH - 2) return false;
	while (yt > 2 && !level->isSolidBlockingTile(xt, yt - 1, zt)) --yt;
	if (yt <= 2) return false;
	moveTo(xt + 0.5f, (float)yt, zt + 0.5f, yRot, xRot);
	if (!level->getCubes(this, bb).empty() || level->containsAnyLiquid(bb)) {
		setPos(ox, oy, oz);
		xo = xOld = ox; yo = yOld = oy; zo = zOld = oz;
		return false;
	}
	for (int i = 0; i < 128; ++i) {
		const float t = i / 127.0f;
		level->addParticle(PARTICLETYPE(portal), ox + (x - ox) * t + (random.nextFloat() - 0.5f) * bbWidth * 2, oy + (y - oy) * t + random.nextFloat() * bbHeight, oz + (z - oz) * t + (random.nextFloat() - 0.5f) * bbWidth * 2,
			(random.nextFloat() - 0.5f) * 0.2f, (random.nextFloat() - 0.5f) * 0.2f, (random.nextFloat() - 0.5f) * 0.2f);
	}
	level->playSound(ox, oy, oz, "entity.endermen.teleport", 1, 1);
	level->playSound(this, "entity.endermen.teleport", 1, 1);
	return true;
}

void Enderman::dropDeathLoot() {
	for (int i = random.nextInt(2) + (random.nextInt(3) == 0); i > 0; --i) spawnAtLocation(Item::enderPearl->id, 1);
}

void Enderman::addAdditonalSaveData(CompoundTag* tag) {
	super::addAdditonalSaveData(tag);
	tag->putShort("Anger", (short)anger);
}

void Enderman::readAdditionalSaveData(CompoundTag* tag) {
	super::readAdditionalSaveData(tag);
	anger = tag->getShort("Anger");
}
