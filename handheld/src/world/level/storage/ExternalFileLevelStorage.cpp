#if !defined(DEMO_MODE) && !defined(APPLE_DEMO_PROMOTION)

#ifdef NXDK
#define SYNC(f) xbox_sync(f)
#else
#define SYNC(f) fflush(f)
#endif
#include "LevelData.h"
#include "RegionFile.h"
#include "ExternalFileLevelStorage.h"
#include "FolderMethods.h"
#include "../chunk/LevelChunk.h"
#include "../Level.h"
#include "../LevelConstants.h"
#include "../tile/TreeTile.h"
#include "../../entity/EntityFactory.h"
#include "../../../nbt/NbtIo.h"
#include "../../../nbt/ListTag.h"
#include "../chunk/ChunkSource.h"
#include "../../../util/Mth.h"
#include <cstring>
#include "../../../util/RakDataIO.h"
#include "../../../raknet/GetTime.h"
#include "../tile/entity/TileEntity.h"

static const int ChunkVersion_Light = 1;
static const int ChunkVersion_Entity = 2;

const char* const fnLevelDatOld = "level.dat_old";
const char* const fnLevelDatNew = "level.dat_new";
const char* const fnLevelDat    = "level.dat";
const char* const fnPlayerDat   = "player.dat";

//
// Helpers for converting old levels to newer
//
class LevelConverters
{
public:
	// Replacing old Cloth (id based) with new Cloth (data based)
	static bool v1_ClothIdToClothData(LevelChunk* c, unsigned char* blocks) {
		bool changed = false;
		unsigned char newTile = Tile::cloth->id;

		for (int i = 0; i < 16*16*128; ++i) {
			unsigned char oldTile = blocks[i];
			//Tile::cloth_00 to Tile::cloth_61
			if (oldTile >= 101 && oldTile <= 115) {
				int color = 0xf - (oldTile - 101);
				blocks[i] = newTile;
				c->data.set(i, color);
				changed = true;
			}
		}
		return changed;
	}

	// Replacing unavailable blocks with "Update!" blocks
	static bool ReplaceUnavailableBlocks(unsigned char* blocks) {
		//int st = getTimeMs();
		
		bool changed = false;

		for (int i = 0; i < 16*16*128; ++i) {
			unsigned char oldTile = blocks[i];
			unsigned char newTile = Tile::transformToValidBlockId(oldTile);
			if (oldTile != newTile) {
				blocks[i] = newTile;
				changed = true;
			}
		}

		//int et = getTimeMs();
		//LOGI("time: %d\n", et - st);
		return changed;
	}

	//static bool ConvertPlayerDatToLevelDat() {
	//	return false;
	//}
};


ExternalFileLevelStorage::ExternalFileLevelStorage(const std::string& levelId, const std::string& fullPath)
:	levelId(levelId),
	levelPath(fullPath),
	dimensionPath(fullPath),
	dimensionIsNew(false),
	noBlocks(false),
	loadedLevelData(NULL),
	extras(NULL),
	tickCount(0),
	lastSavedEntitiesTick(-999999),
	level(NULL),
	loadedStorageVersion(SharedConstants::StorageVersion)
{
	memset(regions, 0, sizeof(regions));
	createFolderIfNotExists(levelPath.c_str());

	std::string datFileName   = levelPath + "/" + fnLevelDat;
	std::string levelFileName = levelPath + "/" + fnPlayerDat;
	loadedLevelData = new LevelData();
	if (readLevelData(levelPath, *loadedLevelData))
	{
		loadedStorageVersion = loadedLevelData->getStorageVersion();
		readPlayerData(levelFileName, *loadedLevelData);
	} else {
		delete loadedLevelData;
		loadedLevelData = NULL;
	}
}

ChunkStorage* ExternalFileLevelStorage::createChunkStorage(Dimension* dimension)
{
	closeRegions();
	dimensionPath = levelPath;
	dimensionIsNew = false;
	if (dimension->id == Dimension::NETHER || dimension->id == Dimension::END) {
		dimensionPath += dimension->id == Dimension::NETHER ? "/DIM-1" : "/DIM1";
		createFolderIfNotExists(dimensionPath.c_str());
		dimensionIsNew = !exists((dimensionPath + "/chunks.dat").c_str());
	}
	noBlocks = !exists((dimensionPath + "/chunks.dat").c_str());
	if (noBlocks && loadedLevelData && !dimensionIsNew) LOGI("This world has no blocks on the disk: they are made again\n");
	return this;
}

