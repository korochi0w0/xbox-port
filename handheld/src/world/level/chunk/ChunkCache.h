#ifndef NET_MINECRAFT_WORLD_LEVEL_CHUNK__ChunkCache_H__
#define NET_MINECRAFT_WORLD_LEVEL_CHUNK__ChunkCache_H__

//package net.minecraft.world.level.chunk;

#include "ChunkSource.h"
#include "storage/ChunkStorage.h"
#include "EmptyLevelChunk.h"
#include "../Level.h"
#include "../LevelConstants.h"
#include "../../entity/player/Player.h"
#include "../../../platform/time.h"
#include "../tile/entity/TileEntity.h"

/**
 * Holds CHUNK_SLOTS x CHUNK_SLOTS chunks. A world of that size is all in memory,
 * as this game always had it. In a wider one the slots wrap around: tick() loads
 * or generates what lies ahead of the player, a chunk at a time, and whatever held
 * the slot goes to disk. Nothing else loads chunks there; the rest of the game sees
 * hasChunk() == false and solid, invisible blocks.
 */
class ChunkCache: public ChunkSource {
public:
	/// Chunks kept ready on each side of the player's own
	static const int STREAM_RADIUS = 7;

    ChunkCache(Level* level_, ChunkStorage* storage_, ChunkSource* source_)
	:	last(NULL),
		level(level_),
		storage(storage_),
		source(source_),
		remote(false),
		wait(0),
		making(NULL),
		tidyAt(0)
	{
		isChunkCache = true;
		emptyChunk = new EmptyLevelChunk(level_, NULL, 0, 0);
		memset(chunks, 0, sizeof(chunks));
    }

	~ChunkCache() {
		delete making;
		delete source;
		delete emptyChunk;
		for (int i = 0; i < CHUNK_SLOTS * CHUNK_SLOTS; i++)
			if (chunks[i]) {
				delete chunks[i];
			}
	}

	static bool fits(int x, int z) {
		return x >= 0 && z >= 0 && x < CHUNK_CACHE_WIDTH && z < CHUNK_CACHE_WIDTH;
	}
	struct Stats { int n; float sum, worst; void add(float t) { sum += t; if (t > worst) worst = t; } };
	static Stats& stats() { static Stats s = { 0, 0, 0 }; return s; }
	static bool streaming() { return CHUNK_CACHE_WIDTH > CHUNK_SLOTS; }

    bool hasChunk(int x, int z) {
		// chunks outside the world are always available (emptyChunk)
        return !fits(x, z) || peek(x, z) != NULL;
    }

	LevelChunk* peek(int x, int z) {
		if (last != NULL && last->x == x && last->z == z) return last;
		LevelChunk* c = chunks[slotOf(x, z)];
		return c != NULL && c->x == x && c->z == z ? c : NULL;
	}

    LevelChunk* create(int x, int z) { return getChunk(x, z); }

    LevelChunk* getChunk(int x, int z) {
		if (last != NULL && last->x == x && last->z == z) return last;
		if (!fits(x, z)) return emptyChunk;
		LevelChunk* c = chunks[slotOf(x, z)];
		if (c != NULL && c->x == x && c->z == z) return last = c;
		return streaming() ? emptyChunk : fetch(x, z);
	}

	/// Another console keeps this land and sends it over: nothing is made or loaded here
	bool remote;
	void put(LevelChunk* c) {
		if (!fits(c->x, c->z)) { delete c; return; }
		if (LevelChunk* old = chunks[slotOf(c->x, c->z)]) { // what stood in the one that makes room
			for (unsigned i = 0; i < level->entities.size(); ++i) { Entity* e = level->entities[i]; if (e->inChunk && e->xChunk == old->x && e->zChunk == old->z) e->inChunk = false; }
			TileEntityList kept;
			for (unsigned i = 0; i < level->tileEntities.size(); ++i) { TileEntity* t = level->tileEntities[i]; if (t->x >> 4 != old->x || t->z >> 4 != old->z) kept.push_back(t); else delete t; }
			level->tileEntities.swap(kept);
		}
		clearSlot(c->x, c->z);
		install(c, true);
	}
	/// Loads or makes the chunk now
	void ensure(int x, int z) { if (fits(x, z) && !peek(x, z)) fetch(x, z); }

	void loadAround(int xc, int zc, int r) {
		for (int x = xc - r; x <= xc + r; ++x)
			for (int z = zc - r; z <= zc + r; ++z) ensure(x, z);
	}

	Biome::MobList getMobsAt(const MobCategory& mobCategory, int x, int y, int z) {
		return source->getMobsAt(mobCategory, x, y, z);
	}

    void postProcess(ChunkSource* parent, int x, int z) {
		LevelChunk* chunk = fits(x, z) ? peek(x, z) : NULL;
        if (chunk && !chunk->terrainPopulated) {
            chunk->terrainPopulated = true;
			source->postProcess(parent, x, z);
			chunk->clearUpdateMap();
			if (streaming()) chunk->unsaved = true;
        }
    }

    bool tick() {
		if (streaming()) stream();
		// light settles over time: look one chunk over each tick for memory to give back
		tidyAt = (tidyAt + 1) & (CHUNK_SLOTS * CHUNK_SLOTS - 1);
		if (chunks[tidyAt]) chunks[tidyAt]->compact();
        if (storage != NULL) storage->tick();
        return source->tick();
    }

    bool shouldSave() { return true; }

    std::string gatherStats() { return "ChunkCache"; }

