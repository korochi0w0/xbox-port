#include "JavaMobs.h"
#include "MobFactory.h"
#include "player/Player.h"
#include "player/Inventory.h"
#include "projectile/Arrow.h"
#include "projectile/Snowball.h"
#include "projectile/Fireball.h"
#include "projectile/ThrownPotion.h"
#include "../Difficulty.h"
#include "../item/Item.h"
#include "../item/JavaItems.h"
#include "../item/ItemInstance.h"
#include "../level/Level.h"
#include "../level/material/Material.h"
#include "../level/tile/Tile.h"
#include "../../nbt/CompoundTag.h"

typedef MobTypes M;
typedef MobKind K;

#define J "mob/java/"
const MobKind MobKind::LIST[] = {
	// id, name, sound, texture, width, height, shadow, health, damage, speed, flags, egg colours, drops, experience
	{ M::Squid, "Squid", "squid", J "squid.png", 0.8f, 0.8f, 0.7f, 10, 0, 0.7f, K::SWIMS, 2243405, 7375001, 0, 0, 0, 0, 0, 0, 1 },
	{ M::Wolf, "Wolf", "wolf", J "wolf/wolf.png", 0.6f, 0.85f, 0.5f, 8, 4, 0.75f, K::NEUTRAL | K::TAMES | K::CREATURE, 0xD7D3D3, 13545366, 0, 0, 0, 0, 0, 0, 1 },
	{ M::Ocelot, "Ocelot", "cat", J "cat/ocelot.png", 0.6f, 0.7f, 0.4f, 10, 3, 0.75f, K::TAMES | K::CREATURE, 15720061, 5653556, 0, 0, 0, 0, 0, 0, 1 },
	{ M::Rabbit, "Rabbit", "rabbit", J "rabbit/brown.png", 0.4f, 0.5f, 0.3f, 3, 0, 0.8f, K::HOPS | K::CREATURE, 10051392, 7555121, 415, 0, 1, 411, 0, 1, 1 },
	{ M::Horse, "Horse", "horse", J "horse/horse_brown.png", 1.4f, 1.6f, 0.75f, 24, 0, 0.7f, K::RIDDEN | K::CREATURE, 12623485, 0xEEE500, 334, 0, 2, 0, 0, 0, 1 },
	{ M::Donkey, "Donkey", "donkey", J "horse/donkey.png", 1.4f, 1.6f, 0.75f, 22, 0, 0.6f, K::RIDDEN | K::CREATURE, 5457209, 8811878, 334, 0, 2, 0, 0, 0, 1 },
	{ M::Mule, "Mule", "mule", J "horse/mule.png", 1.4f, 1.6f, 0.75f, 22, 0, 0.6f, K::RIDDEN | K::CREATURE, 1769984, 5321501, 334, 0, 2, 0, 0, 0, 1 },
	{ M::SkeletonHorse, "Skeleton Horse", "skeleton_horse", J "horse/horse_skeleton.png", 1.4f, 1.6f, 0.75f, 15, 0, 0.6f, K::RIDDEN | K::CREATURE | K::UNDEAD, 6842447, 15066584, 352, 0, 2, 0, 0, 0, 1 },
	{ M::ZombieHorse, "Zombie Horse", "zombie_horse", J "horse/horse_zombie.png", 1.4f, 1.6f, 0.75f, 15, 0, 0.6f, K::RIDDEN | K::CREATURE | K::UNDEAD, 3232308, 9945732, 367, 0, 2, 0, 0, 0, 1 },
	{ M::Llama, "Llama", "llama", J "llama/llama.png", 0.9f, 1.87f, 0.7f, 22, 1, 0.5f, K::NEUTRAL | K::RANGED | K::CREATURE, 12623485, 10051392, 334, 0, 2, 0, 0, 0, 1 },
	{ M::Parrot, "Parrot", "parrot", J "parrot/parrot_red_blue.png", 0.5f, 0.9f, 0.3f, 6, 0, 0.6f, K::FLIES | K::TAMES | K::CREATURE, 894731, 0xFF0000, 288, 1, 2, 0, 0, 0, 1 },
	{ M::PolarBear, "Polar Bear", "polar_bear", J "bear/polarbear.png", 1.3f, 1.4f, 0.7f, 30, 6, 0.7f, K::NEUTRAL | K::CREATURE, 0xF2F2F2, 0x959590, 349, 0, 2, 0, 0, 0, 1 },
	{ M::Mooshroom, "Mooshroom", "cow", J "cow/mooshroom.png", 0.9f, 1.4f, 0.7f, 10, 0, 0.6f, K::CREATURE, 10489616, 0xB7B7B7, 334, 0, 2, 363, 1, 3, 1 },
	{ M::Bat, "Bat", "bat", J "bat.png", 0.5f, 0.9f, 0.25f, 6, 0, 0.5f, K::FLIES, 4996656, 986895, 0, 0, 0, 0, 0, 0, 0 },
	{ M::Villager, "Villager", "villager", J "villager/villager.png", 0.6f, 1.95f, 0.5f, 20, 0, 0.5f, K::FARM, 5651507, 12422002, 0, 0, 0, 0, 0, 0, 0 },
	{ M::IronGolem, "Iron Golem", "irongolem", J "iron_golem.png", 1.4f, 2.7f, 0.5f, 100, 14, 0.5f, K::GOLEM | K::NEUTRAL, 0xDBCDC1, 0x7A9A5A, 265, 3, 5, 38, 0, 2, 0 },
	{ M::SnowMan, "Snow Golem", "snowman", J "snowman.png", 0.7f, 1.9f, 0.5f, 4, 0, 0.5f, K::GOLEM | K::RANGED, 0xF0FDFD, 0xE38A1D, 332, 0, 15, 0, 0, 0, 0 },

	{ M::Slime, "Slime", "slime", J "slime/slime.png", 0.51f, 0.51f, 0.25f, 1, 1, 0.5f, K::HOSTILE | K::HOPS, 5349438, 8306542, 341, 0, 2, 0, 0, 0, 1 },
	{ M::CaveSpider, "Cave Spider", "spider", J "spider/cave_spider.png", 0.7f, 0.5f, 0.5f, 12, 2, 0.6f, K::HOSTILE, 803406, 11013646, 287, 0, 2, 375, 0, 1, 5 },
	{ M::Silverfish, "Silverfish", "silverfish", J "silverfish.png", 0.4f, 0.3f, 0.3f, 8, 1, 0.55f, K::HOSTILE, 0x6E6E6E, 0x303030, 0, 0, 0, 0, 0, 0, 5 },
	{ M::Endermite, "Endermite", "endermite", J "endermite.png", 0.4f, 0.3f, 0.3f, 8, 2, 0.55f, K::HOSTILE, 0x161616, 0x6E6E6E, 0, 0, 0, 0, 0, 0, 3 },
	{ M::Witch, "Witch", "witch", J "witch.png", 0.6f, 1.95f, 0.5f, 26, 0, 0.55f, K::HOSTILE | K::RANGED, 0x340000, 5349438, 0, 0, 0, 0, 0, 0, 5 },
	{ M::Guardian, "Guardian", "guardian", J "guardian.png", 0.85f, 0.85f, 0.5f, 30, 6, 0.8f, K::HOSTILE | K::SWIMS | K::RANGED, 5931634, 15826224, 409, 0, 2, 349, 0, 1, 10 },
	{ M::ElderGuardian, "Elder Guardian", "elder_guardian", J "guardian_elder.png", 1.99f, 1.99f, 1.2f, 80, 8, 0.6f, K::HOSTILE | K::SWIMS | K::RANGED, 13552826, 7632531, 409, 0, 2, 410, 0, 1, 10 },
	{ M::Husk, "Husk", "husk", J "zombie/husk.png", 0.6f, 1.95f, 0.5f, 20, 3, 0.5f, K::HOSTILE | K::UNDEAD, 7958625, 15125652, 367, 0, 2, 0, 0, 0, 5 },
	{ M::Stray, "Stray", "stray", J "skeleton/stray.png", 0.6f, 1.99f, 0.5f, 20, 2, 0.55f, K::HOSTILE | K::UNDEAD | K::BURNS | K::RANGED, 0x617677, 0xDDEAEA, 262, 0, 2, 352, 0, 2, 5 },
	{ M::WitherSkeleton, "Wither Skeleton", "wither_skeleton", J "skeleton/wither_skeleton.png", 0.7f, 2.4f, 0.5f, 20, 8, 0.6f, K::HOSTILE | K::UNDEAD | K::FIREPROOF, 0x141414, 0x474D4D, 263, 0, 1, 352, 0, 2, 5 },
	{ M::ZombieVillager, "Zombie Villager", "zombie_villager", J "zombie_villager/zombie_villager.png", 0.6f, 1.95f, 0.5f, 20, 3, 0.5f, K::HOSTILE | K::UNDEAD | K::BURNS, 5651507, 7969893, 367, 0, 2, 0, 0, 0, 5 },
	{ M::Vindicator, "Vindicator", "vindication_illager", J "illager/vindicator.png", 0.6f, 1.95f, 0.5f, 24, 13, 0.75f, K::HOSTILE, 0x959B9B, 2580065, 388, 0, 1, 0, 0, 0, 5 },
	{ M::Evoker, "Evoker", "evocation_illager", J "illager/evoker.png", 0.6f, 1.95f, 0.5f, 24, 6, 0.6f, K::HOSTILE | K::RANGED, 0x959B9B, 1973274, 388, 0, 1, 449, 1, 1, 10 },
	{ M::Illusioner, "Illusioner", "illusion_illager", J "illager/illusionist.png", 0.6f, 1.95f, 0.5f, 32, 4, 0.6f, K::HOSTILE | K::RANGED, 0x135893, 0x959B9B, 0, 0, 0, 0, 0, 0, 5 },
	{ M::Vex, "Vex", "vex", J "illager/vex.png", 0.4f, 0.8f, 0.3f, 14, 9, 0.7f, K::HOSTILE | K::FLIES, 8032420, 15265265, 0, 0, 0, 0, 0, 0, 3 },
	{ M::Shulker, "Shulker", "shulker", J "shulker/shulker_purple.png", 1, 1, 0, 30, 4, 0, K::HOSTILE | K::STILL | K::RANGED | K::FIREPROOF, 9725844, 5060690, 450, 0, 1, 0, 0, 0, 5 },
	{ M::Wither, "Wither", "wither", J "wither/wither.png", 0.9f, 3.5f, 1, 300, 8, 0.6f, K::HOSTILE | K::FLIES | K::UNDEAD | K::RANGED | K::FIREPROOF, 0x141414, 0x4D72A0, 399, 1, 1, 0, 0, 0, 50 },
	{ M::Giant, "Giant", "zombie", J "zombie/zombie.png", 3.6f, 11.7f, 3, 100, 50, 0.6f, K::HOSTILE | K::UNDEAD, 44975, 7969893, 0, 0, 0, 0, 0, 0, 5 },
};
int MobKind::count() { return sizeof(LIST) / sizeof(LIST[0]); }