ExternalFileLevelStorage::~ExternalFileLevelStorage()
{
	closeRegions();
	delete loadedLevelData;
}

void ExternalFileLevelStorage::saveLevelData(LevelData& levelData, std::vector<Player*>* players) {
	ExternalFileLevelStorage::saveLevelData(levelPath, levelData, players);
}

void ExternalFileLevelStorage::saveLevelData( const std::string& levelPath, LevelData& levelData, std::vector<Player*>* players )
{
	std::string directory = levelPath + "/";
    std::string tmpFile = directory + fnLevelDatNew;
    std::string datFile = directory + fnLevelDat;
    std::string oldFile = directory + fnLevelDatOld;

	levelData.setStorageVersion(SharedConstants::StorageVersion);
	if (!writeLevelData(tmpFile, levelData, players))
        return;

    // Remove old backup
    removeFile(oldFile.c_str());

    // If it exists, move the previous save to backup (and possibly delete it)
    if (exists(datFile.c_str())) {
        if (rename(datFile.c_str(), oldFile.c_str())) {
            LOGE("Error@saveLevelData: Couldn't move savefile to level.dat_old\n");
            return;
        }
        removeFile(datFile.c_str());
    }
    // Move the new save to level.dat
    if (rename(tmpFile.c_str(), datFile.c_str())) {
        LOGE("Error@saveLevelData: Couldn't move new file to level.dat\n");
        return;
    }

    // Remove the temporary save, if the rename didn't do it
    removeFile(tmpFile.c_str());
}

LevelData* ExternalFileLevelStorage::prepareLevel(Level* _level)
{
	level = _level;
	return loadedLevelData;
}

bool ExternalFileLevelStorage::readLevelData(const std::string& directory, LevelData& levelData)
{
    // Try to load level.dat
    std::string datFilename = directory + "/" + fnLevelDat;
	FILE* file = fopen(datFilename.c_str(), "rb");

    // If that fails, try to load level.dat_old
    if (!file) {
        datFilename = directory + "/" + fnLevelDatOld;
        file = fopen(datFilename.c_str(), "rb");
    }

    if (!file)
        return false;

	int version = 0;
	int size = 0;
	unsigned char* data = NULL;

	do {
		if (fread(&version, sizeof(version), 1, file) != 1)
		{
			break;
		}
		if (fread(&size, sizeof(size), 1, file) != 1)
		{
			break;
		}

		int left = getRemainingFileSize(file);
		if (size > left || size <= 0)
			break;

		data = new unsigned char[size];
		if (fread(data, 1, size, file) != size)
		{
			break;
		}

		if (version == 1) {
			RakNet::BitStream bitStream(data, size, false);
			levelData.v1_read(bitStream, version);
		} else if (version >= 2) {
			//LOGI("---> Trying to load level with version %d\n", version);
			RakNet::BitStream bitStream(data, size, false);
			RakDataInput stream(bitStream);
			//LOGI("dat: %s\n", datFileName.c_str());
			CompoundTag* tag = NbtIo::read(&stream);
			if (tag) {
				levelData.getTagData(tag);
				tag->deleteChildren();
				delete tag;
			}
			//LOGI("<--- Finished reading level tag: %p\n", tag);
		}
	} while (false);

	fclose(file);
	delete [] data;

    return true;
}

