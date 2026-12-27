#include "NetherLevelSource.h"
#include "../tile/JavaTiles.h"
#include "BigStructures.h"
#include "../Level.h"
#include "../chunk/LevelChunk.h"
#include "../tile/Tile.h"
#include "../../entity/EntityTypes.h"
#include "../../entity/MobCategory.h"
#include "../../../util/Mth.h"

// Density is sampled every 4 blocks across and 8 up, then interpolated
static const int XZ = 4, YS = 8;
static const int NX = 16 / XZ + 1, NY = 128 / YS + 1;

NetherLevelSource::NetherLevelSource(Level* level, long seed)
:	level(level),
	random(seed ^ 0x4E455448), // its own stream, not the overworld's
	noiseA(&random, 12), noiseB(&random, 12), noiseMix(&random, 6), patchNoise(&random, 4),
	bufA(NULL), bufB(NULL), bufMix(NULL)
{
}

NetherLevelSource::~NetherLevelSource() {
	delete[] bufA;
	delete[] bufB;
	delete[] bufMix;
}

LevelChunk* NetherLevelSource::getChunk(int x, int z) { return finishChunk(beginChunk(x, z)); }

float NetherLevelSource::openness(int xc, int zc) {
	unsigned char* blocks = new unsigned char[LevelChunk::ChunkBlockCount];
	shape(xc, zc, blocks);
	int open = 0, all = 0;
	for (int x = 1; x < 16; x += 3) for (int z = 1; z < 16; z += 3) for (int y = 40; y < 56; ++y, ++all) open += blocks[x << 11 | z << 7 | y] == 0;
	delete[] blocks;
	return open / (float)all;
}

/// In two halves, so that walking through the Nether does not stop for a whole chunk at a time
LevelChunk* NetherLevelSource::beginChunk(int x, int z) {
	unsigned char* blocks = new unsigned char[LevelChunk::ChunkBlockCount];
	LevelChunk* chunk = new LevelChunk(level, blocks, x, z);
	shape(x, z, blocks);
	return chunk;
}

LevelChunk* NetherLevelSource::finishChunk(LevelChunk* chunk) {
	const int x = chunk->x, z = chunk->z;
	random.setSeed((long)(x * 341872712l + z * 132899541l) ^ level->getSeed());
	surface(x, z, chunk->rawBlocks());
	chunk->seal();
	chunk->recalcHeightmap();
	return chunk;
}

void NetherLevelSource::shape(int xc, int zc, unsigned char* blocks) {
	const float x0 = (float)(xc * 4), z0 = (float)(zc * 4);
	const float s = 684.412f, h = 2053.236f; // features are flat and wide
	bufA   = noiseA.getRegion(bufA, x0, 0, z0, NX, NY, NX, s, h, s);
	bufB   = noiseB.getRegion(bufB, x0, 0, z0, NX, NY, NX, s, h, s);
	bufMix = noiseMix.getRegion(bufMix, x0, 0, z0, NX, NY, NX, s / 80, h / 60, s / 80);

	// Bias by height: solid towards floor and roof, with open caverns between
	float bias[NY];
	for (int y = 0; y < NY; ++y) {
		bias[y] = Mth::cos(y * Mth::PI * 6 / NY) * 2;
		float edge = (float)(y > NY / 2 ? NY - 1 - y : y);
		if (edge < 4) {
			edge = 4 - edge;
			bias[y] -= edge * edge * edge * 10;
		}
	}

	static float density[NX][NX][NY];
	int p = 0;
	for (int x = 0; x < NX; ++x)
	for (int z = 0; z < NX; ++z)
	for (int y = 0; y < NY; ++y, ++p) {
		const float mix = Mth::clamp((bufMix[p] / 10 + 1) / 2, 0.0f, 1.0f);
		const float a = bufA[p] / 512, b = bufB[p] / 512;
		density[x][z][y] = a + (b - a) * mix - bias[y];
	}

	const unsigned char rock = Tile::netherrack->id, lava = Tile::calmLava->id;
	for (int x = 0; x < 16; ++x)
	for (int z = 0; z < 16; ++z) {
		const int xi = x / XZ, zi = z / XZ;
		const float xf = (x % XZ) / (float)XZ, zf = (z % XZ) / (float)XZ;
		unsigned char* column = blocks + (x << 11 | z << 7);
		for (int yi = 0; yi < NY - 1; ++yi) {
			float d[2];
			for (int k = 0; k < 2; ++k) {
				const float e0 = density[xi][zi][yi+k]   + (density[xi+1][zi][yi+k]   - density[xi][zi][yi+k])   * xf;
				const float e1 = density[xi][zi+1][yi+k] + (density[xi+1][zi+1][yi+k] - density[xi][zi+1][yi+k]) * xf;
				d[k] = e0 + (e1 - e0) * zf;
			}
			for (int y = 0; y < YS; ++y) {
				const int yy = yi * YS + y;
				const float v = d[0] + (d[1] - d[0]) * y / YS;
				column[yy] = v > 0 ? rock : (yy < LAVA_LEVEL ? lava : 0);
			}
		}
	}
}