const MobKind* MobKind::get(int id) {
	for (int i = 0; i < count(); ++i) if (LIST[i].id == id) return &LIST[i];
	return NULL;
}

enum { BONE = 352, LEAD = 420, SADDLE = 329, BOWL = 281, STEW = 282, SHEARS = 359, BUCKET = 325, MILK = 335, INK = 351, TOTEM = 449, RABBIT_FOOT = 414, SKULL = 397, COOKIE = 357 };

JavaMob::JavaMob(Level* level, int type)
:	super(level), kind(*MobKind::get(type)), variant(0), cube(1), rider(0), saddle(false), tame(false), sit(false), rest(false), passive(false), barding(0), squish(0), oSquish(0), trades(0), beam(0), casting(0), spellColor(0), sulk(0), shaking(0), wetFur(false),
	rear(0), oRear(0), graze(0), oGraze(0), tailTime(0), tailSpeed(0.12f), tx(0), ty(0), tz(0), airTime(0), wander(0), phase(0), jumpDelay(20), loveTicks(0), calm(0)
{
	entityRendererId = ER_JAVAMOB_RENDERER;
	textureName = kind.texture;
	runSpeed = kind.speed;
	fireImmune = is(K::FIREPROOF);
	setSize(kind.width, kind.height);
	ambient = snd("ambient");
	variant = random.nextInt(1 << 15);
	if (kind.id == M::Slime) setCubeSize(1 << random.nextInt(3));
	if (kind.id == M::PolarBear || kind.id == M::IronGolem) footSize = 1;
	if (is(K::RIDDEN)) footSize = 1;
	health = getMaxHealth();
}

std::string JavaMob::snd(const char* what) const {
	const char* who = kind.id == M::Slime && cube == 1 ? "small_slime" : kind.id == M::Shulker && graze < 0.1f && what[0] == 'h' ? "shulker" : kind.sound;
	return std::string("entity.") + who + "." + what;
}

int JavaMob::getCreatureBaseType() const {
	return is(K::HOSTILE) ? M::BaseEnemy : is(K::CREATURE) ? M::BaseCreature : kind.id == M::Squid ? M::BaseWaterCreature : 0;
}

int JavaMob::getMaxHealth() {
	if (kind.id == M::Slime) return cube * cube;
	if (kind.id == M::Wolf && tame) return 20;
	return kind.health;
}

void JavaMob::setCubeSize(int s) {
	cube = s;
	setSize(0.51f * s, 0.51f * s);
	setPos(x, y, z);
	health = getMaxHealth();
}

/// Java's green sparkles or thunderclouds over a villager's head
void JavaMob::moodPuff(bool happy) {
	const float px = x + (random.nextFloat() * 2 - 1) * bbWidth, py = bb.y0 + 1 + random.nextFloat() * bbHeight, pz = z + (random.nextFloat() * 2 - 1) * bbWidth;
	const float vx = random.nextGaussian() * 0.02f, vy = random.nextGaussian() * 0.02f, vz = random.nextGaussian() * 0.02f;
	if (happy) level->addParticle(PARTICLETYPE(happyVillager), px, py, pz, vx, vy, vz);
	else level->addParticle(PARTICLETYPE(angryVillager), px, py, pz, vx, vy, vz);
}

void JavaMob::setTame(bool t) {
	tame = t;
	if (kind.id == M::Wolf) health = getMaxHealth();
}

float JavaMob::getHeadHeight() {
	switch (kind.id) {
		case M::Husk: case M::ZombieVillager: case M::Stray: return 1.74f;
		case M::WitherSkeleton: return 2.1f;
		case M::Shulker: return 0.5f;
		case M::Villager: case M::Witch: return 1.62f;
	}
	return super::getHeadHeight();
}

bool JavaMob::angry() {
	if (is(K::HOSTILE)) return attackTargetId != 0;
	return !tame && attackTargetId != 0;
}

int JavaMob::pose() {
	if (!attackTargetId) return 0;
	switch (kind.id) {
		case M::Vindicator: return 1;
		case M::Evoker: return attackTime > 20 ? 2 : 0;
		case M::Illusioner: return 3;
	}
	return 0;
}

