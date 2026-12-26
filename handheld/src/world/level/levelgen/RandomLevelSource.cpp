#include "RandomLevelSource.h"
#include "Caves.h"
#include "Structures.h"
#include "BigStructures.h"
#include "../tile/JavaTiles.h"

#include "feature/FeatureInclude.h"
#include "feature/BirchFeature.h"
#include "feature/PineFeature.h"
#include "feature/SpruceFeature.h"
#include "feature/BiomeTrees.h"
#include "feature/TallgrassFeature.h"
#include "../Level.h"
#include "../MobSpawner.h"
#include "../biome/Biome.h"
#include "../biome/BiomeSource.h"
#include "../chunk/LevelChunk.h"
#include "../material/Material.h"
#include "../tile/Tile.h"
#include "../tile/BiomeTiles.h"
#include "../tile/HeavyTile.h"
#include "../tile/TallGrass.h"
#include "../../../util/Random.h"
#include "../../../util/Mth.h"

RandomLevelSource::RandomLevelSource(Level* level, long seed, int version, bool spawnMobs)
:	random(seed),
	level(level),
	lperlinNoise1(&random, 16),
	lperlinNoise2(&random, 16),
	perlinNoise1(&random, 8),
	surfaceNoise(&random, 4),
	depthNoise(&random, 16),
	forestNoise(&random, 8),
	spawnMobs(spawnMobs),
	pnr(NULL), ar(NULL), br(NULL), dr(NULL)
{
	for (int i = -2; i <= 2; ++i)
		for (int k = -2; k <= 2; ++k) weights[i + 2 + (k + 2) * 5] = 10.0f / Mth::sqrt(i * i + k * k + 0.2f);

	// the mesa's layers: the same everywhere in a world
	Random r(seed);
	enum { PLAIN = 255 };
	memset(bands, PLAIN, sizeof(bands));
	for (int i = 0; i < 64; ++i) { i += r.nextInt(5) + 1; if (i < 64) bands[i] = StainedClayTile::ORANGE; }
	const int colors[3] = { StainedClayTile::YELLOW, StainedClayTile::BROWN, StainedClayTile::RED };
	for (int c = 0; c < 3; ++c)
		for (int n = r.nextInt(4) + 2; n > 0; --n) {
			const int thick = r.nextInt(3) + (c == 1 ? 2 : 1), at = r.nextInt(64);
			for (int i = 0; i < thick && at + i < 64; ++i) bands[at + i] = colors[c];
		}
	for (int n = r.nextInt(3) + 3, at = 0; n > 0; --n) {
		at += r.nextInt(16) + 4;
		if (at >= 63) break;
		bands[at] = StainedClayTile::WHITE;
		if (r.nextInt(2)) bands[at - 1] = StainedClayTile::SILVER;
		if (r.nextInt(2)) bands[at + 1] = StainedClayTile::SILVER;
	}
}

RandomLevelSource::~RandomLevelSource() {
	delete[] pnr;
	delete[] ar;
	delete[] br;
	delete[] dr;
}

