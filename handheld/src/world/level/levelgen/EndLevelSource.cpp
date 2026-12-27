#include "EndLevelSource.h"
#include "BigStructures.h"
#include "../Level.h"
#include "../chunk/LevelChunk.h"
#include "../dimension/OtherDimensions.h"
#include "../tile/Tile.h"
#include "../../entity/EntityTypes.h"
#include "../../entity/MobCategory.h"
#include "../../../util/Mth.h"

EndLevelSource::EndLevelSource(Level* level, long seed)
:	level(level),
	random(seed ^ 0x454E44),
	top(&random, 4), bottom(&random, 4), edge(&random, 3)
{
}

LevelChunk* EndLevelSource::getChunk(int xc, int zc) {
	unsigned char* blocks = new unsigned char[LevelChunk::ChunkBlockCount];
	memset(blocks, 0, LevelChunk::ChunkBlockCount);
	LevelChunk* chunk = new LevelChunk(level, blocks, xc, zc);

	// A lens: gently rolling on top, a ragged cone hanging underneath
	for (int x = 0; x < 16; ++x)
	for (int z = 0; z < 16; ++z) {
		const float wx = xc * 16 + x + 0.5f, wz = zc * 16 + z + 0.5f;
		const float dx = wx - EndDimension::center(), dz = wz - EndDimension::center();
		const float radius = 66 + edge.getValue(wx / 20, wz / 20) * 3;
		const float t = 1 - Mth::sqrt(dx * dx + dz * dz) / radius; // 1 centre, 0 rim
		if (t <= 0) continue;
		const float rim = t < 0.25f ? t * 4 : 1;
		const int y1 = (int)(56 + rim * 6 + top.getValue(wx / 26, wz / 26) * 0.5f * rim);
		const int y0 = (int)(54 - Mth::sqrt(t) * 30 - bottom.getValue(wx / 9, wz / 9) * 1.6f * rim);
		unsigned char* column = blocks + (x << 11 | z << 7);
		for (int y = Mth::Max(y0, 4); y <= y1 && y < 100; ++y)
			column[y] = Tile::whiteStone->id;
	}
	if (LEVEL_WIDTH > 256) {
		const std::vector<BigStructures::Isle>& all = BigStructures::isles(level->getSeed());
		for (unsigned i = 0; i < all.size(); ++i) {
			const BigStructures::Isle& s = all[i];
			const int reach = s.radius + 8;
			if (s.x + reach < xc * 16 || s.x - reach > xc * 16 + 15 || s.z + reach < zc * 16 || s.z - reach > zc * 16 + 15) continue;
			for (int x = 0; x < 16; ++x) for (int z = 0; z < 16; ++z) {
				const float wx = xc * 16 + x + 0.5f, wz = zc * 16 + z + 0.5f, dx = wx - s.x, dz = wz - s.z;
				const float t = 1 - Mth::sqrt(dx * dx + dz * dz) / (s.radius + edge.getValue(wx / 14, wz / 14) * (s.radius > 14 ? 2.5f : 1));
				if (t <= 0) continue;
				// flat where a city stands, else a low hill
				const int y1 = s.top - (t < 0.12f ? 1 : 0) + (s.city < 0 ? (int)(Mth::sqrt(t) * s.radius * 0.12f + top.getValue(wx / 22, wz / 22) * 0.4f * t) : 0);
				const int y0 = (int)(s.top - 1 - Mth::sqrt(t) * s.radius * 0.75f - bottom.getValue(wx / 9, wz / 9) * 1.4f * Mth::Min(t * 3, 1.0f));
				unsigned char* column = blocks + (x << 11 | z << 7);
				for (int y = Mth::Max(y0, 4); y <= y1 && y < 100; ++y) column[y] = Tile::whiteStone->id;
			}
		}
	}
	chunk->seal();
	chunk->recalcHeightmap();
	return chunk;
}

void EndLevelSource::postProcess(ChunkSource* parent, int xc, int zc) {
	level->isGeneratingTerrain = true;
	random.setSeed(((long)(xc * 7919 + zc * 104729)) ^ level->getSeed());
	BigStructures::endLand(level, xc, zc, random);
	level->isGeneratingTerrain = false;
}

Biome::MobList EndLevelSource::getMobsAt(const MobCategory& category, int x, int y, int z) {
	Biome::MobList mobs;
	if (&category == &MobCategory::monster)
		mobs.push_back(Biome::MobSpawnerData(MobTypes::Enderman, 12, 1, 3));
	return mobs;
}