std::string JavaMob::getTexture() {
	switch (kind.id) {
		case M::Wolf: return tame ? J "wolf/wolf_tame.png" : attackTargetId ? J "wolf/wolf_angry.png" : textureName;
		case M::Ocelot: { static const char* const T[] = { J "cat/black.png", J "cat/red.png", J "cat/siamese.png" }; return tame ? T[variant % 3] : textureName; }
		case M::Rabbit: { static const char* const T[] = { "brown", "white", "black", "white_splotched", "gold", "salt" }; return std::string(J "rabbit/") + T[variant % 6] + ".png"; }
		case M::Horse: { static const char* const T[] = { "white", "creamy", "chestnut", "brown", "black", "gray", "darkbrown" }; return std::string(J "horse/horse_") + T[variant % 7] + ".png"; }
		case M::Llama: { static const char* const T[] = { "creamy", "white", "brown", "gray" }; return std::string(J "llama/llama_") + T[variant % 4] + ".png"; }
		case M::Parrot: { static const char* const T[] = { "red_blue", "blue", "green", "yellow_blue", "grey" }; return std::string(J "parrot/parrot_") + T[variant % 5] + ".png"; }
		case M::Villager: { static const char* const T[] = { "farmer", "librarian", "priest", "smith", "butcher" }; return std::string(J "villager/") + T[variant % 5] + ".png"; }
		case M::ZombieVillager: { static const char* const T[] = { "farmer", "librarian", "priest", "smith", "butcher" }; return std::string(J "zombie_villager/zombie_") + T[variant % 5] + ".png"; }
		case M::Vex: return attackTargetId ? J "illager/vex_charging.png" : textureName;
		case M::Wither: return phase > 0 && (phase > 80 || phase / 5 % 2 != 1) ? J "wither/wither_invulnerable.png" : textureName;
	}
	return textureName;
}

ItemInstance* JavaMob::getCarriedItem() {
	static ItemInstance bow(261, 1, 0), stone(272, 1, 0), axe(258, 1, 0);
	switch (kind.id) {
		case M::Stray: case M::Illusioner: return &bow;
		case M::WitherSkeleton: return &stone;
		case M::Vindicator: return attackTargetId ? &axe : NULL;
	}
	return NULL;
}

int JavaMob::getXpReward() {
	if (isBaby()) return 0;
	return kind.id == M::Slime ? cube : is(K::CREATURE) ? 1 + random.nextInt(3) : kind.xp;
}

int JavaMob::getMaxSpawnClusterSize() { return kind.id == M::Horse || kind.id == M::Wolf ? 6 : 4; }
int JavaMob::getAmbientSoundInterval() { return is(K::HOSTILE) || kind.id == M::Bat ? 8 * 20 : 12 * 20; }
float JavaMob::getSoundVolume() { return kind.id == M::Bat ? 0.1f : kind.id == M::Squid ? 0.4f : kind.id == M::Slime ? 0.4f * cube : kind.id == M::Llama ? 0.8f : 1; }
const char* JavaMob::getAmbientSound() {
	if ((kind.id == M::Bat && rest) || kind.id == M::IronGolem) return NULL;
	if (kind.id == M::Slime || kind.id == M::Rabbit && random.nextInt(4)) return NULL;
	return ambient.c_str();
}

bool JavaMob::removeWhenFarAway() {
	return is(K::HOSTILE) ? kind.id != M::Wither && kind.id != M::Shulker && kind.id != M::ElderGuardian && kind.id != M::Evoker && kind.id != M::Vindicator && !passive : kind.id == M::Bat || kind.id == M::Squid;
}

float JavaMob::getWalkTargetValue(int x, int y, int z) {
	if (is(K::SWIMS)) return level->getMaterial(x, y, z) == Material::water ? 10.0f : 0.0f;
	if (is(K::HOSTILE)) return 0.5f - level->getBrightness(x, y, z);
	if (is(K::CREATURE)) return super::getWalkTargetValue(x, y, z);
	return 0;
}

bool JavaMob::canSpawn() {
	const int xt = Mth::floor(x), yt = Mth::floor(bb.y0), zt = Mth::floor(z);
	if (!level->isUnobstructed(bb) || !level->getCubes(this, bb).empty()) return false;
	if (is(K::SWIMS)) return level->getMaterial(xt, yt, zt) == Material::water && (kind.id != M::Squid || (yt > 45 && yt < 64));
	if (level->containsAnyLiquid(bb)) return false;
	if (kind.id == M::Bat) return yt < 63 && level->getRawBrightness(xt, yt, zt) <= random.nextInt(4) && random.nextBoolean();
	if (is(K::HOSTILE)) {
		if (level->difficulty == Difficulty::PEACEFUL) return false;
		if (kind.id == M::Slime) {
			// deep down in one chunk of ten, or in a swamp at night
			const unsigned h = (xt >> 4) * 0x4C1906u + (zt >> 4) * 0x5F24Fu + (unsigned)level->getSeed();
			if (yt < 40 && (h * 0x9E3779B1u >> 8) % 10 == 0) return random.nextInt(10) == 0;
			return yt > 50 && yt < 70 && random.nextBoolean() && level->getRawBrightness(xt, yt, zt) <= random.nextInt(8);
		}
		if (level->getBrightness(LightLayer::Sky, xt, yt, zt) > random.nextInt(32)) return false;
		if (kind.id == M::Husk || kind.id == M::Stray) if (!level->canSeeSky(xt, yt, zt)) return false;
		return level->getRawBrightness(xt, yt, zt) <= random.nextInt(8);
	}
	const int under = level->getTile(xt, yt - 1, zt);
	if (kind.id == M::Mooshroom) return under == Tile::mycelium->id && level->getRawBrightness(xt, yt, zt) > 8;
	if (kind.id == M::Parrot) return under == 18 || under == Tile::treeTrunk->id || under == ((Tile*)Tile::grass)->id;
	if (kind.id == M::PolarBear || kind.id == M::Rabbit) return level->getRawBrightness(xt, yt, zt) > 8;
	return is(K::CREATURE) ? super::canSpawn() : true;
}

//
// thinking
//
static Entity* closest(Level* level, Entity* me, float r, bool (*wanted)(Entity*)) {
	EntityList& list = level->getEntities(me, me->bb.grow(r, r / 2, r));
	Entity* best = NULL; float bd = r * r;
	for (unsigned i = 0; i < list.size(); ++i) {
		if (!list[i]->isAlive() || !wanted(list[i])) continue;
		const float d = list[i]->distanceToSqr(me);
		if (d < bd) { bd = d; best = list[i]; }
	}
	return best;
}
static bool isEnemy(Entity* e) { return e->isMob() && e->getCreatureBaseType() == M::BaseEnemy && !e->isEntityType(M::Creeper) && !e->isEntityType(M::Enderman); }
static bool isEnemyOfSnow(Entity* e) { return e->isMob() && e->getCreatureBaseType() == M::BaseEnemy; }
static bool isWolfFood(Entity* e) { return e->isEntityType(M::Sheep) || e->isEntityType(M::Rabbit); }
static bool isCatFood(Entity* e) { return e->isEntityType(M::Chicken); }
static bool isVillager(Entity* e) { return e->isEntityType(M::Villager); }
static bool isLiving(Entity* e) { return e->isMob() && !((Mob*)e)->isUndead() && (!e->isPlayer() || !((Player*)e)->ignoredByMobs()); }