	void saveAll(bool onlyUnsaved) {
		if (storage == NULL) return;
		std::vector<LevelChunk*> list;
		for (int i = 0; i < CHUNK_SLOTS * CHUNK_SLOTS; ++i)
			if (chunks[i] && chunks[i] != emptyChunk && (!onlyUnsaved || chunks[i]->shouldSave(false) || !chunks[i]->onDisk))
				list.push_back(chunks[i]);
		storage->saveAll(level, list);
	}
private:
	static int slotOf(int x, int z) { return (x & (CHUNK_SLOTS - 1)) + (z & (CHUNK_SLOTS - 1)) * CHUNK_SLOTS; }

	/// Loads or makes a chunk, whole, now
	LevelChunk* fetch(int x, int z) {
		if (remote) return emptyChunk;
		clearSlot(x, z);
		LevelChunk* c = storage ? storage->load(level, x, z) : NULL;
		const bool fromDisk = c != NULL;
		if (c == NULL) c = source->getChunk(x, z);
		install(c, fromDisk);
		for (int i = 0; i < 4; ++i) grow(x - (i & 1), z - (i >> 1));
		return last = c;
	}

	void clearSlot(int x, int z) {
		LevelChunk*& slot = chunks[slotOf(x, z)];
		if (slot == NULL) return;
		if (last == slot) last = NULL;
		if (storage) storage->evict(level, slot);
		slot->unload();
		delete slot;
		slot = NULL;
	}

	void install(LevelChunk* c, bool fromDisk) {
		const int x = c->x, z = c->z;
		chunks[slotOf(x, z)] = c;
		c->lastSaveTime = level->getTime();
		if (!fromDisk) {
			c->recalcHeightmap(); // the light spreads into chunks around it, so not before it is in place
			c->lightLava();
		} else if (!c->terrainPopulated) c->recalcHeightmap();
		c->compact();
		c->load();
		if (fromDisk && storage && streaming()) storage->loadEntities(level, c);
		// it may already be in view as nothing
		if (streaming()) level->setTilesDirty(x * 16 - 1, 0, z * 16 - 1, x * 16 + 16, LEVEL_HEIGHT - 1, z * 16 + 16);
	}

	/// Trees and ore, which need the chunks to the south and east. True if it did any.
	bool grow(int px, int pz) {
		LevelChunk* p = fits(px, pz) ? peek(px, pz) : NULL;
		if (!p || p->terrainPopulated || !hasChunk(px + 1, pz) || !hasChunk(px, pz + 1) || !hasChunk(px + 1, pz + 1)) return false;
		postProcess(this, px, pz);
		return true;
	}

	/**
	 * Land ahead of the player, made a piece at a time (after C2ME, but the console has one
	 * core: the pieces go one after another in different ticks rather than side by side).
	 *   SHAPE   save what holds the slot, then load the chunk, or make its biomes and heights
	 *   SURFACE grass, sand and bedrock; put it in the world and light it
	 *   GROW    trees and ore of the four chunks it completes, one each tick
	 * A chunk next to the player can't wait and is made whole.
	 */
	void stream() {
		if (level->players.empty() || remote) return;
		Player* p = level->players[0];
		const int xc = Mth::floor(p->x / 16), zc = Mth::floor(p->z / 16);
		loadAround(xc, zc, 2);
		if (wait > 0) { --wait; return; }

		const float t = getTimeS();
		if (making) {
			LevelChunk* c = making;
			making = NULL;
			if (peek(c->x, c->z) || Mth::abs(c->x - xc) > STREAM_RADIUS || Mth::abs(c->z - zc) > STREAM_RADIUS) delete c; // overtaken
			else {
				clearSlot(c->x, c->z);
				install(source->finishChunk(c), false);
				growAll(c->x, c->z);
			}
			spent(t);
			return;
		}
		while (!toGrow.empty()) {
			const std::pair<int, int> g = toGrow.back();
			toGrow.pop_back();
			if (grow(g.first, g.second)) { spent(t); return; }
		}

		int best = 1 << 30, bx = 0, bz = 0;
		for (int x = xc - STREAM_RADIUS; x <= xc + STREAM_RADIUS; ++x)
			for (int z = zc - STREAM_RADIUS; z <= zc + STREAM_RADIUS; ++z) {
				const int d = (x - xc) * (x - xc) + (z - zc) * (z - zc);
				if (d < best && fits(x, z) && !peek(x, z)) { best = d; bx = x; bz = z; }
			}
		if (best == 1 << 30) return;
		clearSlot(bx, bz);
		LevelChunk* c = storage ? storage->load(level, bx, bz) : NULL;
		if (c) { install(c, true); growAll(bx, bz); }
		else making = source->beginChunk(bx, bz);
		++stats().n;
		spent(t);
	}

	void growAll(int x, int z) { for (int i = 3; i >= 0; --i) toGrow.push_back(std::make_pair(x - (i & 1), z - (i >> 1))); }

	/// A slow piece earns a rest, so that streaming never takes more than about a quarter of the time
	void spent(float since) {
		const float s = getTimeS() - since;
		stats().add(s);
		wait = Mth::Min((int)(s * 1000) * 3 / 50, 10);
	}

    LevelChunk* emptyChunk;
    ChunkSource* source;
    ChunkStorage* storage;
    LevelChunk* chunks[CHUNK_SLOTS * CHUNK_SLOTS];
    Level* level;
    LevelChunk* last;
	int wait;
	LevelChunk* making; // shaped, not in the world yet
	std::vector<std::pair<int, int> > toGrow;
	int tidyAt;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_CHUNK__ChunkCache_H__*/
