#include "Biome.h"
#include "../LevelSource.h"
#include "../tile/Tile.h"
#include "../../entity/EntityTypes.h"
#include "../../entity/MobCategory.h"

int Biome::defaultTotalEnemyWeight = 0;
int Biome::defaultTotalFriendlyWeight = 0;
Biome* Biome::biomes[Biome::COUNT];

Biome::Biome(int id, const char* name, float depth, float scale, float temperature, float rain, int grassColor, int leafColor)
:	id(id), name(name), depth(depth), scale(scale), temperature(temperature), rain(rain),
	grassColor(grassColor), leafColor(leafColor), grassSide(3),
	topMaterial(((Tile*)Tile::grass)->id), material(Tile::dirt->id),
	trees(0), flowers(2), grass(1), deadBush(0), mushrooms(0), reeds(0), cacti(0), lilies(0), bigMushrooms(0)
{
    _friendlies.push_back(MobSpawnerData(MobTypes::Sheep, 12, 2, 3));
    _friendlies.push_back(MobSpawnerData(MobTypes::Pig, 10, 1, 3));
    _friendlies.push_back(MobSpawnerData(MobTypes::Chicken, 10, 2, 4));
    _friendlies.push_back(MobSpawnerData(MobTypes::Cow, 8, 2, 3));

    _enemies.push_back(MobSpawnerData(MobTypes::Spider, 8, 2, 3));
    _enemies.push_back(MobSpawnerData(MobTypes::Zombie, 12, 2, 4));
    _enemies.push_back(MobSpawnerData(MobTypes::Skeleton, 6, 1, 3));
    _enemies.push_back(MobSpawnerData(MobTypes::Creeper, 4, 1, 1));

	// Java's creatures; which biomes they keep to is settled in initBiomes
	_enemies.push_back(MobSpawnerData(MobTypes::Enderman, 1, 1, 2));
	_enemies.push_back(MobSpawnerData(MobTypes::Slime, 6, 1, 2));
	_enemies.push_back(MobSpawnerData(MobTypes::ZombieVillager, 1, 1, 1));
	_enemies.push_back(MobSpawnerData(MobTypes::Witch, 1, 1, 1));
	_waterFriendlies.push_back(MobSpawnerData(MobTypes::Squid, 10, 2, 4));

	defaultTotalEnemyWeight = defaultTotalFriendlyWeight = 0;
	for (unsigned i = 0; i < _enemies.size(); ++i) defaultTotalEnemyWeight += _enemies[i].randomWeight;
	for (unsigned i = 0; i < _friendlies.size(); ++i) defaultTotalFriendlyWeight += _friendlies[i].randomWeight;
}

void Biome::teardownBiomes() {
	for (int i = 0; i < COUNT; ++i) { delete biomes[i]; biomes[i] = NULL; }
}

Biome* Biome::get(int id) {
	return id >= 0 && id < COUNT && biomes[id] ? biomes[id] : biomes[PLAINS];
}