bool ExternalFileLevelStorage::writeLevelData(const std::string& datFileName, LevelData& levelData, const std::vector<Player*>* players)
{
	LOGI("Writing down level seed as: %ld\n", levelData.getSeed());
	//return true;

	// Write level info
	FILE* file = fopen(datFileName.c_str(), "wb");
	if (!file)
        return false;

    //if (levelData.getStorageVersion() == 1) {
	RakNet::BitStream data;
	if (levelData.getStorageVersion() == 1)
		levelData.v1_write(data);
	else {
		RakDataOutput buf(data);
		//LOGI("---> Trying to write level with version %d\n", version);
		CompoundTag* tag = NULL;
		if (players && !players->empty())
			tag = levelData.createTag(*players);
		else
			tag = levelData.createTag();

		NbtIo::write(tag, &buf);
		tag->deleteChildren();
		delete tag;
		//LOGI("<--- Finished writing level data. Size: %d\n", fdout.bytesWritten);
	}

	int version = levelData.getStorageVersion(); // 1
	fwrite(&version, sizeof(version), 1, file);
	int size = data.GetNumberOfBytesUsed();
	fwrite(&size, sizeof(size), 1, file);

	fwrite(data.GetData(), 1, size, file);
	SYNC(file);
	fclose(file);

	return true;
}

bool ExternalFileLevelStorage::readPlayerData(const std::string& filename, LevelData& dest)
{
	FILE* fp = fopen(filename.c_str(), "rb");
	if (!fp)
		return false;

	do {
		int version;
		if (fread(&version, 4, 1, fp) != 1)
			break;

		int size;
		if (fread(&size, 4, 1, fp) != 1)
			break;

		if (version == 1) {
			if (fread(&dest.playerData, 1, sizeof(dest.playerData), fp) != size)
				break;

			// Fix coordinates
			Vec3& pos = dest.playerData.pos;
			if (pos.x < 0.5f) pos.x = 0.5f;
			if (pos.z < 0.5f) pos.z = 0.5f;
			if (pos.x > (LEVEL_WIDTH - 0.5f)) pos.x = LEVEL_WIDTH - 0.5f;
			if (pos.z > (LEVEL_DEPTH - 0.5f)) pos.z = LEVEL_DEPTH - 0.5f;
			if (pos.y < 0) pos.y = 64;

			dest.playerDataVersion = version;
		}
	} while (false);

	fclose(fp);
	return true;
}

void ExternalFileLevelStorage::tick()
{
	tickCount++;
	if ((tickCount % 50) == 0 && level)
	{
		// look for chunks that needs to be saved
		for (int z = 0; z < CHUNK_CACHE_WIDTH; z++)
		{
			for (int x = 0; x < CHUNK_CACHE_WIDTH; x++)
			{
				LevelChunk* chunk = level->getChunkSource()->peek(x, z);
				if (chunk && chunk->unsaved)
				{
					int pos = x + z * CHUNK_CACHE_WIDTH;
					UnsavedChunkList::iterator prev = unsavedChunkList.begin();
					for ( ; prev != unsavedChunkList.end(); ++prev)
					{
						if ((*prev).pos == pos)
						{
							// the chunk has been modified again, so update its time
							(*prev).addedToList = RakNet::GetTimeMS();
							break;
						}
					}
					if (prev == unsavedChunkList.end())
					{
						UnsavedLevelChunk unsaved;
						unsaved.pos = pos;
						unsaved.addedToList = RakNet::GetTimeMS();
						unsaved.chunk = chunk;
						unsavedChunkList.push_back(unsaved);
					}
					chunk->unsaved = false; // not actually saved, but in our working list at least
				}
			}
		}
	}
	if ((tickCount % 10) == 0 && level) savePendingUnsavedChunks(2);
	if ((tickCount % 200) == 0)
		for (int i = 0; i < REGIONS * REGIONS; ++i) if (regions[i]) regions[i]->commit();
	if (tickCount - lastSavedEntitiesTick > (60 * SharedConstants::TicksPerSecond)) {
		saveEntities(level, NULL);
		if (level) {
			level->saveLevelData();
			closeRegions(); // what is written so far is safe, even if the console is switched off
		}
	}
}

//
// Chunk records. The old ones are the raw layers; since worlds outgrew memory they are
// run-length coded and carry the biomes and what stood in the chunk:
//   "MCX1", flags, size of the tag, size of the layers, layers, tag
//
static const int LAYER_BYTES = CHUNK_BLOCK_COUNT * 5 / 2 + CHUNK_COLUMNS; // blocks, data, two lights, update map
static const int RECORD_BYTES = LAYER_BYTES + CHUNK_COLUMNS;
static const int RECORD_MAGIC = 0x3158434D, RECORD_POPULATED = 1, RECORD_SUMMED = 2, RECORD_TAG_AT = 8, RECORD_HEAD = 16;