//
// Shape
//
void RandomLevelSource::getHeights(int xc, int zc) {
	const float s = 684.412f;
	const int x = xc * 4, z = zc * 4;
	dr = depthNoise.getRegion(dr, x, z, NX, NZ, 200.0f, 200.0f, 0.5f);
	pnr = perlinNoise1.getRegion(pnr, (float)x, 0, (float)z, NX, NY, NZ, s / 80, s / 160, s / 80);
	ar = lperlinNoise1.getRegion(ar, (float)x, 0, (float)z, NX, NY, NZ, s, s, s);
	br = lperlinNoise2.getRegion(br, (float)x, 0, (float)z, NX, NY, NZ, s, s, s);

	BiomeSource* biomes = level->getBiomeSource();
	Biome* around[9 * 9];
	for (int i = 0; i < 9; ++i) for (int k = 0; k < 9; ++k) around[i * 9 + k] = Biome::get(biomes->getCoarse(x + i - 2, z + k - 2));

	int p = 0;
	for (int xx = 0; xx < NX; ++xx)
		for (int zz = 0; zz < NZ; ++zz) {
			// blend the heights of the biomes about, the low ones counting for more
			float scale = 0, depth = 0, total = 0;
			const float own = around[(xx + 2) * 9 + zz + 2]->depth;
			for (int i = 0; i < 5; ++i)
				for (int k = 0; k < 5; ++k) {
					const Biome* b = around[(xx + i) * 9 + zz + k];
					float w = weights[i + k * 5] / (b->depth + 2);
					if (b->depth > own) w /= 2;
					scale += b->scale * w; depth += b->depth * w; total += w;
				}
			scale = scale / total * 0.9f + 0.1f;
			depth = (depth / total * 4 - 1) / 8;

			float d = dr[xx * NZ + zz] / 8000;
			if (d < 0) d = -d * 0.3f;
			d = d * 3 - 2;
			if (d < 0) d = Mth::Max(d / 2, -1.0f) / 2.8f;
			else d = Mth::Min(d, 1.0f) / 8;
			depth = 8.5f + (depth + d * 0.2f) * 8.5f / 8 * 4;

			for (int yy = 0; yy < NY; ++yy, ++p) {
				float off = (yy - depth) * 6 / scale;
				if (off < 0) off *= 4;
				const float v = (pnr[p] / 10 + 1) / 2, lo = ar[p] / 512, hi = br[p] / 512;
				float val = (v < 0 ? lo : v > 1 ? hi : lo + (hi - lo) * v) - off;
				if (yy > NY - 4) { // nothing reaches the top
					const float slide = (yy - (NY - 4)) / 3.0f;
					val = val * (1 - slide) - 10 * slide;
				}
				heights[p] = val;
			}
		}
}

void RandomLevelSource::prepareHeights(int xc, int zc, unsigned char* blocks) {
	getHeights(xc, zc);
	const unsigned char rock = Tile::rock->id, water = Tile::calmWater->id;
	for (int cx = 0; cx < 4; ++cx)
		for (int cz = 0; cz < 4; ++cz)
			for (int cy = 0; cy < NY - 1; ++cy) {
				const float* h = heights + ((cx * NZ + cz) * NY + cy);
				float s0 = h[0], s1 = h[NY], s2 = h[NZ * NY], s3 = h[NZ * NY + NY];
				const float a0 = (h[1] - s0) / 8, a1 = (h[NY + 1] - s1) / 8, a2 = (h[NZ * NY + 1] - s2) / 8, a3 = (h[NZ * NY + NY + 1] - s3) / 8;
				for (int y = cy * 8; y < cy * 8 + 8; ++y) {
					float l = s0, r = s1;
					for (int x = cx * 4; x < cx * 4 + 4; ++x) {
						float v = l;
						const float step = (r - l) / 4;
						for (int z = cz * 4; z < cz * 4 + 4; ++z) {
							blocks[x << 11 | z << 7 | y] = v > 0 ? rock : y < SEA ? water : 0;
							v += step;
						}
						l += (s2 - s0) / 4; r += (s3 - s1) / 4;
					}
					s0 += a0; s1 += a1; s2 += a2; s3 += a3;
				}
			}
}

