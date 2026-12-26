#include "ExperienceOrb.h"
#include "EntityTypes.h"
#include "player/Player.h"
#include "../level/Level.h"
#include "../level/material/Material.h"
#include "../level/tile/Tile.h"
#include "../phys/HitResult.h"
#include "../../nbt/CompoundTag.h"
#include "../../util/Mth.h"

static const int SIZES[] = { 2477, 1237, 617, 307, 149, 73, 37, 17, 7, 3, 1 };

ExperienceOrb::ExperienceOrb(Level* level): super(level), value(1) { init(); }
ExperienceOrb::ExperienceOrb(Level* level, float x_, float y_, float z_, int v): super(level), value(v) {
	init();
	setPos(x_, y_, z_);
	xo = xOld = x; yo = yOld = y; zo = zOld = z;
	xd = (level->random.nextFloat() - 0.5f) * 0.2f;
	yd = level->random.nextFloat() * 0.2f;
	zd = (level->random.nextFloat() - 0.5f) * 0.2f;
}

void ExperienceOrb::init() {
	entityRendererId = ER_XPORB_RENDERER;
	setSize(0.5f, 0.5f);
	heightOffset = bbHeight / 2;
	age = 0;
	wait = 10;
}

void ExperienceOrb::spawn(Level* level, float x, float y, float z, int amount) {
	if (level->isClientSide) return;
	while (amount > 0) {
		int n = 0;
		while (SIZES[n] > amount) ++n;
		amount -= SIZES[n];
		level->addEntity(new ExperienceOrb(level, x, y, z, SIZES[n]));
	}
}

int ExperienceOrb::getEntityTypeId() const { return EntityTypes::IdExperienceOrb; }
int ExperienceOrb::icon() const { for (int i = 0; i < 11; ++i) if (value >= SIZES[i]) return 10 - i; return 0; }

void ExperienceOrb::tick() {
	super::tick();
	if (wait > 0) --wait;
	xo = x; yo = y; zo = z;
	yd -= 0.03f;
	if (level->getMaterial(Mth::floor(x), Mth::floor(y), Mth::floor(z)) == Material::lava) yd = 0.2f;
	for (unsigned i = 0; i < level->players.size(); ++i) {
		Player* p = level->players[i];
		const float dx = (p->x - x) / 8, dy = (p->y - 0.8f - y) / 8, dz = (p->z - z) / 8;
		const float d = Mth::sqrt(dx * dx + dy * dy + dz * dz);
		if (d >= 1 || d < 0.001f || !p->isAlive()) continue;
		const float pull = (1 - d) * (1 - d) * 0.1f / d;
		xd += dx * pull; yd += dy * pull; zd += dz * pull;
	}
	move(xd, yd, zd);
	float f = 0.98f;
	if (onGround) {
		const int t = level->getTile(Mth::floor(x), Mth::floor(bb.y0) - 1, Mth::floor(z));
		f = (t > 0 ? Tile::tiles[t]->friction : 0.6f) * 0.98f;
	}
	xd *= f; yd *= 0.98f; zd *= f;
	if (onGround) yd *= -0.9f;
	if (++age >= 6000) remove();
}

void ExperienceOrb::playerTouch(Player* p) {
	if (level->isClientSide || wait > 0 || p->takeXpDelay > 0 || !p->isAlive()) return;
	p->takeXpDelay = 2;
	level->playSound(this, "random.orb", 0.15f, 0.5f * ((level->random.nextFloat() - level->random.nextFloat()) * 0.7f + 1.8f));
	p->giveExperience(p->mend(value));
	remove();
}

void ExperienceOrb::readAdditionalSaveData(CompoundTag* tag) { age = tag->getShort("Age"); value = tag->getShort("Value"); }
void ExperienceOrb::addAdditonalSaveData(CompoundTag* tag) { tag->putShort("Age", (short)age); tag->putShort("Value", (short)value); }

void ThrownXpBottle::init() { entityRendererId = ER_XPBOTTLE_RENDERER; }
int ThrownXpBottle::getEntityTypeId() const { return EntityTypes::IdXpBottle; }
void ThrownXpBottle::onHit(const HitResult& res) {
	if (level->isClientSide || removed) return;
	level->playSound(this, "entity.splash_potion.break", 1, level->random.nextFloat() * 0.1f + 0.9f);
	for (int i = 0; i < 8; ++i) level->addParticle(PARTICLETYPE(iconcrack), x, y, z, level->random.nextGaussian() * 0.15f, level->random.nextFloat() * 0.2f, level->random.nextGaussian() * 0.15f, 438);
	for (int i = 0; i < 100; ++i) {
		const float a = level->random.nextFloat() * 6.283f, r = level->random.nextFloat() * 4;
		level->addParticle(PARTICLETYPE(spell), x + Mth::cos(a) * r * 0.1f, y + 0.3f, z + Mth::sin(a) * r * 0.1f, Mth::cos(a) * r, 0.01f + level->random.nextFloat() * 0.5f, Mth::sin(a) * r, 0x385DC6 | (int)(r * 16) << 24);
	}
	ExperienceOrb::spawn(level, x, y, z, 3 + level->random.nextInt(5) + level->random.nextInt(5));
	remove();
}