/// Of the layers, in the upper 24 bits of the flags
static int sumOf(const unsigned char* p, int n) {
	unsigned a = 1, b = 0;
	for (int i = 0; i < n; ++i) { a += p[i]; b += a; }
	return (int)((b ^ (a << 7)) << 8);
}

/// PackBits: n < 128: n + 1 bytes follow; n > 128: the next byte 257 - n times
void packRuns(const unsigned char* src, int n, std::vector<unsigned char>& out) {
	int i = 0;
	while (i < n) {
		int run = 1;
		while (i + run < n && run < 128 && src[i + run] == src[i]) ++run;
		if (run >= 3) { out.push_back((unsigned char)(257 - run)); out.push_back(src[i]); i += run; continue; }
		const int from = i;
		while (i < n && i - from < 128 && !(i + 2 < n && src[i] == src[i + 1] && src[i] == src[i + 2])) ++i;
		out.push_back((unsigned char)(i - from - 1));
		out.insert(out.end(), src + from, src + i);
	}
}

bool unpackRuns(const unsigned char* src, int n, unsigned char* out, int size) {
	int at = 0, i = 0;
	while (i < n && at < size) {
		const int c = src[i++];
		if (c < 128) {
			if (i + c + 1 > n || at + c + 1 > size) return false;
			memcpy(out + at, src + i, c + 1);
			i += c + 1; at += c + 1;
		} else {
			const int run = 257 - c;
			if (i >= n || at + run > size) return false;
			memset(out + at, src[i++], run);
			at += run;
		}
	}
	return at == size;
}

RegionFile* ExternalFileLevelStorage::regionFor(int x, int z) {
	const int rx = x >> 5, rz = z >> 5;
	if (rx < 0 || rz < 0 || rx >= REGIONS || rz >= REGIONS) return NULL;
	RegionFile*& r = regions[rx + rz * REGIONS];
	if (!r) {
		r = new RegionFile(dimensionPath, rx, rz);
		if (!r->open()) { delete r; r = NULL; }
	}
	return r;
}

/// All of them, or so many that what was built when the world was made is gone with them
bool ExternalFileLevelStorage::blocksLost() {
	int n = 0;
	for (int i = 0; i < REGIONS * REGIONS; ++i) if (regions[i]) n += regions[i]->lost;
	return noBlocks || n >= CHUNK_SLOTS * CHUNK_SLOTS / 2;
}

void ExternalFileLevelStorage::closeRegions() {
	for (int i = 0; i < REGIONS * REGIONS; ++i) { delete regions[i]; regions[i] = NULL; }
}

void ExternalFileLevelStorage::write(LevelChunk* c, CompoundTag* tag)
{
	RegionFile* file = regionFor(c->x, c->z);
	if (!file) return;
	RakNet::BitStream tagBytes;
	if (tag) { RakDataOutput dos(tagBytes); NbtIo::write(tag, &dos); }

	static std::vector<unsigned char> packed;
	packed.clear();
	static unsigned char flat[CHUNK_BLOCK_COUNT];
	c->getBlockSections().copyOut(flat); packRuns(flat, CHUNK_BLOCK_COUNT, packed);
	c->data.copyOut(flat);               packRuns(flat, CHUNK_BLOCK_COUNT / 2, packed);
	c->skyLight.copyOut(flat);           packRuns(flat, CHUNK_BLOCK_COUNT / 2, packed);
	c->blockLight.copyOut(flat);         packRuns(flat, CHUNK_BLOCK_COUNT / 2, packed);
	packRuns(c->updateMap, CHUNK_COLUMNS, packed);
	packRuns(c->biomes, CHUNK_COLUMNS, packed);

	int head[4] = { RECORD_MAGIC, c->terrainPopulated ? RECORD_POPULATED : 0, tag ? (int)tagBytes.GetNumberOfBytesUsed() : 0, (int)packed.size() };
	head[1] |= RECORD_SUMMED | sumOf(&packed[0], packed.size());
	RakNet::BitStream out;
	out.Write((const char*)head, sizeof(head));
	out.Write((const char*)&packed[0], packed.size());
	if (tag) out.Write((const char*)tagBytes.GetData(), tagBytes.GetNumberOfBytesUsed());
	if (file->writeChunk(c->x, c->z, out)) c->onDisk = true;
}