//
// Surface
//
void RandomLevelSource::buildSurface(LevelChunk* chunk, unsigned char* blocks, int x, int z, Biome* b) {
	const float noise = surface[x * 16 + z];
	const int runDepth = (int)(noise / 3 + 3 + random.nextFloat() * 0.25f), column = x << 11 | z << 7;
	int top = b->topMaterial, fill = b->material, topData = 0;
	switch (b->id) {
	case Biome::EXTREME_HILLS: if (noise > 1) top = fill = Tile::rock->id; break;
	case Biome::SAVANNA_PLATEAU: if (noise > 1.75f) top = fill = Tile::rock->id; break;
	case Biome::MEGA_TAIGA: case Biome::MEGA_TAIGA_HILLS:
		if (noise > 1.75f) { top = Tile::dirt->id; topData = DirtTile::COARSE; }
		else if (noise > -0.95f) { top = Tile::dirt->id; topData = DirtTile::PODZOL; }
		break;
	}
	const int bTop = top, bFill = fill;
	int run = -1;
	for (int y = 127; y >= 0; --y) {
		unsigned char& t = blocks[column | y];
		if (y <= random.nextInt(5)) { t = Tile::unbreakable->id; continue; }
		if (t == 0) { run = -1; continue; }
		if (t != Tile::rock->id) continue;
		if (run == -1) {
			if (runDepth <= 0) { top = 0; fill = Tile::rock->id; }
			else if (y >= SEA - 4 && y <= SEA + 1) { top = bTop; fill = bFill; }
			if (y < SEA && top == 0) top = b->getTemperature(y) < 0.15f ? Tile::ice->id : Tile::calmWater->id;
			run = runDepth;
			if (y >= SEA - 1) {
				t = top;
				if (top == bTop && topData) chunk->data.set(column | y, topData);
			} else if (y < SEA - 7 - runDepth) { top = 0; fill = Tile::rock->id; t = Tile::gravel->id; }
			else t = fill;
		} else if (run > 0) {
			t = fill;
			if (--run == 0 && fill == Tile::sand->id && runDepth > 1) { run = random.nextInt(4) + Mth::Max(0, y - 63); fill = Tile::sandStone->id; }
		}
	}
}

int RandomLevelSource::clayBand(int x, int y) {
	const int wave = Mth::floor(surfaceNoise.getValue(x / 512.0f, x / 512.0f) * 2 + 0.5f);
	return bands[(y + wave + 64) & 63];
}

void RandomLevelSource::setClay(LevelChunk* chunk, unsigned char* blocks, int offs, int band) {
	if (band == 255) { blocks[offs] = Tile::hardenedClay->id; return; }
	blocks[offs] = Tile::stainedClay->id;
	chunk->data.set(offs, band);
}

void RandomLevelSource::buildMesa(LevelChunk* chunk, unsigned char* blocks, int x, int z, Biome* b) {
	const float noise = surface[x * 16 + z];
	const int runDepth = (int)(noise / 3 + 3 + random.nextFloat() * 0.25f), column = x << 11 | z << 7;
	const bool cosine = Mth::cos(noise / 3 * Mth::PI) > 0;
	const int wx = chunk->x * 16 + x;
	int run = -1;
	bool sandy = false;
	for (int y = 127; y >= 0; --y) {
		const int offs = column | y;
		if (y <= random.nextInt(5)) { blocks[offs] = Tile::unbreakable->id; continue; }
		if (blocks[offs] == 0) { run = -1; continue; }
		if (blocks[offs] != Tile::rock->id) continue;
		if (run == -1) {
			sandy = false;
			run = runDepth + Mth::Max(0, y - SEA);
			if (y >= SEA - 1) {
				if (b->id == Biome::MESA_PLATEAU_F && y > 86 + runDepth * 2) {
					blocks[offs] = cosine ? Tile::dirt->id : ((Tile*)Tile::grass)->id;
					if (cosine) chunk->data.set(offs, DirtTile::COARSE);
				} else if (y > 66 + runDepth) {
					if (y <= 64 || y > 127) setClay(chunk, blocks, offs, StainedClayTile::ORANGE);
					else setClay(chunk, blocks, offs, cosine ? 255 : clayBand(wx, y));
				} else {
					blocks[offs] = Tile::sand->id;
					chunk->data.set(offs, 1);
					sandy = true;
				}
			} else setClay(chunk, blocks, offs, StainedClayTile::ORANGE);
		} else if (run > 0) {
			--run;
			setClay(chunk, blocks, offs, sandy ? (int)StainedClayTile::ORANGE : clayBand(wx, y));
		}
	}
}