Entity* JavaMob::findAttackTarget() {
	if (tickCount % 10 != entityId % 10 || sit) return NULL;
	switch (kind.id) {
		case M::IronGolem: return closest(level, this, 16, isEnemy);
		case M::SnowMan: return closest(level, this, 10, isEnemyOfSnow);
		case M::Wolf: return tame ? closest(level, this, 8, isEnemy) : random.nextInt(60) == 0 ? closest(level, this, 12, isWolfFood) : NULL;
		case M::Ocelot: return !tame && random.nextInt(60) == 0 ? closest(level, this, 8, isCatFood) : NULL;
		case M::Wither: if (Entity* e = closest(level, this, 24, isLiving)) return e; break;
		case M::ZombieVillager: case M::Husk: if (Entity* e = closest(level, this, 12, isVillager)) return e; break;
		case M::Vindicator: case M::Evoker: case M::Illusioner: if (Entity* e = closest(level, this, 12, isVillager)) return e; break;
	}
	if (!is(K::HOSTILE)) return NULL;
	Player* p = level->getNearestTarget(this, kind.id == M::Giant ? 24.0f : 16.0f);
	return p && !p->effect(MobEffect::INVISIBLE) && canSee(p) ? p : NULL;
}

bool JavaMob::frozen = false;

void JavaMob::updateAi() {
	if (frozen) { xxa = yya = 0; return; }
	if (rider) { noActionTime = 0; return; }
	forgetCreative();
	if (kind.id == M::Wither && phase > 0) { xxa = yya = 0; return; }
	if (sit) {
		Mob::updateAi();
		xxa = yya = 0;
		return;
	}
	if (is(K::FLIES) || is(K::SWIMS)) { flyTowards(); return; }
	if (is(K::STILL)) {
		Entity* t = target();
		if (!t) { t = findAttackTarget(); attackTargetId = t ? t->entityId : 0; }
		else if (!t->isAlive() || distanceTo(t) > 20) attackTargetId = 0;
		else if (canSee(t)) checkHurtTarget(t, distanceTo(t));
		noActionTime++;
		checkDespawn(level->getNearestPlayer(this, -1));
		xxa = yya = 0;
		return;
	}
	if (kind.id == M::Slime) {
		noActionTime++;
		checkDespawn(level->getNearestPlayer(this, -1));
		Entity* t = target();
		if (!t || !t->isAlive()) { t = findAttackTarget(); attackTargetId = t ? t->entityId : 0; }
		if (t) lookAt(t, 20, 20);
		if (onGround && jumpDelay-- <= 0) {
			jumpDelay = random.nextInt(20) + 10;
			if (t) jumpDelay /= 3;
			else yRot += (random.nextFloat() - 0.5f) * 120;
			jumping = true;
			xxa = 1 - random.nextFloat() * 2;
			yya = (float)cube;
			level->playSound(this, snd("jump"), getSoundVolume(), ((random.nextFloat() - random.nextFloat()) * 0.2f + 1) * 0.8f);
		} else {
			jumping = isInWater();
			if (onGround) xxa = yya = 0;
		}
		return;
	}

	if (tame && !attackTargetId) { // keeps up with you
		Player* p = level->getNearestPlayer(this, -1);
		const float d = p ? distanceTo(p) : 0;
		if (d > 14 && d < 60) {
			for (int i = 0; i < 12; ++i) {
				const int xx = Mth::floor(p->x) + random.nextInt(7) - 3, yy = Mth::floor(p->bb.y0) + random.nextInt(3) - 1, zz = Mth::floor(p->z) + random.nextInt(7) - 3;
				if (!level->isSolidBlockingTile(xx, yy - 1, zz) || level->getTile(xx, yy, zz) || level->getTile(xx, yy + 1, zz)) continue;
				moveTo(xx + 0.5f, (float)yy, zz + 0.5f, yRot, xRot);
				break;
			}
		} else if (d > 5 && !isPathFinding() && random.nextInt(5) == 0) {
			Path path;
			level->findPath(&path, this, p, 16, false, false);
			setPath(path);
		}
	}
	super::updateAi();
	if (is(K::HOPS) && onGround && yya > 0) jumping = true;
	if (kind.id == M::CaveSpider && horizontalCollision) jumping = false;
}

// Bats, vexes, parrots, the wither, squid and guardians head straight for a point
void JavaMob::flyTowards() {
	noActionTime++;
	checkDespawn(level->getNearestPlayer(this, -1));
	xxa = yya = 0;
	const bool swims = is(K::SWIMS);
	if (swims && !isInWater()) { // flops about
		if (onGround && kind.id != M::Squid) { yd += 0.4f; xd += (random.nextFloat() - 0.5f) * 0.4f; zd += (random.nextFloat() - 0.5f) * 0.4f; }
		return;
	}
	if (kind.id == M::Bat) {
		const int xt = Mth::floor(x), yt = Mth::floor(bb.y1 + 0.1f), zt = Mth::floor(z);
		if (rest) {
			if (!level->isSolidBlockingTile(xt, yt, zt) || level->getNearestPlayer(this, 4)) { rest = false; level->playSound(this, "entity.bat.takeoff", 0.1f, 1); }
			return;
		}
		if (random.nextInt(100) == 0 && level->isSolidBlockingTile(xt, yt, zt)) { rest = true; return; }
	}
	Entity* t = target();
	if (t && (!t->isAlive() || distanceTo(t) > 32)) { t = NULL; attackTargetId = 0; }
	if (!t && (t = findAttackTarget())) attackTargetId = t->entityId;
	if (t) {
		const float d = distanceTo(t);
		if (canSee(t)) checkHurtTarget(t, d);
		if (!is(K::RANGED)) { tx = t->x; ty = t->y - t->heightOffset + t->bbHeight * 0.5f; tz = t->z; }
		else if (kind.id == M::Wither) { tx = d > 9 ? t->x : x; ty = t->y - t->heightOffset + (health > getMaxHealth() / 2 ? 5.0f : 0.5f); tz = d > 9 ? t->z : z; }
		else if (d < 8) { tx = x; ty = y; tz = z; }
		else { tx = t->x; ty = t->y; tz = t->z; }
		yRot = Mth::atan2(t->z - z, t->x - x) * Mth::RADDEG - 90;
	} else {
		const float dx = tx - x, dy = ty - y, dz = tz - z, d = dx * dx + dy * dy + dz * dz;
		if (--wander <= 0 || d < 1 || d > 1000 || horizontalCollision) {
			wander = 40 + random.nextInt(80);
			tx = x + random.nextInt(15) - 7; tz = z + random.nextInt(15) - 7; ty = y + random.nextInt(9) - 4;
			if (kind.id == M::Parrot) {
				Player* p = tame ? level->getNearestPlayer(this, 40) : NULL;
				if (p && distanceTo(p) > 5) { tx = p->x; ty = p->y + 1; tz = p->z; }
				else { ty = level->getHeightmap(Mth::floor(tx), Mth::floor(tz)) + 1.0f; if (random.nextInt(3) == 0) wander = 200; }
			}
		}
		if (swims && level->getMaterial(Mth::floor(tx), Mth::floor(ty), Mth::floor(tz)) != Material::water) { wander = 0; return; }
	}
	const float dx = tx - x, dy = ty - y, dz = tz - z, d = Mth::sqrt(dx * dx + dy * dy + dz * dz);
	if (d < 0.5f || (kind.id == M::Parrot && onGround && !t && random.nextInt(60))) return;
	const float push = kind.id == M::Squid ? 0.02f : kind.id == M::Bat ? 0.045f : kind.id == M::Wither ? 0.05f : kind.id == M::Vex && t ? 0.05f : 0.03f;
	xd += dx / d * push; zd += dz / d * push;
	yd += dy / d * push * (is(K::FLIES) ? 1.5f : 1.0f);
	if (!t) yRot = Mth::atan2(zd, xd) * Mth::RADDEG - 90;
	yBodyRot += (yRot - yBodyRot) * 0.1f;
	xRot = Mth::clamp(-Mth::atan2(dy, Mth::sqrt(dx * dx + dz * dz)) * Mth::RADDEG, -45.0f, 45.0f);
}