void NetherLevelSource::surface(int xc, int zc, unsigned char* blocks) {
	const unsigned char rock = Tile::netherrack->id, bedrock = Tile::unbreakable->id;
	for (int x = 0; x < 16; ++x)
	for (int z = 0; z < 16; ++z) {
		const float wx = xc * 16 + x + 0.5f, wz = zc * 16 + z + 0.5f;
		const bool soul   = patchNoise.getValue(wx / 24, wz / 24) + random.nextFloat() > 2.4f;
		const bool gravel = patchNoise.getValue(wx / 24 + 300, wz / 24 - 300) + random.nextFloat() > 2.8f;
		unsigned char* column = blocks + (x << 11 | z << 7);

		// shores and low ground get soul sand and gravel, three deep
		int depth = 0;
		for (int y = 100; y > 0; --y) {
			if (column[y] != rock) { depth = 0; continue; }
			if (++depth > 3) continue;
			if (y > 24 && y < 72 && column[y + depth] == 0) {
				if (soul) column[y] = Tile::hellSand->id;
				else if (gravel && y < 40) column[y] = Tile::gravel->id;
			}
		}

		for (int y = 0; y < 5; ++y)
			if (y <= random.nextInt(5)) column[y] = bedrock;
		for (int y = 122; y < 128; ++y)
			if (y >= 126 || y >= 122 + random.nextInt(5)) column[y] = bedrock;
	}
}

void NetherLevelSource::postProcess(ChunkSource* parent, int xc, int zc) {
	level->isGeneratingTerrain = true;
	if (LEVEL_WIDTH > 256 && level->rule(GameRule::STRUCTURES)) BigStructures::fortress(level, this, xc, zc);
	random.setSeed(((long)(xc * 7919 + zc * 104729)) ^ level->getSeed());
	const int xo = xc * 16, zo = zc * 16;
	for (int i = 0; i < 5; ++i)
		placeGlowstone(xo + random.nextInt(16), 40 + random.nextInt(80), zo + random.nextInt(16));
	for (int i = 0; i < 12; ++i)
		placeVein(Tile::netherQuartzOre->id, xo + random.nextInt(16), 10 + random.nextInt(108), zo + random.nextInt(16), 12);
	for (int i = 0; i < 4; ++i)
		placeVein(JavaId::MAGMA, xo + random.nextInt(16), 27 + random.nextInt(10), zo + random.nextInt(16), 28);
	for (int i = 0; i < 6; ++i) {
		const int x = xo + random.nextInt(16), z = zo + random.nextInt(16);
		int y = 33 + random.nextInt(60);
		while (y > 33 && level->isEmptyTile(x, y - 1, z)) --y;
		if (level->isEmptyTile(x, y, z) && level->isSolidRenderTile(x, y - 1, z))
			level->setTileNoUpdate(x, y, z, random.nextInt(2) ? Tile::mushroom1->id : Tile::mushroom2->id);
	}
	level->isGeneratingTerrain = false;
}

/// A cluster that hangs from the roof and spreads out
void NetherLevelSource::placeGlowstone(int x, int y, int z) {
	while (y < 120 && level->isEmptyTile(x, y, z)) ++y;
	if (level->getTile(x, y, z) != Tile::netherrack->id || !level->isEmptyTile(x, y - 1, z)) return;
	--y;
	level->setTileNoUpdate(x, y, z, Tile::lightGem->id);
	for (int i = 0; i < 400; ++i) {
		const int xt = x + random.nextInt(8) - random.nextInt(8);
		const int yt = y - random.nextInt(10);
		const int zt = z + random.nextInt(8) - random.nextInt(8);
		if (yt < 1 || !level->isEmptyTile(xt, yt, zt)) continue;
		const int id = Tile::lightGem->id;
		int touching = 0;
		touching += level->getTile(xt - 1, yt, zt) == id;
		touching += level->getTile(xt + 1, yt, zt) == id;
		touching += level->getTile(xt, yt - 1, zt) == id;
		touching += level->getTile(xt, yt + 1, zt) == id;
		touching += level->getTile(xt, yt, zt - 1) == id;
		touching += level->getTile(xt, yt, zt + 1) == id;
		if (touching == 1) level->setTileNoUpdate(xt, yt, zt, id);
	}
}

void NetherLevelSource::placeVein(int tile, int x, int y, int z, int count) {
	for (int i = 0; i < count; ++i) {
		if (level->getTile(x, y, z) == Tile::netherrack->id) level->setTileNoUpdate(x, y, z, tile);
		switch (random.nextInt(6)) {
			case 0: ++x; break;
			case 1: --x; break;
			case 2: ++z; break;
			case 3: --z; break;
			case 4: ++y; break;
			case 5: --y; break;
		}
	}
}

Biome::MobList NetherLevelSource::getMobsAt(const MobCategory& category, int x, int y, int z) {
	Biome::MobList mobs;
	if (&category != &MobCategory::monster) return mobs;
	// Blazes keep to the fortress
	int below = level->getTile(x, y - 1, z);
	if (below == Tile::netherBrick->id) {
		mobs.push_back(Biome::MobSpawnerData(MobTypes::Blaze, 12, 1, 2));
		mobs.push_back(Biome::MobSpawnerData(MobTypes::WitherSkeleton, 8, 1, 3));
		mobs.push_back(Biome::MobSpawnerData(MobTypes::PigZombie, 5, 1, 3));
	} else {
		mobs.push_back(Biome::MobSpawnerData(MobTypes::PigZombie, 14, 2, 4));
		mobs.push_back(Biome::MobSpawnerData(MobTypes::Ghast, 6, 1, 1));
		mobs.push_back(Biome::MobSpawnerData(MobTypes::MagmaCube, 5, 1, 2));
	}
	return mobs;
}
