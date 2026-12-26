#include "Weather.h"
#include "../../network/LinkPlay.h"
#include "tile/FireTile.h"
#include "../Difficulty.h"
#include "Level.h"
#include "biome/Biome.h"
#include "dimension/Dimension.h"
#include "tile/Tile.h"
#include "tile/JavaTiles.h"
#include "material/Material.h"
#include "../entity/Mob.h"
#include "../entity/MobFactory.h"
#include "../entity/JavaMobs.h"
#include "../../util/Mth.h"
#include "../phys/AABB.h"

Weather::Weather(): flash(0), rainNow(0), rainO(0), thunderNow(0), thunderO(0) {
	for (int i = 0; i < BOLTS; ++i) bolts[i].life = 0;
}

void Weather::clear(Level* level) {
	WeatherData& d = level->getLevelData()->weather;
	d.rainTime = d.thunderTime = 0;
	d.raining = d.thundering = false;
}

void Weather::tick(Level* level) {
	rainO = rainNow;
	thunderO = thunderNow;
	if (!level->dimension->mayRespawn()) { rainNow = thunderNow = 0; return; }
	WeatherData& d = level->getLevelData()->weather;
	Random& r = level->random;
	if (level->rule(GameRule::WEATHER_CYCLE)) {
	if (d.thunderTime <= 0) d.thunderTime = d.thundering ? r.nextInt(12000) + 3600 : r.nextInt(168000) + 12000;
	else if (--d.thunderTime == 0) d.thundering = !d.thundering;
	if (d.rainTime <= 0) d.rainTime = d.raining ? r.nextInt(12000) + 12000 : r.nextInt(168000) + 12000;
	else if (--d.rainTime == 0) d.raining = !d.raining;
	}
	rainNow = Mth::clamp(rainNow + (d.raining ? 0.01f : -0.01f), 0.0f, 1.0f);
	thunderNow = Mth::clamp(thunderNow + (d.thundering ? 0.01f : -0.01f), 0.0f, 1.0f);
	if (flash > 0) --flash;
	for (int i = 0; i < BOLTS; ++i) if (bolts[i].life > 0) {
		--bolts[i].life;
		if (r.nextInt(3) == 0) bolts[i].seed = r.nextInt();
	}
}

int Weather::roof(Level* level, int x, int z) {
	const int low = level->getHeightmap(x, z);
	for (int y = 127; y >= low; --y) {
		const int t = level->getTile(x, y, z);
		if (t && (Tile::tiles[t]->material->blocksMotion() || Tile::tiles[t]->material->isLiquid())) return y + 1;
	}
	return low;
}

bool Weather::wet(Level* level, int x, int y, int z) const {
	if (!raining() || y < 0 || y > 127 || !level->canSeeSky(x, y, z) || roof(level, x, z) > y) return false;
	const Biome* b = level->getBiome(x, z);
	return b->rain > 0 && b->getTemperature(y) >= 0.15f;
}

bool Weather::wet(Level* level, Entity* e) const {
	if (!raining()) return false;
	const int x = Mth::floor(e->x), z = Mth::floor(e->z);
	return wet(level, x, Mth::floor(e->bb.y0), z) || wet(level, x, Mth::floor(e->bb.y1), z);
}

void Weather::tickChunk(Level* level, int x0, int z0) {
	if (!raining() || !level->dimension->mayRespawn()) return;
	Random& r = level->random;
	if (thunder(1) > 0.9f && r.nextInt(100000) == 0) {
		const int x = x0 + r.nextInt(16), z = z0 + r.nextInt(16), y = roof(level, x, z);
		if (wet(level, x, y, z)) strike(level, x + 0.5f, (float)y, z + 0.5f);
	}
	if (r.nextInt(16)) return;
	const int x = x0 + r.nextInt(16), z = z0 + r.nextInt(16), y = roof(level, x, z);
	if (y < 1 || y > 126) return;
	const Biome* b = level->getBiome(x, z);
	if (b->rain <= 0) return;
	if (b->getTemperature(y) < 0.15f) {
		if (level->getBrightness(LightLayer::Block, x, y, z) >= 10) return;
		if (level->getTile(x, y - 1, z) == Tile::calmWater->id && level->getData(x, y - 1, z) == 0) level->setTile(x, y - 1, z, Tile::ice->id);
		else if (level->getTile(x, y, z) == 0 && Tile::topSnow->mayPlace(level, x, y, z)) level->setTile(x, y, z, Tile::topSnow->id);
	} else if (level->getTile(x, y - 1, z) == JavaId::CAULDRON && level->getData(x, y - 1, z) < 3 && r.nextInt(20) == 0) {
		level->setData(x, y - 1, z, level->getData(x, y - 1, z) + 1);
	}
}

void Weather::strike(Level* level, float x, float y, float z) {
	Random& r = level->random;
	int slot = 0;
	for (int i = 1; i < BOLTS; ++i) if (bolts[i].life < bolts[slot].life) slot = i;
	Bolt& b = bolts[slot];
	b.x = x; b.y = y; b.z = z; b.seed = r.nextInt(); b.life = 5 + r.nextInt(6);
	flash = 3;
	if (level->linked) Link::bolt(level, x, y, z);
	level->playSound(x, y, z, "entity.lightning.thunder", 10000, 0.8f + r.nextFloat() * 0.2f);
	level->playSound(x, y, z, "entity.lightning.impact", 2, 0.5f + r.nextFloat() * 0.2f);
	const int bx = Mth::floor(x), by = Mth::floor(y), bz = Mth::floor(z);
	if (level->rule(GameRule::FIRE_SPREADS) && level->difficulty >= Difficulty::NORMAL) {
		Tile::fire->light(level, bx, by, bz);
		for (int i = 0; i < 4; ++i) Tile::fire->light(level, bx + r.nextInt(3) - 1, by + r.nextInt(3) - 1, bz + r.nextInt(3) - 1);
	}
	EntityList hit = level->getEntities(NULL, AABB(x - 3, y - 3, z - 3, x + 3, y + 9, z + 3));
	for (unsigned i = 0; i < hit.size(); ++i) {
		Entity* e = hit[i];
		if (!e->isMob() || !e->isAlive()) continue;
		const int kind = e->isPlayer() ? 0 : e->getEntityTypeId();
		const int turns = kind == MobTypes::Pig ? MobTypes::PigZombie : kind == MobTypes::Villager ? MobTypes::Witch : 0;
		if (turns) {
			Mob* m = MobFactory::CreateMob(turns, level);
			if (m) { m->moveTo(e->x, e->bb.y0, e->z, e->yRot, 0); level->addEntity(m); e->remove(); continue; }
		}
		e->setOnFire(8); // fire proof ones shrug it off
		e->hurt(NULL, 5);
	}
}