void JavaMob::travel(float xa, float ya) {
	if (is(K::STILL)) { xd = zd = 0; if (!onGround) yd -= 0.08f; move(0, yd, 0); yd *= 0.98f; return; }
	if (is(K::FLIES) || (is(K::SWIMS) && isInWater())) {
		if (rest) xd = yd = zd = 0;
		if (kind.id == M::Vex) noPhysics = true;
		move(xd, yd, zd);
		noPhysics = false;
		xd *= 0.88f; yd *= 0.88f; zd *= 0.88f;
		if (kind.id == M::Parrot && !attackTargetId && wander > 40 && Mth::abs(ty - y) < 2) yd -= 0.02f;
		fallDistance = 0;
		return;
	}
	if (rider) {
		Player* p = (Player*)level->getEntity(rider);
		if (!p || !p->isPlayer() || p->vehicleId != entityId) rider = 0;
		else {
			yRot = p->yRot; xRot = p->xRot * 0.5f; yBodyRot = yRot;
			const float was = walkingSpeed;
			walkingSpeed = 0.1f * (kind.id == M::Horse ? 1.5f + variant / 7 % 8 * 0.12f : 1.3f);
			super::travel(tx * 0.5f, tz > 0 ? tz : tz * 0.25f);
			walkingSpeed = was;
			return;
		}
	}
	super::travel(xa, ya);
}

void JavaMob::steer(Player*, float xa, float ya, bool jump) {
	tx = xa; tz = ya; // where it would have wandered to
	if (!saddle) { // bucks you off until it is tame
		tx = tz = 0;
		return;
	}
	if (jump && onGround) { yd = 0.7f + variant / 56 % 5 * 0.06f; onGround = false; rear = 1; level->playSound(this, "entity.horse.jump", 0.4f, 1); }
}

void JavaMob::jumpFromGround() {
	if (kind.id == M::Slime) yd = 0.42f;
	else if (kind.id == M::Rabbit) { yd = 0.3f; level->playSound(this, "entity.rabbit.jump", 0.25f, getVoicePitch()); }
	else super::jumpFromGround();
}

void JavaMob::causeFallDamage(float distance) {
	if (is(K::FLIES) || is(K::GOLEM) || kind.id == M::Slime || kind.id == M::Ocelot || kind.id == M::Rabbit) return;
	super::causeFallDamage(is(K::RIDDEN) ? distance * 0.5f - 1 : distance);
}

void JavaMob::tick() {
	const bool wasOnGround = onGround;
	oSquish = squish; oRear = rear; oGraze = graze;
	super::tick();
	if (rider) { Entity* r = level->getEntity(rider); if (r && r->isPlayer() && ((Player*)r)->vehicleId == entityId) ((Player*)r)->sitOn(this); }
	airTime = onGround ? 0 : airTime + 1;
	if (kind.id == M::Slime) {
		if (onGround && !wasOnGround) {
			squish = -0.5f;
			level->playSound(this, snd("squish"), getSoundVolume(), ((random.nextFloat() - random.nextFloat()) * 0.2f + 1) / 0.8f);
			for (int i = 0; i < cube * 8; ++i) {
				const float a = random.nextFloat() * 6.2832f, r = cube * 0.5f * (random.nextFloat() * 0.5f + 0.5f);
				level->addParticle(PARTICLETYPE(slime), x + Mth::sin(a) * r, bb.y0, z + Mth::cos(a) * r, 0, 0, 0);
			}
		} else if (!onGround && wasOnGround) squish = 1;
		squish *= 0.6f;
	}
	if (is(K::RIDDEN)) {
		rear = Mth::Max(0.0f, rear - 0.06f);
		if (rider || random.nextInt(300) == 0) phase = rider ? 0 : 40;
		if (phase > 0) --phase;
		graze += ((phase > 0 && !isPathFinding() ? 1.0f : 0.0f) - graze) * 0.2f;
	} else if (kind.id == M::PolarBear) {
		rear += ((attackTargetId && attackTime > 10 ? 1.0f : 0.0f) - rear) * 0.2f;
	} else if (kind.id == M::Guardian || kind.id == M::ElderGuardian) {
		if (kind.id == M::ElderGuardian && !level->isClientSide && (tickCount + entityId) % 1200 == 0)
			for (unsigned i = 0; i < level->players.size(); ++i) { // nobody digs through a monument while one of these is about
				Player* p = level->players[i];
				if (p->abilities.invulnerable || distanceToSqr(p) > 2500) continue;
				if (p->effect(MobEffect::FATIGUE) >= 3 && p->effectTicks(MobEffect::FATIGUE) > 1200) continue;
				p->addEffect(MobEffect::FATIGUE, 6000, 3);
				level->playSound(p, "entity.elder_guardian.curse", 1, 1);
			}
		tailSpeed += ((attackTargetId ? 0.35f : 0.15f) - tailSpeed) * 0.1f;
		tailTime += tailSpeed;
		graze += ((xd * xd + zd * zd < 0.003f ? 1.0f : 0.0f) - graze) * 0.1f;
	} else if (kind.id == M::Squid) {
		tailTime += tailSpeed;
	} else if (kind.id == M::Shulker) {
		const float want = attackTargetId ? 1.0f : random.nextInt(200) == 0 || graze > 0.15f ? 0.3f : 0.0f;
		graze += (want - graze) * 0.1f;
	}
}