int RandomLevelSource::groundOf(int xc, int zc, int x, int z) {
	xc += x >> 4; zc += z >> 4;
	std::vector<unsigned char> blocks(LevelChunk::ChunkBlockCount);
	prepareHeights(xc, zc, &blocks[0]);
	int y = 127;
	while (y > 0 && !blocks[(x & 15) << 11 | (z & 15) << 7 | y]) --y;
	return y;
}

LevelChunk* RandomLevelSource::getChunk(int xc, int zc) {
	return finishChunk(beginChunk(xc, zc));
}

/// Biomes and the shape of the land
LevelChunk* RandomLevelSource::beginChunk(int xc, int zc) {
	unsigned char* blocks = new unsigned char[LevelChunk::ChunkBlockCount];
	LevelChunk* chunk = new LevelChunk(level, blocks, xc, zc);
	level->getBiomeSource()->getChunkBiomes(xc, zc, chunk->biomes);
	if (level->rule(GameRule::SUPERFLAT)) {
		static const unsigned char LAYERS[4] = { 7, 3, 3, 2 };
		memset(blocks, 0, LevelChunk::ChunkBlockCount);
		for (int i = 0; i < LevelChunk::ChunkBlockCount; i += 128) memcpy(blocks + i, LAYERS, 4);
		return chunk;
	}
	prepareHeights(xc, zc, blocks);
	return chunk;
}

/// Grass, sand and bedrock. Seeds itself, so other land may be made in between.
LevelChunk* RandomLevelSource::finishChunk(LevelChunk* chunk) {
	const int xc = chunk->x, zc = chunk->z;
	unsigned char* blocks = chunk->rawBlocks();
	if (level->rule(GameRule::SUPERFLAT)) { chunk->seal(); return chunk; }
	random.setSeed((long)(xc * 341872712l + zc * 132899541l));
	const float s = 0.0625f;
	surfaceNoise.getRegion(surface, xc * 16, zc * 16, 16, 16, s, s, 0.5f);
	for (int x = 0; x < 16; ++x)
		for (int z = 0; z < 16; ++z) {
			Biome* b = Biome::get(chunk->biomes[z << 4 | x]);
			if (b->id >= Biome::MESA && b->id <= Biome::MESA_PLATEAU) buildMesa(chunk, blocks, x, z, b);
			else buildSurface(chunk, blocks, x, z, b);
		}
	Caves(level->getSeed()).carve(xc, zc, blocks);
	chunk->seal();
	return chunk;
}