void ExternalFileLevelStorage::save(Level* level, LevelChunk* levelChunk) { write(levelChunk, NULL); }

static CompoundTag* tagOf(ListTag* entities, ListTag* tileEntities) {
	CompoundTag* tag = new CompoundTag();
	tag->put("Entities", entities);
	tag->put("TileEntities", tileEntities);
	return tag;
}

void ExternalFileLevelStorage::evict(Level* level, LevelChunk* c)
{
	bool dirty = c->unsaved || !c->onDisk;
	for (UnsavedChunkList::iterator it = unsavedChunkList.begin(); it != unsavedChunkList.end(); )
		if (it->chunk == c) { it = unsavedChunkList.erase(it); dirty = true; } else ++it;

	ListTag *mobs = new ListTag(), *tiles = new ListTag();
	for (unsigned i = 0; i < level->entities.size(); ++i) {
		Entity* e = level->entities[i];
		if (e->removed || e->isPlayer() || Mth::floor(e->x / 16) != c->x || Mth::floor(e->z / 16) != c->z) continue;
		CompoundTag* t = new CompoundTag();
		if (e->save(t)) mobs->add(t); else delete t;
		e->inChunk = false;
		level->removeEntity(e);
	}
	TileEntityList kept;
	for (unsigned i = 0; i < level->tileEntities.size(); ++i) {
		TileEntity* e = level->tileEntities[i];
		if (e->x >> 4 != c->x || e->z >> 4 != c->z) { kept.push_back(e); continue; }
		CompoundTag* t = new CompoundTag();
		if (!e->isRemoved() && e->shouldSave() && e->save(t)) tiles->add(t); else delete t;
		delete e;
	}
	level->tileEntities.swap(kept);

	CompoundTag* tag = tagOf(mobs, tiles);
	const bool any = mobs->size() > 0 || tiles->size() > 0;
	if (dirty || any) write(c, any ? tag : NULL);
	tag->deleteChildren();
	delete tag;
}

LevelChunk* ExternalFileLevelStorage::load(Level* level, int x, int z)
{
	RegionFile* file = regionFor(x, z);
	RakNet::BitStream* stream = NULL;
	if (!file || !file->readChunk(x, z, &stream)) return NULL;
	unsigned char* bytes = stream->GetData();
	const int size = stream->GetNumberOfBytesUsed();

	unsigned char* raw = NULL;
	bool populated = true;
	int head[4] = { 0, 0, 0, 0 };
	if (size >= RECORD_HEAD) memcpy(head, bytes, sizeof(head));
	const bool packed = size != LAYER_BYTES && head[0] == RECORD_MAGIC;
	if (packed) {
		raw = new unsigned char[RECORD_BYTES];
		if (head[2] < 0 || head[3] <= 0 || head[3] > size || head[2] > size || RECORD_HEAD + head[3] + head[2] > size ||
			((head[1] & RECORD_SUMMED) && sumOf(bytes + RECORD_HEAD, head[3]) != (int)(head[1] & 0xffffff00)) || !unpackRuns(bytes + RECORD_HEAD, head[3], raw, RECORD_BYTES)) {
			LOGE("chunk %d, %d is damaged, making it again\n", x, z);
			delete[] raw; delete[] bytes; delete stream;
			return NULL;
		}
		populated = (head[1] & RECORD_POPULATED) != 0;
	} else if (size < (loadedStorageVersion >= ChunkVersion_Light ? LAYER_BYTES : CHUNK_BLOCK_COUNT * 3 / 2 + CHUNK_COLUMNS)) {
		LOGE("chunk %d, %d is unreadable, making it again\n", x, z);
		delete[] bytes; delete stream;
		return NULL;
	}

	const unsigned char* p = packed ? raw : bytes;
	unsigned char* blockIds = new unsigned char[CHUNK_BLOCK_COUNT];
	memcpy(blockIds, p, CHUNK_BLOCK_COUNT); p += CHUNK_BLOCK_COUNT;
	LevelChunk* levelChunk = new LevelChunk(level, blockIds, x, z);
	levelChunk->data.copyIn(p); p += CHUNK_BLOCK_COUNT / 2;
	if (loadedStorageVersion >= ChunkVersion_Light) {
		levelChunk->skyLight.copyIn(p); p += CHUNK_BLOCK_COUNT / 2;
		levelChunk->blockLight.copyIn(p); p += CHUNK_BLOCK_COUNT / 2;
	}
	memcpy(levelChunk->updateMap, p, CHUNK_COLUMNS); p += CHUNK_COLUMNS;
	if (packed) memcpy(levelChunk->biomes, p, CHUNK_COLUMNS);

	if (packed && head[2] > 0) {
		RakNet::BitStream s(bytes + RECORD_HEAD + head[3], head[2], false);
		RakDataInput dis(s);
		extras = NbtIo::read(&dis);
		// they live in the level now; found here again they would be doubled
		const int none = 0;
		file->patch(x, z, RECORD_TAG_AT, &none, sizeof(none));
	}
	delete[] raw;
	delete[] bytes;
	delete stream;

	bool changed = false;
	if (loadedStorageVersion == 1) changed |= LevelConverters::v1_ClothIdToClothData(levelChunk, blockIds);
	changed |= LevelConverters::ReplaceUnavailableBlocks(blockIds);
	levelChunk->seal();

	levelChunk->recalcHeightmapOnly(); // the light is in the save
	levelChunk->unsaved = changed;
	levelChunk->terrainPopulated = populated;
	levelChunk->createdFromSave = true;
	levelChunk->onDisk = true;
	return levelChunk;
}