void JavaMob::aiStep() {
	if (!level->isClientSide) {
		if (is(K::HOSTILE) && level->difficulty == Difficulty::PEACEFUL && !passive) { remove(); return; }
		if (is(K::HOSTILE)) updateAttackAnim();
		if (is(K::BURNS) && level->isDay() && tickCount % 20 == 0 && getBrightness(1) > 0.5f && level->canSeeSky(Mth::floor(x), Mth::floor(y), Mth::floor(z))) setOnFire(8);
		if (kind.id == M::SnowMan) {
			const int xx = Mth::floor(x), yy = Mth::floor(bb.y0), zz = Mth::floor(z);
			if (tickCount % 20 == 0 && (isInWater() || level->weather.wet(level, this))) hurt(NULL, 1);
			if (onGround && tickCount % 4 == 0 && level->rule(GameRule::MOB_GRIEFING) && level->getTile(xx, yy, zz) == 0 && Tile::topSnow->mayPlace(level, xx, yy, zz)) level->setTile(xx, yy, zz, Tile::topSnow->id);
		}
		if (rider) {
			Entity* p = level->getEntity(rider);
			if (!p || !p->isPlayer() || ((Player*)p)->vehicleId != entityId) rider = 0;
			else if (!saddle && ++loveTicks > 40) {
				loveTicks = 0;
				if (random.nextInt(3) == 0) { setTame(true); level->addParticle(PARTICLETYPE(heart), x, y + bbHeight, z, 0, 0, 0); }
				if (!tame) { level->playSound(this, snd("angry"), 1, 1); rear = 1; }
				((Player*)p)->stopRiding();
			}
		}
		if (kind.id == M::Wither) {
			if (phase > 0) { // builds up its strength, then bursts out
				if (phase % 4 == 0) health = Mth::Min(getMaxHealth(), health + 6);
				if (--phase == 0) { level->explode(this, x, y + getHeadHeight(), z, 7); level->playSound(this, "entity.wither.spawn", 10, 1); }
			} else if (tickCount % 20 == 0 && health < getMaxHealth()) ++health;
		}
		if (attackTargetId && calm > 0 && --calm == 0) attackTargetId = 0;
	}
	if (kind.id == M::Endermite) for (int i = 0; i < 2; ++i) level->addParticle(PARTICLETYPE(portal), x + (random.nextFloat() - 0.5f) * bbWidth, bb.y0 + random.nextFloat() * bbHeight, z + (random.nextFloat() - 0.5f) * bbWidth, (random.nextFloat() - 0.5f) * 2, -random.nextFloat(), (random.nextFloat() - 0.5f) * 2);
	if (kind.id == M::Witch && random.nextInt(1333) == 0) for (int i = random.nextInt(35) + 10; i > 0; --i)
		level->addParticle(PARTICLETYPE(witchMagic), x + random.nextGaussian() * 0.13f, bb.y1 + 0.5f + random.nextGaussian() * 0.13f, z + random.nextGaussian() * 0.13f, 0, 0, 0);
	if (kind.id == M::Wither) { // smoke from each head, blue under its armour
		for (int i = 0; i < 3; ++i) {
			const float a = (yBodyRot + 180 * (i - 1)) * Mth::DEGRAD, hx = x + (i ? Mth::cos(a) * 1.3f : 0), hy = bb.y0 + (i ? 2.2f : 3.0f), hz = z + (i ? Mth::sin(a) * 1.3f : 0);
			level->addParticle(PARTICLETYPE(smoke), hx + random.nextGaussian() * 0.3f, hy + random.nextGaussian() * 0.3f, hz + random.nextGaussian() * 0.3f, 0, 0, 0);
			if (health <= getMaxHealth() / 2 && random.nextInt(4) == 0) level->addParticle(PARTICLETYPE(mobSpell), hx + random.nextGaussian() * 0.3f, hy + random.nextGaussian() * 0.3f, hz + random.nextGaussian() * 0.3f, 0, 0, 0, 0xB2B27F);
		}
		if (phase > 0) for (int i = 0; i < 3; ++i) level->addParticle(PARTICLETYPE(mobSpell), x + random.nextGaussian(), bb.y0 + random.nextFloat() * 3.3f, z + random.nextGaussian(), 0, 0, 0, 0xB2B2E5);
	}
	if ((kind.id == M::Evoker || kind.id == M::Illusioner) && casting > 0) { // both raised hands
		--casting;
		const float a = yBodyRot * Mth::DEGRAD + Mth::cos(tickCount * 0.6662f) * 0.25f, c = Mth::cos(a) * 0.6f, s = Mth::sin(a) * 0.6f;
		level->addParticle(PARTICLETYPE(mobSpell), x + c, bb.y0 + 1.8f, z + s, 0, 0, 0, spellColor);
		level->addParticle(PARTICLETYPE(mobSpell), x - c, bb.y0 + 1.8f, z - s, 0, 0, 0, spellColor);
	}
	if (kind.id == M::Wolf) { // shakes itself dry
		if (isInWater() || level->weather.wet(level, this)) { wetFur = true; shaking = 0; }
		else if (wetFur && (shaking > 0 || onGround)) {
			if (shaking == 0) level->playSound(this, "entity.wolf.shake", getSoundVolume(), (random.nextFloat() - random.nextFloat()) * 0.2f + 1);
			shaking += 0.05f;
			if (shaking > 0.4f) for (int i = (int)(Mth::sin((shaking - 0.4f) * Mth::PI) * 7); i > 0; --i)
				level->addParticle(PARTICLETYPE(splash), x + (random.nextFloat() - 0.5f) * bbWidth, bb.y0 + 0.8f, z + (random.nextFloat() - 0.5f) * bbWidth, xd, yd, zd);
			if (shaking >= 2) { shaking = 0; wetFur = false; }
		}
	}
	if (kind.id == M::Villager && sulk > 0 && --sulk % 5 == 0) for (int i = 0; i < 5; ++i) moodPuff(false);
	if (kind.id == M::Witch && attackTargetId == 0 && health < getMaxHealth() && random.nextInt(200) == 0) { heal(4); level->playSound(this, "entity.witch.drink", 1, 1); }
	super::aiStep();
}

//
// fighting
//
void JavaMob::checkHurtTarget(Entity* t, float d) {
	if (is(K::RANGED) && (kind.id != M::Llama || !tame)) {
		if (d < (kind.id == M::Wither ? 24 : 15)) shoot(t);
		if (d < 10) holdGround = true;
		return;
	}
	const float reach = kind.id == M::Giant ? 6.0f : Mth::Max(2.0f, bbWidth * 1.3f + 0.6f);
	if (attackTime > 0 || d > reach || t->bb.y1 <= bb.y0 || t->bb.y0 >= bb.y1) return;
	attackTime = 20;
	swing();
	const int dmg = kind.id == M::IronGolem ? 7 + random.nextInt(15) : kind.id == M::Slime ? cube : kind.damage;
	if (kind.id == M::Slime && cube == 1) return;
	const bool hit = t->hurt(this, blow(dmg));
	if (kind.id == M::IronGolem) { t->yd += 0.4f; level->playSound(this, "entity.irongolem.attack", 1, 1); }
	if (kind.id == M::PolarBear) level->playSound(this, "entity.polar_bear.warning", 1, 1);
	if (!hit || !t->isMob()) return;
	Mob* m = (Mob*)t;
	const int hard = level->difficulty;
	if (kind.id == M::CaveSpider && hard > 1) m->addEffect(MobEffect::POISON, (hard == 2 ? 7 : 15) * 20);
	if (kind.id == M::Husk) m->addEffect(MobEffect::HUNGER, 140 * hard);
	if (kind.id == M::WitherSkeleton) m->addEffect(MobEffect::WITHER, 200);
}