//
// What grows
//
void RandomLevelSource::plantTrees(Biome* b, int xo, int zo) {
	int count = b->trees;
	if (count < 0) return;
	if (random.nextFloat() < (b->id == Biome::PLAINS ? 0.05f : 0.1f)) ++count;
	if (b->id == Biome::ROOFED_FOREST) {
		for (int i = 0; i < 4; ++i)
			for (int k = 0; k < 4; ++k) {
				const int x = xo + i * 4 + 9 + random.nextInt(3), z = zo + k * 4 + 9 + random.nextInt(3), y = level->getHeightmap(x, z);
				if (random.nextInt(20) == 0) BigMushroomFeature().place(level, &random, x, y, z);
				else if (random.nextInt(3) != 0) DarkOakFeature().place(level, &random, x, y, z);
				else if (random.nextInt(5) == 0) BirchFeature().place(level, &random, x, y, z);
				else TreeFeature(false).place(level, &random, x, y, z);
			}
		return;
	}
	for (int i = 0; i < count; ++i) {
		const int x = xo + random.nextInt(16) + 8, z = zo + random.nextInt(16) + 8, y = level->getHeightmap(x, z);
		Feature* tree;
		switch (b->id) {
		case Biome::BIRCH_FOREST: case Biome::BIRCH_HILLS: tree = new BirchFeature(); break;
		case Biome::FOREST: case Biome::FOREST_HILLS:
			if (random.nextInt(5) == 0) tree = new BirchFeature();
			else if (random.nextInt(10) == 0) tree = new BigOakFeature();
			else tree = new TreeFeature(false);
			break;
		case Biome::PLAINS: if (random.nextInt(3) == 0) tree = new BigOakFeature(); else tree = new TreeFeature(false); break;
		case Biome::TAIGA: case Biome::TAIGA_HILLS: case Biome::COLD_TAIGA: case Biome::COLD_TAIGA_HILLS:
		case Biome::ICE_PLAINS: case Biome::ICE_MOUNTAINS:
			if (random.nextInt(3) == 0) tree = new PineFeature(); else tree = new SpruceFeature();
			break;
		case Biome::MEGA_TAIGA: case Biome::MEGA_TAIGA_HILLS:
			if (random.nextInt(3) == 0) tree = new MegaTreeFeature(false);
			else if (random.nextInt(3) == 0) tree = new PineFeature();
			else tree = new SpruceFeature();
			break;
		case Biome::EXTREME_HILLS: case Biome::EXTREME_HILLS_EDGE: case Biome::EXTREME_HILLS_PLUS:
			if (random.nextInt(3) > 0) tree = new SpruceFeature(); else tree = new TreeFeature(false);
			break;
		case Biome::SWAMPLAND: tree = new SwampTreeFeature(); break;
		case Biome::JUNGLE: case Biome::JUNGLE_HILLS: case Biome::JUNGLE_EDGE:
			if (random.nextInt(10) == 0) tree = new BigOakFeature();
			else if (random.nextInt(2) == 0) tree = new JungleTreeFeature(true);
			else if (b->id != Biome::JUNGLE_EDGE && random.nextInt(4) == 0) tree = new MegaTreeFeature(true);
			else tree = new JungleTreeFeature(false);
			break;
		case Biome::SAVANNA: case Biome::SAVANNA_PLATEAU:
			if (random.nextInt(5) > 0) tree = new AcaciaFeature(); else tree = new TreeFeature(false);
			break;
		default: tree = new TreeFeature(false);
		}
		tree->init(1, 1, 1);
		tree->place(level, &random, x, y, z);
		delete tree;
	}
}

/// Two blocks high: sunflowers and grass on the plains, lilac, roses and peonies in woods, large ferns in taiga
void RandomLevelSource::growTallPlants(Biome* b, int xo, int zo) {
	int tries = 0, kind = -1;
	switch (b->id) {
	case Biome::PLAINS: tries = 3; break;
	case Biome::FOREST: case Biome::FOREST_HILLS: case Biome::ROOFED_FOREST: tries = random.nextInt(5) - 1; break;
	case Biome::BIRCH_FOREST: case Biome::BIRCH_HILLS: tries = random.nextInt(4); break;
	case Biome::MEGA_TAIGA: case Biome::MEGA_TAIGA_HILLS: case Biome::TAIGA: case Biome::TAIGA_HILLS: tries = 3; kind = 3; break;
	case Biome::SAVANNA: case Biome::SAVANNA_PLATEAU: tries = 4; kind = 2; break;
	}
	for (int i = 0; i < tries; ++i) {
		const int x = xo + random.nextInt(16) + 8, z = zo + random.nextInt(16) + 8;
		static const int WOODS[3] = { 1, 4, 5 };
		const int k = kind >= 0 ? kind : b->id == Biome::PLAINS ? (random.nextInt(4) == 0 ? 0 : 2) : WOODS[random.nextInt(3)];
		for (int n = 0; n < 16; ++n) {
			const int bx = x + random.nextInt(8) - random.nextInt(8), bz = z + random.nextInt(8) - random.nextInt(8), by = level->getHeightmap(bx, bz);
			if (by < 2 || by > 125 || level->getTile(bx, by - 1, bz) != Tile::grass->id || !level->isEmptyTile(bx, by, bz) || !level->isEmptyTile(bx, by + 1, bz)) continue;
			level->setTileAndDataNoUpdate(bx, by, bz, JavaId::DOUBLE_PLANT, k);
			level->setTileAndDataNoUpdate(bx, by + 1, bz, JavaId::DOUBLE_PLANT, 8);
		}
	}
}