void ExternalFileLevelStorage::saveEntities( Level* level, LevelChunk* levelChunk )
{
	lastSavedEntitiesTick = tickCount;
	int count = 0;
	float st = getTimeS();

	// Version 1: Save ALL Entities for all chunks in one structure
	EntityList& entities = level->entities;

	ListTag* entityTags = new ListTag();
	for (unsigned int i = 0; i < entities.size(); ++i) {
		Entity* e = entities[i];

		CompoundTag* tag = new CompoundTag();
		if (e->save(tag)) {
			count++;
			entityTags->add(tag);
		} else
			delete tag;
	}

	// Version 1: Save ALL TileEntities for all chunks in one structure
	TileEntityList& tileEntities = level->tileEntities;
	//TileEntityList keep, dontKeep;
	//partitionTileEntities

	ListTag* tileEntityTags = new ListTag();
	for (unsigned int i = 0; i < tileEntities.size(); ++i) {
		TileEntity* e = tileEntities[i];
		if (!e->shouldSave()) continue;

		CompoundTag* tag = new CompoundTag();
		if (e->save(tag)) {
			count++;
			tileEntityTags->add(tag);
		} else
			delete tag;
	}

	CompoundTag base;
	base.put("Entities", entityTags);
	base.put("TileEntities", tileEntityTags);

	RakNet::BitStream stream;
	RakDataOutput dos(stream);
	NbtIo::write(&base, &dos);
	int numBytes = stream.GetNumberOfBytesUsed();

	const std::string whole = dimensionPath + "/entities.dat", fresh = dimensionPath + "/entities.new";
	FILE* fp = fopen(fresh.c_str(), "wb");
	if (fp) {
		int version = 1;
		fwrite("ENT\0", 1, 4, fp);
		fwrite(&version, sizeof(int), 1, fp);
		fwrite(&numBytes, sizeof(int), 1, fp);
		const bool good = (int)fwrite(stream.GetData(), 1, numBytes, fp) == numBytes;
		SYNC(fp);
		fclose(fp);
		// the old one goes only when the new one is whole
		if (good) { removeFile(whole.c_str()); rename(fresh.c_str(), whole.c_str()); }
	}

	base.deleteChildren();

	float tt = getTimeS() - st;
	LOGI("Time to save %d entities: %f s. Size: %d bytes\n", count, tt, numBytes);
}