void JavaMob::shoot(Entity* t) {
	const float dx = t->x - x, dz = t->z - z, flat = Mth::sqrt(dx * dx + dz * dz), feet = t->y - t->heightOffset;
	yRot = Mth::atan2(dz, dx) * Mth::RADDEG - 90;
	switch (kind.id) {
		case M::Guardian: case M::ElderGuardian: {
			if (attackTime > 0) { beam = 0; return; }
			if (beam++ == 0) level->playSound(this, "entity.guardian.attack", 1, 1);
			if (beam < 80) return;
			beam = 0; attackTime = 40;
			t->hurt(this, kind.damage + (level->difficulty == Difficulty::HARD ? 2 : 0));
			return;
		}
		default: break;
	}
	if (attackTime > 0) return;
	switch (kind.id) {
		case M::Stray: case M::Illusioner: {
			Arrow* a = new Arrow(level, this, 1);
			if (kind.id == M::Stray) a->potion = 16; // slowness
			a->shoot(dx, feet + t->bbHeight * 0.4f - a->y + flat * 0.2f, dz, 1.6f, 14.0f - level->difficulty * 4);
			level->playSound(this, "entity.skeleton.shoot", 1, 1 / (random.nextFloat() * 0.4f + 0.8f));
			level->addEntity(a);
			attackTime = kind.id == M::Illusioner ? 20 : 30;
			if (kind.id == M::Illusioner && random.nextInt(4) == 0) { addEffect(MobEffect::INVISIBLE, 100); casting = 20; spellColor = 0x4C4CCC; }
			break;
		}
		case M::SnowMan: {
			Snowball* b = new Snowball(level, this);
			b->shoot(dx, feet + t->bbHeight * 0.7f - b->y + flat * 0.2f, dz, 1.6f, 6);
			level->playSound(this, "entity.snowman.shoot", 1, 1);
			level->addEntity(b);
			if (t->isEntityType(M::Blaze)) t->hurt(this, 3);
			attackTime = 20;
			break;
		}
		case M::Llama:
			t->hurt(this, 1);
			level->playSound(this, "entity.llama.spit", 1, 1);
			for (int i = 0; i < 7; ++i) { const float k = (0.4f + 0.1f * i) * 1.5f / Mth::Max(0.1f, flat); level->addParticle(PARTICLETYPE(spit), x + dx * 0.6f / Mth::Max(0.1f, flat), bb.y0 + bbHeight * 0.9f, z + dz * 0.6f / Mth::Max(0.1f, flat), dx * k, 0.05f, dz * k); }
			attackTime = 40; attackTargetId = 0;
			break;
		case M::Witch: {
			Mob* m = t->isMob() ? (Mob*)t : NULL;
			int n = 22; // harming
			if (m && flat >= 8 && !m->effect(MobEffect::SLOWNESS)) n = 16;
			else if (m && m->health >= 8 && !m->effect(MobEffect::POISON)) n = 24;
			else if (m && flat <= 3 && !m->effect(MobEffect::WEAKNESS) && random.nextInt(4) == 0) n = 33;
			ThrownPotion* p = new ThrownPotion(level, this, n, false);
			p->shoot(dx, feet + t->bbHeight * 0.5f - p->y + flat * 0.2f, dz, 0.75f, 8);
			level->playSound(this, "entity.witch.throw", 1, 0.8f + random.nextFloat() * 0.4f);
			level->addEntity(p);
			attackTime = 60;
			break;
		}
		case M::Evoker: {
			int vexes = 0;
			EntityList near;
			level->getEntitiesOfType(M::Vex, bb.grow(16, 16, 16), near);
			vexes = (int)near.size();
			if (vexes < 3 && random.nextInt(3) == 0) {
				level->playSound(this, "entity.evocation_illager.prepare_summon", 1, 1);
				casting = 40; spellColor = 0xB2B2CC;
				for (int i = 0; i < 3; ++i) {
					JavaMob* v = new JavaMob(level, M::Vex);
					v->moveTo(x + random.nextInt(5) - 2, y + 1, z + random.nextInt(5) - 2, 0, 0);
					v->setAttackTarget(t);
					level->addEntity(v);
				}
				attackTime = 100;
			} else {
				level->playSound(this, "entity.evocation_illager.prepare_attack", 1, 1);
				casting = 40; spellColor = 0x664C59;
				level->addEntity(new EvokerFangs(level, this, dx / Mth::Max(flat, 0.1f), dz / Mth::Max(flat, 0.1f)));
				attackTime = 60;
			}
			break;
		}
		case M::Shulker:
			if (graze < 0.6f) return;
			level->addEntity(new ShulkerBullet(level, this, t));
			level->playSound(this, "entity.shulker.shoot", 2, 1);
			attackTime = 20 + random.nextInt(10) * 10;
			break;
		case M::Wither: {
			Fireball* s = new Fireball(level, this, false);
			s->setSkull();
			s->setPos(x, y + 2.8f, z);
			s->shoot(dx, feet + t->bbHeight * 0.5f - s->y, dz, 0.9f, 2);
			level->playSound(this, "entity.wither.shoot", 1, 1);
			level->addEntity(s);
			attackTime = level->difficulty == Difficulty::HARD ? 20 : 30;
			break;
		}
	}
}

bool JavaMob::hurt(Entity* source, int dmg) {
	if (kind.id == M::Wither && phase > 0) return false;
	if (kind.id == M::Shulker && graze < 0.1f && source && source->isEntityType(EntityTypes::IdArrow)) return false;
	Entity* who = source;
	if (source && source->isEntityType(EntityTypes::IdArrow)) who = level->getEntity(((Arrow*)source)->ownerId);
	else if (source && !source->isMob()) who = NULL;
	if (source && kind.id == M::Wither && source->isEntityType(EntityTypes::IdArrow) && health <= getMaxHealth() / 2) return false;
	if (tame && who && who->isPlayer()) sit = false;
	const int was = attackTargetId;
	if (!super::hurt(source, dmg)) { attackTargetId = was; return false; }
	attackTargetId = was;
	if (kind.id == M::Bat) rest = false;
	if (is(K::HOSTILE) || is(K::NEUTRAL)) {
		fleeTime = 0;
		if (who && who != this && !(tame && who->isPlayer()) && !(who->isPlayer() && ((Player*)who)->ignoredByMobs()) && !(is(K::GOLEM) && passive && who->isPlayer())) {
			attackTargetId = who->entityId;
			calm = is(K::HOSTILE) ? 0 : 600;
			if (kind.id == M::Wolf || kind.id == M::PolarBear || kind.id == M::Silverfish) { // the pack joins in
				EntityList pack;
				level->getEntitiesOfType(kind.id, bb.grow(16, 8, 16), pack);
				for (unsigned i = 0; i < pack.size(); ++i) {
					JavaMob* m = (JavaMob*)pack[i];
					if (m != this && !m->tame && !m->attackTargetId) { m->attackTargetId = who->entityId; m->calm = 600; }
				}
			}
		}
	}
	if (kind.id == M::Shulker && health < getMaxHealth() / 2 && random.nextInt(4) == 0) blink();
	return true;
}

bool JavaMob::blink() {
	for (int i = 0; i < 16; ++i) {
		const int xx = Mth::floor(x) + random.nextInt(17) - 8, zz = Mth::floor(z) + random.nextInt(17) - 8;
		int yy = Mth::floor(y) + random.nextInt(17) - 8;
		if (yy < 1 || yy > 126 || !level->isSolidBlockingTile(xx, yy - 1, zz) || level->getTile(xx, yy, zz)) continue;
		level->playSound(this, "entity.shulker.teleport", 1, 1);
		moveTo(xx + 0.5f, (float)yy, zz + 0.5f, yRot, xRot);
		return true;
	}
	return false;
}

void JavaMob::playerTouch(Player* player) {
	if (kind.id != M::Slime || cube == 1 || health <= 0 || level->isClientSide) return;
	if (attackTime <= 0 && canSee(player) && distanceTo(player) < 0.6f * cube + 1.2f && player->hurt(this, cube)) {
		attackTime = 10;
		level->playSound(this, "entity.slime.attack", 1, 1);
	}
}

void JavaMob::die(Entity* source) {
	if (kind.id == M::Slime && cube > 1 && !level->isClientSide) {
		for (int i = 0; i < 2 + random.nextInt(3); ++i) {
			JavaMob* c = new JavaMob(level, M::Slime);
			c->setCubeSize(cube / 2);
			c->moveTo(x + ((i & 1) - 0.5f) * cube / 4.0f, y + 0.5f, z + (i / 2 - 0.5f) * cube / 4.0f, random.nextFloat() * 360, 0);
			level->addEntity(c);
		}
	}
	super::die(source);
}