/// Pumpkins and melons, on grass
void RandomLevelSource::growPatch(int tile, int x, int z) {
	for (int n = 0; n < 24; ++n) {
		const int bx = x + random.nextInt(8) - random.nextInt(8), bz = z + random.nextInt(8) - random.nextInt(8), by = level->getHeightmap(bx, bz);
		if (by > 1 && by < 126 && level->isEmptyTile(bx, by, bz) && level->getTile(bx, by - 1, bz) == Tile::grass->id)
			level->setTileAndDataNoUpdate(bx, by, bz, tile, tile == JavaId::PUMPKIN ? random.nextInt(4) : 0);
	}
}

/// Freezes still water and covers the ground where it is cold enough
void RandomLevelSource::snowAndIce(int xo, int zo) {
	for (int x = xo; x < xo + 16; ++x)
		for (int z = zo; z < zo + 16; ++z) {
			const Biome* b = level->getBiome(x, z);
			if (b->temperature > 0.35f) continue;
			const int y = level->getTopSolidBlock(x, z);
			if (y <= 0 || y >= 127 || b->getTemperature(y) >= 0.15f) continue;
			// ice first: the top solid block may lie under water
			for (int w = SEA; w >= SEA - 1; --w)
				if (level->getTile(x, w, z) == Tile::calmWater->id && level->isEmptyTile(x, w + 1, z)) level->setTileNoUpdate(x, w, z, Tile::ice->id);
			if (level->isEmptyTile(x, y, z) && level->getMaterial(x, y - 1, z)->blocksMotion() && level->getTile(x, y - 1, z) != Tile::ice->id)
				level->setTileNoUpdate(x, y, z, Tile::topSnow->id);
		}
}