void Biome::initBiomes() {
	#define add(id, ...) biomes[id] = new Biome(id, __VA_ARGS__)
	add(OCEAN, "Ocean", -1.0f, 0.1f, 0.5f, 0.5f, 0x8EB971, 0x71A74D);
	add(PLAINS, "Plains", 0.125f, 0.05f, 0.8f, 0.4f, 0x91BD59, 0x77AB2F);
	add(DESERT, "Desert", 0.125f, 0.05f, 2.0f, 0.0f, 0xBFB755, 0xAEA42A);
	add(EXTREME_HILLS, "Extreme Hills", 1.0f, 0.5f, 0.2f, 0.3f, 0x8AB689, 0x6DA36B);
	add(FOREST, "Forest", 0.1f, 0.2f, 0.7f, 0.8f, 0x79C05A, 0x59AE30);
	add(TAIGA, "Taiga", 0.2f, 0.2f, 0.25f, 0.8f, 0x86B783, 0x68A464);
	add(SWAMPLAND, "Swampland", -0.2f, 0.1f, 0.8f, 0.9f, 0x6A7039, 0x6A7039);
	add(RIVER, "River", -0.5f, 0.0f, 0.5f, 0.5f, 0x8EB971, 0x71A74D);
	add(FROZEN_OCEAN, "Frozen Ocean", -1.0f, 0.1f, 0.0f, 0.5f, 0x80B497, 0x60A17B);
	add(FROZEN_RIVER, "Frozen River", -0.5f, 0.0f, 0.0f, 0.5f, 0x80B497, 0x60A17B);
	add(ICE_PLAINS, "Ice Plains", 0.125f, 0.05f, 0.0f, 0.5f, 0x80B497, 0x60A17B);
	add(ICE_MOUNTAINS, "Ice Mountains", 0.45f, 0.3f, 0.0f, 0.5f, 0x80B497, 0x60A17B);
	add(MUSHROOM_ISLAND, "Mushroom Island", 0.2f, 0.3f, 0.9f, 1.0f, 0x55C93F, 0x2BBB0F);
	add(MUSHROOM_SHORE, "Mushroom Island Shore", 0.0f, 0.025f, 0.9f, 1.0f, 0x55C93F, 0x2BBB0F);
	add(BEACH, "Beach", 0.0f, 0.025f, 0.8f, 0.4f, 0x91BD59, 0x77AB2F);
	add(DESERT_HILLS, "Desert Hills", 0.45f, 0.3f, 2.0f, 0.0f, 0xBFB755, 0xAEA42A);
	add(FOREST_HILLS, "Forest Hills", 0.45f, 0.3f, 0.7f, 0.8f, 0x79C05A, 0x59AE30);
	add(TAIGA_HILLS, "Taiga Hills", 0.45f, 0.3f, 0.25f, 0.8f, 0x86B783, 0x68A464);
	add(EXTREME_HILLS_EDGE, "Extreme Hills Edge", 0.8f, 0.3f, 0.2f, 0.3f, 0x8AB689, 0x6DA36B);
	add(JUNGLE, "Jungle", 0.1f, 0.2f, 0.95f, 0.9f, 0x59C93C, 0x30BB0B);
	add(JUNGLE_HILLS, "Jungle Hills", 0.45f, 0.3f, 0.95f, 0.9f, 0x59C93C, 0x30BB0B);
	add(JUNGLE_EDGE, "Jungle Edge", 0.1f, 0.2f, 0.95f, 0.8f, 0x64C73F, 0x3EB80F);
	add(DEEP_OCEAN, "Deep Ocean", -1.8f, 0.1f, 0.5f, 0.5f, 0x8EB971, 0x71A74D);
	add(STONE_BEACH, "Stone Beach", 0.1f, 0.8f, 0.2f, 0.3f, 0x8AB689, 0x6DA36B);
	add(COLD_BEACH, "Cold Beach", 0.0f, 0.025f, 0.05f, 0.3f, 0x83B593, 0x64A278);
	add(BIRCH_FOREST, "Birch Forest", 0.1f, 0.2f, 0.6f, 0.6f, 0x88BB67, 0x6BA941);
	add(BIRCH_HILLS, "Birch Forest Hills", 0.45f, 0.3f, 0.6f, 0.6f, 0x88BB67, 0x6BA941);
	add(ROOFED_FOREST, "Roofed Forest", 0.1f, 0.2f, 0.7f, 0.8f, 0x507A32, 0x59AE30);
	add(COLD_TAIGA, "Cold Taiga", 0.2f, 0.2f, -0.5f, 0.4f, 0x80B497, 0x60A17B);
	add(COLD_TAIGA_HILLS, "Cold Taiga Hills", 0.45f, 0.3f, -0.5f, 0.4f, 0x80B497, 0x60A17B);
	add(MEGA_TAIGA, "Mega Taiga", 0.2f, 0.2f, 0.3f, 0.8f, 0x86B87F, 0x68A55F);
	add(MEGA_TAIGA_HILLS, "Mega Taiga Hills", 0.45f, 0.3f, 0.3f, 0.8f, 0x86B87F, 0x68A55F);
	add(EXTREME_HILLS_PLUS, "Extreme Hills+", 1.0f, 0.5f, 0.2f, 0.3f, 0x8AB689, 0x6DA36B);
	add(SAVANNA, "Savanna", 0.125f, 0.05f, 1.2f, 0.0f, 0xBFB755, 0xAEA42A);
	add(SAVANNA_PLATEAU, "Savanna Plateau", 1.5f, 0.025f, 1.0f, 0.0f, 0xBFB755, 0xAEA42A);
	add(MESA, "Mesa", 0.1f, 0.2f, 2.0f, 0.0f, 0x90814D, 0x9E814D);
	add(MESA_PLATEAU_F, "Mesa Plateau F", 1.5f, 0.025f, 2.0f, 0.0f, 0x90814D, 0x9E814D);
	add(MESA_PLATEAU, "Mesa Plateau", 1.5f, 0.025f, 2.0f, 0.0f, 0x90814D, 0x9E814D);
	#undef add

	struct { int id, trees, flowers, grass, deadBush, mushrooms, reeds, cacti, lilies; } plants[] = {
		{ PLAINS, 0, 4, 10, 0, 0, 0, 0, 0 },            { DESERT, -1, 0, 0, 2, 0, 50, 10, 0 },
		{ DESERT_HILLS, -1, 0, 0, 2, 0, 50, 10, 0 },     { FOREST, 10, 2, 2, 0, 0, 0, 0, 0 },
		{ FOREST_HILLS, 10, 2, 2, 0, 0, 0, 0, 0 },       { BIRCH_FOREST, 10, 2, 2, 0, 0, 0, 0, 0 },
		{ BIRCH_HILLS, 10, 2, 2, 0, 0, 0, 0, 0 },        { ROOFED_FOREST, 0, 2, 2, 0, 0, 0, 0, 0 },
		{ TAIGA, 10, 2, 1, 0, 1, 0, 0, 0 },              { TAIGA_HILLS, 10, 2, 1, 0, 1, 0, 0, 0 },
		{ COLD_TAIGA, 10, 2, 1, 0, 1, 0, 0, 0 },         { COLD_TAIGA_HILLS, 10, 2, 1, 0, 1, 0, 0, 0 },
		{ MEGA_TAIGA, 8, 2, 7, 1, 3, 0, 0, 0 },          { MEGA_TAIGA_HILLS, 8, 2, 7, 1, 3, 0, 0, 0 },
		{ SWAMPLAND, 2, 1, 5, 1, 8, 10, 0, 4 },          { EXTREME_HILLS_PLUS, 3, 2, 1, 0, 0, 0, 0, 0 },
		{ EXTREME_HILLS_EDGE, 3, 2, 1, 0, 0, 0, 0, 0 },  { MUSHROOM_ISLAND, -1, 0, 0, 0, 1, 0, 0, 0 },
		{ MUSHROOM_SHORE, -1, 0, 0, 0, 1, 0, 0, 0 },     { BEACH, -1, 0, 0, 0, 0, 0, 0, 0 },
		{ STONE_BEACH, -1, 0, 0, 0, 0, 0, 0, 0 },        { COLD_BEACH, -1, 0, 0, 0, 0, 0, 0, 0 },
		// Java grows 50 trees a chunk here; that is more leaves than this machine can draw
		{ JUNGLE, 18, 4, 18, 0, 0, 0, 0, 0 },            { JUNGLE_HILLS, 18, 4, 18, 0, 0, 0, 0, 0 },
		{ JUNGLE_EDGE, 2, 4, 18, 0, 0, 0, 0, 0 },        { SAVANNA, 1, 4, 20, 0, 0, 0, 0, 0 },
		{ SAVANNA_PLATEAU, 1, 4, 20, 0, 0, 0, 0, 0 },    { MESA, -1, 0, 0, 20, 0, 3, 5, 0 },
		{ MESA_PLATEAU, -1, 0, 0, 20, 0, 3, 5, 0 },      { MESA_PLATEAU_F, 5, 0, 1, 20, 0, 3, 5, 0 }
	};
	for (unsigned i = 0; i < sizeof(plants) / sizeof(plants[0]); ++i) {
		Biome* b = biomes[plants[i].id];
		b->trees = plants[i].trees; b->flowers = plants[i].flowers; b->grass = plants[i].grass; b->deadBush = plants[i].deadBush;
		b->mushrooms = plants[i].mushrooms; b->reeds = plants[i].reeds; b->cacti = plants[i].cacti; b->lilies = plants[i].lilies;
	}
	biomes[MUSHROOM_ISLAND]->bigMushrooms = biomes[MUSHROOM_SHORE]->bigMushrooms = 1;

	const int sandy[] = { DESERT, DESERT_HILLS, BEACH, COLD_BEACH };
	for (int i = 0; i < 4; ++i) biomes[sandy[i]]->topMaterial = biomes[sandy[i]]->material = Tile::sand->id;
	biomes[STONE_BEACH]->topMaterial = biomes[STONE_BEACH]->material = Tile::rock->id;
	biomes[MUSHROOM_ISLAND]->topMaterial = biomes[MUSHROOM_SHORE]->topMaterial = Tile::mycelium->id;

	for (int i = 0; i < COUNT; ++i) {
		Biome* b = biomes[i];
		if (!b) continue;
		if (b->temperature >= 0.95f && b->rain < 0.5f) b->grassSide = 118;          // dry
		else if (i == SWAMPLAND || i == ROOFED_FOREST) b->grassSide = 119;
		else if (i >= JUNGLE && i <= JUNGLE_EDGE) b->grassSide = 120;
		else if (b->temperature < 0.15f) b->grassSide = 121;                        // cold
		else if (b->temperature < 0.4f) b->grassSide = 122;                         // taiga
		else if (b->rain > 0.55f) b->grassSide = 123;                               // forest
		#define beast(...) b->_friendlies.push_back(MobSpawnerData(__VA_ARGS__))
		#define foe(...) b->_enemies.push_back(MobSpawnerData(__VA_ARGS__))
		if (i == MUSHROOM_ISLAND || i == MUSHROOM_SHORE) { b->_enemies.clear(); b->_friendlies.clear(); beast(MobTypes::Mooshroom, 8, 4, 8); continue; }
		if (b->trees == -1 && i != MESA && i != MESA_PLATEAU) b->_friendlies.clear();
		if (i == PLAINS || i == SAVANNA || i == SAVANNA_PLATEAU) { beast(MobTypes::Horse, 5, 2, 6); beast(MobTypes::Donkey, 1, 1, 3); }
		if (i == SAVANNA_PLATEAU || (i >= EXTREME_HILLS && i == EXTREME_HILLS) || i == EXTREME_HILLS_PLUS || i == EXTREME_HILLS_EDGE) beast(MobTypes::Llama, 5, 4, 6);
		if (i == FOREST || i == FOREST_HILLS || i == ROOFED_FOREST) beast(MobTypes::Wolf, 5, 2, 4);
		if (i == TAIGA || i == TAIGA_HILLS || i == COLD_TAIGA || i == COLD_TAIGA_HILLS || i == MEGA_TAIGA || i == MEGA_TAIGA_HILLS) { beast(MobTypes::Wolf, 8, 2, 4); beast(MobTypes::Rabbit, 4, 2, 3); }
		if (i == DESERT || i == DESERT_HILLS) { beast(MobTypes::Rabbit, 4, 2, 3); foe(MobTypes::Husk, 14, 2, 4); }
		if (i == JUNGLE || i == JUNGLE_HILLS || i == JUNGLE_EDGE) { beast(MobTypes::Parrot, 40, 1, 2); beast(MobTypes::Ocelot, 4, 1, 2); }
		if (i == ICE_PLAINS || i == ICE_MOUNTAINS) { b->_friendlies.clear(); beast(MobTypes::Rabbit, 10, 2, 3); beast(MobTypes::PolarBear, 3, 1, 2); foe(MobTypes::Stray, 10, 1, 3); }
		if (i == SWAMPLAND) foe(MobTypes::Slime, 4, 1, 1);
		#undef beast
		#undef foe
		if (i == RIVER || i == FROZEN_RIVER || i == OCEAN || i == DEEP_OCEAN || i == FROZEN_OCEAN) b->_friendlies.clear();
	}
}

Biome::MobList& Biome::getMobs(const MobCategory& category)
{
    if (&category == &MobCategory::monster) return _enemies;
    if (&category == &MobCategory::creature) return _friendlies;
	return _waterFriendlies;
}

static int blended(LevelSource* level, int x, int z, int Biome::*color) {
	const int a = level->getBiome(x - 1, z - 1)->*color, b = level->getBiome(x + 1, z - 1)->*color;
	const int c = level->getBiome(x - 1, z + 1)->*color, d = level->getBiome(x + 1, z + 1)->*color;
	if (a == b && a == c && a == d) return a;
	int r = 0, g = 0, bl = 0;
	for (int i = -1; i <= 1; ++i)
		for (int k = -1; k <= 1; ++k) {
			const int v = level->getBiome(x + i, z + k)->*color;
			r += v >> 16 & 255; g += v >> 8 & 255; bl += v & 255;
		}
	return (r / 9) << 16 | (g / 9) << 8 | bl / 9;
}
int BiomeColors::grass(LevelSource* level, int x, int z) { return blended(level, x, z, &Biome::grassColor); }
int BiomeColors::leaves(LevelSource* level, int x, int z) { return blended(level, x, z, &Biome::leafColor); }