void ExternalFileLevelStorage::addTo(Level* level, CompoundTag* tag) {
	const bool gone = blocksLost();
	if (tag->contains("Entities", Tag::TAG_List)) {
		ListTag* list = tag->getList("Entities");
		for (int i = 0; i < list->size(); ++i) {
			Tag* t = list->get(i);
			if (!t || t->getId() != Tag::TAG_Compound) continue;
			if (Entity* e = EntityFactory::loadEntity((CompoundTag*)t, level)) level->addEntity(e);
		}
	}
	if (tag->contains("TileEntities", Tag::TAG_List)) {
		ListTag* list = tag->getList("TileEntities");
		for (int i = 0; i < list->size(); ++i) {
			Tag* t = list->get(i);
			if (!t || t->getId() != Tag::TAG_Compound) continue;
			TileEntity* e = TileEntity::loadStatic((CompoundTag*)t);
			if (!e) continue;
			LevelChunk* chunk = level->getChunkSource()->peek(e->x >> 4, e->z >> 4);
			if (gone && chunk && (e->type == TileEntityType::Chest || e->type == TileEntityType::Furnace)) {
				// its block is gone but what was in it isn't: put it back
				const int want = e->type == TileEntityType::Chest ? Tile::chest->id : Tile::furnace->id, is = level->getTile(e->x, e->y, e->z);
				if (is != want && !chunk->hasTileEntityAt(e->x & 15, e->y, e->z & 15)) { level->setTileNoUpdate(e->x, e->y, e->z, want); chunk->removeTileEntity(e->x & 15, e->y, e->z & 15); }
			}
			if (chunk && !chunk->hasTileEntityAt(e->x & 15, e->y, e->z & 15)) chunk->addTileEntity(e);
			else delete e;
		}
	}
}

void ExternalFileLevelStorage::loadEntities(Level* level, LevelChunk* chunk) {
	if (chunk) {
		if (!extras) return;
		CompoundTag* tag = extras;
		extras = NULL;
		addTo(level, tag);
		// chests are only in memory now: write them out again soon
		if (tag->contains("TileEntities", Tag::TAG_List) && tag->getList("TileEntities")->size() > 0)
			lastSavedEntitiesTick = Mth::Min(lastSavedEntitiesTick, tickCount - 55 * SharedConstants::TicksPerSecond);
		tag->deleteChildren();
		delete tag;
		return;
	}
	lastSavedEntitiesTick = tickCount;
	FILE* fp = fopen((dimensionPath + "/entities.dat").c_str(), "rb");
	if (!fp) fp = fopen((dimensionPath + "/entities.new").c_str(), "rb");
	if (!fp) return;
	char header[4];
	int version = 0, numBytes = 0;
	fread(header, 1, 4, fp);
	fread(&version, sizeof(int), 1, fp);
	fread(&numBytes, sizeof(int), 1, fp);
	if (numBytes <= getRemainingFileSize(fp) && numBytes > 0) {
		unsigned char* buf = new unsigned char[numBytes];
		fread(buf, 1, numBytes, fp);
		RakNet::BitStream stream(buf, numBytes, false);
		RakDataInput dis(stream);
		if (CompoundTag* tag = NbtIo::read(&dis)) {
			addTo(level, tag);
			tag->deleteChildren();
			delete tag;
		}
		delete[] buf;
	}
	fclose(fp);
}

void ExternalFileLevelStorage::saveGame(Level* level) {
	saveEntities(level, NULL);
}

int ExternalFileLevelStorage::savePendingUnsavedChunks( int maxCount ) {
    if (maxCount < 0)
        maxCount = unsavedChunkList.size();

    int count = 0;
    while (++count <= maxCount && !unsavedChunkList.empty()) {

        UnsavedChunkList::iterator it = unsavedChunkList.begin();
        UnsavedChunkList::iterator remove = unsavedChunkList.begin();
        UnsavedLevelChunk* oldest = &(*it);

        for ( ; it != unsavedChunkList.end(); ++it) {
            if ((*it).addedToList < oldest->addedToList) {
                oldest = &(*it);
                remove = it;
            }
        }
        LevelChunk* chunk = oldest->chunk;
        unsavedChunkList.erase(remove);

        save(level, chunk);
    }
    return count;
}

void ExternalFileLevelStorage::saveAll( Level* level, std::vector<LevelChunk*>& levelChunks ) {
    ChunkStorage::saveAll(level, levelChunks);
	int numChunks = savePendingUnsavedChunks(-1);
    LOGI("Saving %d additional chunks.\n", numChunks);
	closeRegions();
}

#endif /*DEMO_MODE*/