void RandomLevelSource::postProcess(ChunkSource* parent, int xt, int zt) {
	level->isGeneratingTerrain = true;
    HeavyTile::instaFall = true;
	const int xo = xt * 16, zo = zt * 16;
	Biome* biome = level->getBiome(xo + 16, zo + 16);

    random.setSeed(level->getSeed());
    int xScale = random.nextInt() / 2 * 2 + 1;
    int zScale = random.nextInt() / 2 * 2 + 1;
    random.setSeed(((xt * xScale) + (zt * zScale)) ^ level->getSeed());

	if (level->rule(GameRule::SUPERFLAT)) {
		if (level->rule(GameRule::STRUCTURES)) Structures(level, random).place(xt, zt); // villages and nothing else
		if (spawnMobs && !level->isClientSide) MobSpawner::postProcessSpawnMobs(level, biome, xo + 8, zo + 8, 16, 16, &random);
		HeavyTile::instaFall = false;
		level->isGeneratingTerrain = false;
		return;
	}

	#define AT8 xo + random.nextInt(16) + 8
	#define ATZ8 zo + random.nextInt(16) + 8
	static const struct { short count, size, top; } ORES[] = { { 20, 32, 128 }, { 10, 32, 128 }, { 20, 16, 128 }, { 20, 8, 64 }, { 2, 8, 32 }, { 8, 7, 16 }, { 1, 7, 16 } };
	const int oreIds[] = { Tile::dirt->id, Tile::gravel->id, Tile::coalOre->id, Tile::ironOre->id, Tile::goldOre->id, Tile::redStoneOre->id, Tile::emeraldOre->id };
	// granite, diorite, andesite; before the ores, which may lie in them
	for (int i = 0; i < 12; ++i) {
		const int x = xo + random.nextInt(16), y = random.nextInt(80), z = zo + random.nextInt(16);
		OreFeature(Tile::rock->id, 33, 1 + i % 3 * 2).place(level, &random, x, y, z);
	}
	for (int o = 0; o < 7; ++o)
		for (int i = 0; i < ORES[o].count; ++i) {
			const int x = xo + random.nextInt(16), y = random.nextInt(ORES[o].top), z = zo + random.nextInt(16);
			OreFeature(oreIds[o], ORES[o].size).place(level, &random, x, y, z);
		}
	{
		const int x = xo + random.nextInt(16), y = random.nextInt(16) + random.nextInt(16), z = zo + random.nextInt(16);
		OreFeature(Tile::lapisOre->id, 6).place(level, &random, x, y, z);
	}
	if (biome->id == Biome::MESA || biome->id == Biome::MESA_PLATEAU || biome->id == Biome::MESA_PLATEAU_F)
		for (int i = 0; i < 20; ++i) {
			const int x = xo + random.nextInt(16), y = 32 + random.nextInt(48), z = zo + random.nextInt(16);
			OreFeature(Tile::goldOre->id, 8).place(level, &random, x, y, z);
		}
	if (biome->id == Biome::EXTREME_HILLS || biome->id == Biome::EXTREME_HILLS_EDGE || biome->id == Biome::EXTREME_HILLS_PLUS)
		for (int i = 3 + random.nextInt(6); i > 0; --i) {
			const int x = xo + 8 + random.nextInt(16), y = 4 + random.nextInt(28), z = zo + 8 + random.nextInt(16);
			if (level->getTile(x, y, z) == Tile::rock->id) level->setTileNoUpdate(x, y, z, JavaId::EMERALD_ORE);
			if (i < 4) { const int sx = xo + random.nextInt(16), sy = random.nextInt(64), sz = zo + random.nextInt(16); OreFeature(JavaId::INFESTED, 9).place(level, &random, sx, sy, sz); }
		}
	for (int i = 0; i < 10; ++i) {
		const int x = xo + random.nextInt(16), y = random.nextInt(128), z = zo + random.nextInt(16);
		ClayFeature(32).place(level, &random, x, y, z);
	}

	if (level->rule(GameRule::STRUCTURES) && !BigStructures::place(level, this, xt, zt)) Structures(level, random).place(xt, zt);

	plantTrees(biome, xo, zo);
	for (int i = 0; i < biome->bigMushrooms; ++i) {
		const int x = AT8, z = ATZ8;
		BigMushroomFeature().place(level, &random, x, level->getHeightmap(x, z), z);
	}
	for (int i = 0; i < biome->flowers; ++i) {
		const int x = AT8, z = ATZ8, y = random.nextInt(level->getHeightmap(x, z) + 32);
		int kind = random.nextInt(3) > 0 ? -1 : 0; // -1 the dandelion
		if (biome->id == Biome::SWAMPLAND) kind = 1;
		else if (biome->id == Biome::PLAINS) {
			if (random.nextInt(5) == 0) kind = 4 + random.nextInt(4);             // tulips
			else if (random.nextInt(3) > 0) kind = random.nextInt(3) == 0 ? 0 : random.nextInt(2) ? 3 : 8;
		} else if (biome->id == Biome::FOREST || biome->id == Biome::FOREST_HILLS) {
			if (random.nextInt(4) == 0) kind = random.nextInt(2) ? 2 : 4 + random.nextInt(5);
		}
		FlowerFeature(kind < 0 ? Tile::flower->id : Tile::rose->id, kind < 0 ? 0 : kind).place(level, &random, x, Mth::Min(y, 126), z);
	}
	for (int i = 0; i < biome->grass; ++i) {
		const int x = AT8, z = ATZ8, y = random.nextInt(level->getHeightmap(x, z) * 2 + 1);
		const bool fern = (biome->id == Biome::TAIGA || biome->id == Biome::MEGA_TAIGA || biome->id == Biome::MEGA_TAIGA_HILLS || biome->id == Biome::TAIGA_HILLS) ? random.nextInt(5) > 0
			: (biome->id == Biome::JUNGLE || biome->id == Biome::JUNGLE_HILLS) && random.nextInt(4) == 0;
		TallgrassFeature(Tile::tallgrass->id, fern ? TallGrass::FERN : TallGrass::TALL_GRASS).place(level, &random, x, Mth::Min(y, 126), z);
	}
	growTallPlants(biome, xo, zo);
	for (int i = 0; i < biome->deadBush; ++i) {
		int x = AT8, z = ATZ8, y = level->getHeightmap(x, z);
		for (int n = 0; n < 4; ++n) {
			const int bx = x + random.nextInt(8) - random.nextInt(8), bz = z + random.nextInt(8) - random.nextInt(8), by = level->getHeightmap(bx, bz);
			if (level->isEmptyTile(bx, by, bz) && ((Bush*)Tile::deadBush)->canSurvive(level, bx, by, bz)) level->setTileNoUpdate(bx, by, bz, Tile::deadBush->id);
		}
	}
	for (int i = 0; i < biome->lilies; ++i) {
		const int x = AT8, z = ATZ8;
		for (int n = 0; n < 10; ++n) {
			const int bx = x + random.nextInt(8) - random.nextInt(8), bz = z + random.nextInt(8) - random.nextInt(8);
			if (level->isEmptyTile(bx, SEA, bz) && level->getTile(bx, SEA - 1, bz) == Tile::calmWater->id) level->setTileNoUpdate(bx, SEA, bz, Tile::waterLily->id);
		}
	}
	for (int i = 0; i <= biome->mushrooms; ++i) {
		if (random.nextInt(4) == 0) { const int x = AT8, z = ATZ8; FlowerFeature(Tile::mushroom1->id).place(level, &random, x, level->getHeightmap(x, z), z); }
		if (random.nextInt(8) == 0) { const int x = AT8, z = ATZ8; FlowerFeature(Tile::mushroom2->id).place(level, &random, x, level->getHeightmap(x, z), z); }
	}
	for (int i = 0; i < biome->reeds + 10; ++i) {
		const int x = AT8, z = ATZ8, y = random.nextInt(level->getHeightmap(x, z) * 2 + 1);
		ReedsFeature().place(level, &random, x, Mth::Min(y, 126), z);
	}
	if (random.nextInt(32) == 0) growPatch(JavaId::PUMPKIN, AT8, ATZ8);
	if (biome->id == Biome::JUNGLE || biome->id == Biome::JUNGLE_HILLS || biome->id == Biome::JUNGLE_EDGE) growPatch(Tile::melon->id, AT8, ATZ8);
	for (int i = 0; i < biome->cacti; ++i) {
		const int x = AT8, z = ATZ8, y = random.nextInt(level->getHeightmap(x, z) * 2 + 1);
		CactusFeature().place(level, &random, x, Mth::Min(y, 126), z);
	}
    for (int i = 0; i < 50; i++) {
        const int x = AT8, y = random.nextInt(random.nextInt(120) + 8), z = ATZ8;
        SpringFeature(Tile::water->id).place(level, &random, x, y, z);
    }
    for (int i = 0; i < 20; i++) {
        const int x = AT8, y = random.nextInt(random.nextInt(random.nextInt(112) + 8) + 8), z = ATZ8;
        SpringFeature(Tile::lava->id).place(level, &random, x, y, z);
    }

	if (level->rule(GameRule::STRUCTURES)) Structures(level, random).placeBelow(xt, zt);

	if (spawnMobs && !level->isClientSide)
		MobSpawner::postProcessSpawnMobs(level, biome, xo + 8, zo + 8, 16, 16, &random);
	snowAndIce(xo + 8, zo + 8);

    HeavyTile::instaFall = false;
	level->isGeneratingTerrain = false;
}

Biome::MobList RandomLevelSource::getMobsAt(const MobCategory& mobCategory, int x, int y, int z) {
	return level->getBiome(x, z)->getMobs(mobCategory);
}
