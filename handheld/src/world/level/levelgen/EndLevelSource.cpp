#include "EndLevelSource.h"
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
		const float dx = wx - EndDimension::CENTER, dz = wz - EndDimension::CENTER;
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
	chunk->seal();
	chunk->recalcHeightmap();
	return chunk;
}

Biome::MobList EndLevelSource::getMobsAt(const MobCategory& category, int x, int y, int z) {
	Biome::MobList mobs;
	if (&category == &MobCategory::monster)
		mobs.push_back(Biome::MobSpawnerData(MobTypes::Enderman, 12, 1, 3));
	return mobs;
}