void JavaMob::dropDeathLoot() {
	#define drop(id, n, data) if (Item::items[id]) spawnAtLocation(new ItemInstance(id, n, data), 0)
	if (kind.id == M::Slime && cube > 1) return;
	const int a = kind.dropMin + random.nextInt(kind.dropMax - kind.dropMin + 1), b = kind.drop2Min + random.nextInt(kind.drop2Max - kind.drop2Min + 1);
	const int cooked = onFire > 0 ? 1 : 0; // raw meat has its cooked kind right after it
	if (kind.drop && a) drop(kind.drop == 349 && cooked ? 350 : kind.drop, a, 0);
	if (kind.drop2 && b) drop((kind.drop2 == 411 || kind.drop2 == 363) ? kind.drop2 + cooked : kind.drop2, b, 0);
	if (saddle && is(K::RIDDEN)) drop(SADDLE, 1, 0);
	if (barding) drop(416 + barding, 1, 0);
	const bool byPlayer = playerHurtTime > 0;
	switch (kind.id) {
		case M::Squid: drop(INK, 1 + random.nextInt(3), 0); break;
		case M::Rabbit: if (byPlayer && random.nextInt(10) == 0) drop(RABBIT_FOOT, 1, 0); break;
		case M::WitherSkeleton: if (byPlayer && random.nextInt(40) == 0) drop(SKULL, 1, 1); break;
		case M::Witch: {
			static const short W[] = { 348, 353, 331, 375, 374, 289, 280, 280 };
			for (int i = 1 + random.nextInt(3); i > 0; --i) { const int id = W[random.nextInt(8)], n = random.nextInt(3); if (n) drop(id, n, 0); }
			break;
		}
		case M::Husk: case M::ZombieVillager: if (byPlayer && random.nextInt(40) == 0) { static const short R[] = { 265, 391, 392 }; drop(R[random.nextInt(3)], 1, 0); } break;
		case M::ElderGuardian: if (byPlayer) drop(19, 1, 1); break;
	}
	#undef drop
}

//
// what you do to it
//
bool JavaMob::interact(Player* player) {
	ItemInstance* held = player->inventory->getSelected();
	const int id = held && !held->isNull() ? held->id : 0;
	const bool creative = player->abilities.instabuild;
	#define spend() if (!creative && --held->count <= 0) player->inventory->clearSlot(player->inventory->selected)
	switch (kind.id) {
		case M::Wolf:
			if (tame) {
				const bool meat = id == 319 || id == 320 || id == 363 || id == 364 || id == 365 || id == 366 || id == 367 || id == 423 || id == 424 || id == 411 || id == 412;
				if (meat && health < getMaxHealth()) { heal(4); spend(); return true; }
				if (meat) return false; // breeding
				sit = !sit; attackTargetId = 0;
				return true;
			}
			if (id == BONE && !attackTargetId) {
				spend();
				if (random.nextInt(3) == 0) { setTame(true); sit = true; for (int i = 0; i < 7; ++i) level->addParticle(PARTICLETYPE(heart), x + random.nextFloat() - 0.5f, y + 0.5f + random.nextFloat() * 0.5f, z + random.nextFloat() - 0.5f, 0, 0, 0); }
				else for (int i = 0; i < 7; ++i) level->addParticle(PARTICLETYPE(smoke), x + random.nextFloat() - 0.5f, y + 0.5f, z + random.nextFloat() - 0.5f, 0, 0, 0);
				return true;
			}
			return false;
		case M::Ocelot: case M::Parrot: {
			const bool food = kind.id == M::Ocelot ? id == 349 : id == 295 || id == 361 || id == 362 || id == 435;
			if (kind.id == M::Parrot && id == COOKIE) { spend(); hurt(player, 100); return true; }
			if (!tame && food) {
				spend();
				if (random.nextInt(3) == 0) { setTame(true); sit = kind.id == M::Ocelot; for (int i = 0; i < 7; ++i) level->addParticle(PARTICLETYPE(heart), x + random.nextFloat() - 0.5f, y + 0.5f, z + random.nextFloat() - 0.5f, 0, 0, 0); }
				else level->addParticle(PARTICLETYPE(smoke), x, y + 0.5f, z, 0, 0, 0);
				return true;
			}
			if (tame && !food) { sit = !sit; return true; }
			return false;
		}
		case M::Horse: case M::Donkey: case M::Mule: case M::SkeletonHorse: case M::ZombieHorse:
			if (isBaby()) return false;
			if (id == SADDLE && tame && !saddle) { saddle = true; spend(); level->playSound(this, "entity.horse.saddle", 0.5f, 1); return true; }
			if (id >= 417 && id <= 419 && kind.id == M::Horse && tame) {
				if (barding) spawnAtLocation(416 + barding, 1);
				barding = id - 416; spend(); level->playSound(this, "entity.horse.armor", 0.5f, 1);
				return true;
			}
			if (id == 296 || id == 353 || id == 260 || id == 170) { if (health < getMaxHealth()) { heal(id == 170 ? 20 : 3); spend(); level->playSound(this, "entity.horse.eat", 1, 1); return true; } return false; }
			if (id == 396 || id == 322) return false;
			if (!rider) { rider = player->entityId; loveTicks = 0; player->startRiding(this); }
			return true;
		case M::Mooshroom:
			if (id == BOWL) { spend(); ItemInstance stew(STEW, 1, 0); if (!player->inventory->add(&stew)) player->drop(new ItemInstance(stew), false); return true; }
			if (id == BUCKET) { spend(); ItemInstance milk(MILK, 1, 0); if (!player->inventory->add(&milk)) player->drop(new ItemInstance(milk), false); level->playSound(this, "entity.cow.milk", 1, 1); return true; }
			if (id == SHEARS && !isBaby()) {
				Mob* cow = MobFactory::CreateMob(M::Cow, level);
				cow->moveTo(x, y, z, yRot, xRot);
				level->addEntity(cow);
				spawnAtLocation(40, 5);
				held->hurt(1);
				level->playSound(this, "entity.mooshroom.shear", 1, 1);
				level->addParticle(PARTICLETYPE(largeexplode), x, bb.y0 + bbHeight / 2, z, 0, 0, 0);
				remove();
				return true;
			}
			return false;
		case M::SnowMan: if (id == SHEARS && !sit) { rest = true; held->hurt(1); return true; } return false; // off comes the pumpkin
		case M::ZombieVillager: { // weakness and a golden apple bring him back
			if (id != 322 || !effect(MobEffect::WEAKNESS)) return false;
			spend();
			JavaMob* v = new JavaMob(level, M::Villager);
			v->setVariant(variant);
			v->moveTo(x, bb.y0, z, yRot, 0);
			level->addEntity(v);
			level->playSound(this, "entity.zombie_villager.cure", 1, 1);
			remove();
			return true;
		}
		case M::Villager: player->openTrading(this); return true;
	}
	#undef spend
	return false;
}

void JavaMob::addAdditonalSaveData(CompoundTag* tag) {
	super::addAdditonalSaveData(tag);
	tag->putInt("Variant", variant);
	if (barding) tag->putInt("Barding", barding);
	tag->putInt("Flags", (tame ? 1 : 0) | (sit ? 2 : 0) | (saddle ? 4 : 0) | (rest ? 8 : 0) | (passive ? 16 : 0));
	if (kind.id == M::Slime) tag->putInt("Size", cube);
	if (kind.id == M::Wither) tag->putInt("Invul", phase);
	if (kind.id == M::Villager) tag->putInt("Trades", trades);
}

void JavaMob::readAdditionalSaveData(CompoundTag* tag) {
	if (kind.id == M::Slime) setCubeSize(Mth::clamp(tag->getInt("Size"), 1, 4));
	variant = tag->getInt("Variant") & 0x7fff;
	barding = tag->contains("Barding") ? tag->getInt("Barding") & 3 : 0;
	const int f = tag->getInt("Flags");
	tame = f & 1; sit = (f & 2) != 0; saddle = (f & 4) != 0; rest = (f & 8) != 0; passive = (f & 16) != 0;
	if (kind.id == M::Wither) phase = tag->getInt("Invul");
	if (kind.id == M::Villager) trades = tag->getInt("Trades");
	super::readAdditionalSaveData(tag);
}
