#include "LevelChunk.h"
#include <vector>
#include "../LightLayer.h"
#include "../tile/Tile.h"
#include "../Level.h"
#include "../dimension/Dimension.h"
#include "../../phys/AABB.h"
#include "../../entity/Entity.h"
#include "../TilePos.h"
#include "../tile/entity/TileEntity.h"
#include "../tile/EntityTile.h"
#include "../LevelConstants.h"

/*static*/
bool LevelChunk::touchedSky = false;

LevelChunk::LevelChunk( Level* level, int x, int z )
:	level(level),
	x(x),
	z(z),
	xt(x * CHUNK_WIDTH),
	zt(z * CHUNK_DEPTH),
	raw(NULL),
	blocksLength(ChunkBlockCount)
{
	init();
}

LevelChunk::LevelChunk( Level* level, unsigned char* blocks, int x, int z )
:	level(level),
	x(x),
	z(z),
	xt(x * CHUNK_WIDTH),
	zt(z * CHUNK_DEPTH),
	raw(blocks),
	blocksLength(ChunkBlockCount)
{
	init();
}

LevelChunk::~LevelChunk()
{
	delete[] raw;
}

void LevelChunk::init()
{
	terrainPopulated = false;
	onDisk = false;
	loaded = false;
	memset(biomes, 255, sizeof(biomes));
	dontSave = false;
	unsaved = false;
	lastSaveHadEntities = false;
	createdFromSave = false;
	lastSaveTime = 0;
	memset(heightmap, 0, 256);
	memset(updateMap, 0, 256);
}

/*public*/
bool LevelChunk::quiet = false;

bool LevelChunk::setTileAndData(int x, int y, int z, int tile_, int data_) {

    int tile = tile_ & 0xff;

    int oldHeight = heightmap[z << 4 | x];

    int old = blocks.get(x << 11 | z << 7 | y);
    if (old == tile && data.get(x, y, z) == data_) return false;
    int xOffs = xt + x;
    int zOffs = zt + z;
    blocks.set(x << 11 | z << 7 | y, (unsigned char) tile);
    if (old != 0) {
		if (!level->isClientSide) {
			if (!quiet || Tile::isEntityTile[old]) Tile::tiles[old]->onRemove(level, xOffs, y, zOffs);
		} else if (old != tile && Tile::isEntityTile[old]) {
			level->removeTileEntity(xOffs, y, zOffs);
		}
    }
    data.set(x, y, z, data_);

	// Ore for stone, dirt for grass: the light can't tell the difference
	const bool litAnew = Tile::lightBlock[old] != Tile::lightBlock[tile] || Tile::lightEmission[old] != Tile::lightEmission[tile];

    if (litAnew && !level->dimension->hasCeiling) {
        if (Tile::lightBlock[tile] != 0) {
            if (y >= oldHeight) {
                recalcHeight(x, y + 1, z);
            }
        } else { 
            if (y == oldHeight - 1) {
                recalcHeight(x, y, z);
            }
        }
        level->updateLight(LightLayer::Sky, xOffs, y, zOffs, xOffs, y, zOffs);
    }

    if (litAnew) {
    level->updateLight(LightLayer::Block, xOffs, y, zOffs, xOffs, y, zOffs);
    }

    if (!level->isClientSide && tile != 0 && (!quiet || Tile::isEntityTile[tile])) {
        Tile::tiles[tile]->onPlace(level, xOffs, y, zOffs);
    }

    this->unsaved = true;
	this->updateMap[x | (z << 4)] |= (1 << (y >> UpdateMapBitShift));
    return true;
}


/*public*/
bool LevelChunk::setTile(int x, int y, int z, int tile_) {

    int tile = tile_ & 0xff;
    int oldHeight = heightmap[z << 4 | x] & 0xff;

    int old = blocks.get(x << 11 | z << 7 | y);
    if (old == tile_) return false;
    int xOffs = xt + x;
    int zOffs = zt + z;
    blocks.set(x << 11 | z << 7 | y, (unsigned char) (tile & 0xff));
    if (old != 0) {
        Tile::tiles[old]->onRemove(level, xOffs, y, zOffs);
    }
    data.set(x, y, z, 0);

    if (Tile::lightBlock[old] != Tile::lightBlock[tile] || Tile::lightEmission[old] != Tile::lightEmission[tile]) {
    if (Tile::lightBlock[tile & 0xff] != 0) {
        if (y >= oldHeight) {
            recalcHeight(x, y + 1, z);
        }
    } else {
        if (y == oldHeight - 1) {
            recalcHeight(x, y, z);
        }
    }

    level->updateLight(LightLayer::Sky, xOffs, y, zOffs, xOffs, y, zOffs);
    level->updateLight(LightLayer::Block, xOffs, y, zOffs, xOffs, y, zOffs);
    }

    if (tile_ != 0) {
        if (!level->isClientSide) Tile::tiles[tile_]->onPlace(level, xOffs, y, zOffs);
    }

    this->unsaved = true;
	this->updateMap[x | (z << 4)] |= (1 << (y >> UpdateMapBitShift));
    return true;
}

void LevelChunk::setTileRaw(int x, int y, int z, int tile) {
	blocks.set(x << 11 | z << 7 | y, tile);
}

/*public*/
int LevelChunk::getData(int x, int y, int z) {
    return data.get(x, y, z);
}

/*public*/
void LevelChunk::recalcHeightmapOnly() {
    int min = Level::DEPTH - 1;
    for (int x = 0; x < 16; x++)
        for (int z = 0; z < 16; z++) {
            int y = Level::DEPTH - 1;
            int p = x << 11 | z << 7;
            while (y > 0 && Tile::lightBlock[blocks.get(p + y - 1)] == 0)
                y--;
            heightmap[z << 4 | x] = (char) y;
            if (y < min) min = y;
        }

    this->minHeight = min;
    //this->unsaved = true;
}

/*public?*/
void LevelChunk::recalcHeightmap() {
    int min = Level::DEPTH - 1;
    for (int x = 0; x < 16; x++)
        for (int z = 0; z < 16; z++) {
            int y = Level::DEPTH - 1;
            int p = x << 11 | z << 7;
            while (y > 0 && Tile::lightBlock[blocks.get(p + y - 1)] == 0)
                y--;
            heightmap[z << 4 | x] = (char) y;
            if (y < min) min = y;

            if (!level->dimension->hasCeiling) { 
                int br = Level::MAX_BRIGHTNESS;
                int yy = Level::DEPTH - 1;
                do {
                    int block = Tile::lightBlock[blocks.get(p + yy)];
                    if (yy < y && block == 0) block = 1; // under the first leaf it fades like everywhere else
                    br -= block;
                    if (br > 0 && br > skyLight.get(p + yy)) skyLight.set(p + yy, br);
                    yy--;
                } while (yy > 0 && br > 0);

            }
        }

    this->minHeight = min;
    if (!level->dimension->hasCeiling && level->inMemory(this->x, this->z) == this) floodSky();

    //this->unsaved = true;
}

/**
 * Daylight for a chunk that has just come into the world. New land only ever adds light, to
 * itself and to its neighbours, so one flood from everything that can still give some away
 * reaches the same end as thousands of small updates, at a fraction of the work.
 */
void LevelChunk::floodSky() {
	LevelChunk* around[3][3];
	for (int i = 0; i < 3; ++i) for (int k = 0; k < 3; ++k) around[i][k] = level->inMemory(x + i - 1, z + k - 1);
	// a cell is x << 13 | z << 7 | y, counted from the corner of the 3 x 3 chunks
	static std::vector<int> todo;
	todo.clear();
	#define HEIGHT_AT(X, Z) (around[(X) >> 4][(Z) >> 4] ? around[(X) >> 4][(Z) >> 4]->heightAt((X) & 15, (Z) & 15) : 0)

	for (int i = 16; i < 32; ++i) for (int k = 16; k < 32; ++k) {
		const int h = heightAt(i & 15, k & 15);
		const int n0 = HEIGHT_AT(i - 1, k), n1 = HEIGHT_AT(i + 1, k), n2 = HEIGHT_AT(i, k - 1), n3 = HEIGHT_AT(i, k + 1);
		const int top = Mth::Min(Mth::Max(Mth::Max(n0, n1), Mth::Max(n2, n3)), Level::DEPTH);
		const int at = i << 13 | k << 7, own = (i & 15) << 11 | (k & 15) << 7;
		for (int y = h; y < top; ++y) todo.push_back(at | y); // open sky beside something higher
		for (int y = h - 1; y > 0 && skyLight.get(own | y) > 1; --y) todo.push_back(at | y);
	}
	// what the neighbours have to give
	for (int s = 0; s < 4; ++s) for (int j = 16; j < 32; ++j) {
		const int i = s == 0 ? 15 : s == 1 ? 32 : j, k = s == 2 ? 15 : s == 3 ? 32 : j;
		const LevelChunk* n = around[i >> 4][k >> 4];
		if (!n) continue;
		const int h = heightAt(s == 0 ? 0 : s == 1 ? 15 : j & 15, s == 2 ? 0 : s == 3 ? 15 : j & 15), own = (i & 15) << 11 | (k & 15) << 7;
		for (int y = 1; y < h; ++y) if (n->skyLight.get(own | y) > 1) todo.push_back(i << 13 | k << 7 | y);
	}

	int box[3][3][6];
	for (int i = 0; i < 3; ++i) for (int k = 0; k < 3; ++k) { int* b = box[i][k]; b[0] = b[1] = b[2] = 1 << 20; b[3] = b[4] = b[5] = -1; }
	static const int STEP[6] = { -1, 1, -(1 << 7), 1 << 7, -(1 << 13), 1 << 13 };
	for (unsigned at = 0; at < todo.size(); ++at) {
		const int c = todo[at], i = c >> 13, k = c >> 7 & 63, y = c & 127;
		const int light = around[i >> 4][k >> 4]->skyLight.get((i & 15) << 11 | (k & 15) << 7 | y);
		if (light < 2) continue;
		for (int d = 0; d < 6; ++d) {
			if ((d == 0 && y == 0) || (d == 1 && y == 127)) continue;
			const int n = c + STEP[d], ni = n >> 13, nk = n >> 7 & 63, ny = n & 127;
			if (ni < 0 || ni > 47 || nk > 47) continue; // light does not get this far
			LevelChunk* q = around[ni >> 4][nk >> 4];
			if (!q) continue;
			const int pos = (ni & 15) << 11 | (nk & 15) << 7 | ny, have = q->skyLight.get(pos);
			if (have >= light - 1) continue;
			int block = Tile::lightBlock[q->blocks.get(pos)];
			if (block == 0) block = 1;
			const int now = light - block;
			if (now <= have) continue;
			q->skyLight.set(pos, now);
			if (now > 1) todo.push_back(n);
			int* b = box[ni >> 4][nk >> 4];
			if (ni < b[0]) b[0] = ni; if (ny < b[1]) b[1] = ny; if (nk < b[2]) b[2] = nk;
			if (ni > b[3]) b[3] = ni; if (ny > b[4]) b[4] = ny; if (nk > b[5]) b[5] = nk;
		}
	}
	#undef HEIGHT_AT
	const int ox = xt - 16, oz = zt - 16;
	for (int i = 0; i < 3; ++i) for (int k = 0; k < 3; ++k) {
		const int* b = box[i][k];
		if (b[4] >= 0 && !(i == 1 && k == 1)) level->setTilesDirty(ox + b[0], b[1], oz + b[2], ox + b[3], b[4], oz + b[5]);
	}
	if (todo.capacity() > 65536) std::vector<int>().swap(todo);
}

/// The lava that caves and the Nether are made with was never put down as a block, so nobody lit it
void LevelChunk::lightLava() {
	const int still = Tile::calmLava->id, top = 33; // the Nether's sea ends at 32, the one in deep caves at 10
	for (int i = 0; i < 16; ++i) for (int k = 0; k < 16; ++k) for (int y = 0; y < top; ++y) {
		if (tileAt(i, y, k) != still) continue;
		const bool open = !Tile::lightBlock[tileAt(i, y + 1, k)] || (i > 0 && !Tile::lightBlock[tileAt(i - 1, y, k)]) || (i < 15 && !Tile::lightBlock[tileAt(i + 1, y, k)])
			|| (k > 0 && !Tile::lightBlock[tileAt(i, y, k - 1)]) || (k < 15 && !Tile::lightBlock[tileAt(i, y, k + 1)]);
		if (open) level->updateLight(LightLayer::Block, xt + i, y, zt + k, xt + i, y, zt + k);
	}
}

/*private*/
void LevelChunk::recalcHeight(int x, int yStart, int z) {
    const int yOld = heightmap[z << 4 | x] & 0xff;
    int y = yOld;
    if (yStart > yOld) y = yStart;

    int p = x << 11 | z << 7;
    while (y > 0 && Tile::lightBlock[blocks.get(p + y - 1)] == 0)
        y--;
    if (y == yOld) return;

    level->lightColumnChanged(xt + x, zt + z, y, yOld);
    heightmap[z << 4 | x] = (char) y;

    if (y < minHeight) minHeight = y;
    else if (yOld == minHeight) {
        int min = Level::DEPTH - 1;
        for (int i = 0; i < CHUNK_COLUMNS; ++i) if ((heightmap[i] & 0xff) < min) min = heightmap[i] & 0xff;
        minHeight = min;
    }
    // these blocks now see the sky, or don't any more
    level->updateLight(LightLayer::Sky, xt + x, Mth::Min(y, yOld), zt + z, xt + x, Mth::Max(y, yOld) - 1, zt + z);
}

/*public*/
void LevelChunk::skyBrightnessChanged() {
//	int x0 = xt;
//    int y0 = this->minHeight - 16;
//    int z0 = zt;
//    int x1 = xt + 16;
//    int y1 = Level::DEPTH - 1;
//    int z1 = zt + 16;

    //level->setTilesDirty(x0, y0, z0, x1, y1, z1);
}

/*public*/
bool LevelChunk::shouldSave(bool force) {
    if (dontSave) return false;
	/*
    if (force) {
        if (lastSaveHadEntities && level->getTime() != lastSaveTime) return true;
    } else {
        if (lastSaveHadEntities && level->getTime() >= lastSaveTime + 20 * 30) return true;
    }
	*/

    return unsaved;
}

/*public*/
void LevelChunk::setBlocks(unsigned char* newBlocks, int sub) { //@byte[]
	LOGI("LevelChunk::setBlocks\n");
	for (int i = 0; i < 128 * 16 * 4; i++) {
        blocks.set(sub * 128 * 16 * 4 + i, newBlocks[i]);
    }

    for (int x = sub * 4; x < sub * 4 + 4; x++) {
        for (int z = 0; z < 16; z++) {
            recalcHeight(x, 0, z);
        }
    }

    level->updateLight(LightLayer::Sky, xt + sub * 4, 0, zt, xt + sub * 4 + 4, 128, zt + 16);
    level->updateLight(LightLayer::Block, xt + sub * 4, 0, zt, xt + sub * 4 + 4, 128, zt + 16);

    //for (int x = sub * 4; x < sub * 4 + 4; x++) {
    //    for (int z = 0; z < 16; z++) {
    //        //    }
    //}
    level->setTilesDirty(xt + sub * 4, 0, zt, xt + sub * 4 + 4, 128, zt);
}

/*public*/
Random LevelChunk::getRandom(long l) {
    return /*new*/ Random((level->getSeed() + x * x * 4987142 + x * 5947611 + z * z * 4392871l + z * 389711) ^ l);
}

void LevelChunk::clearUpdateMap()
{
	memset(updateMap, 0x0, 256);
	unsaved = false;
}

void LevelChunk::seal()
{
	if (!raw) return;
	blocks.copyIn(raw);
	delete[] raw;
	raw = NULL;
}

void LevelChunk::compact()
{
	data.compact();
	skyLight.compact();
	blockLight.compact();
}

bool LevelChunk::isAt( int x, int z )
{
	return x == this->x && z == this->z;
}

int LevelChunk::getHeightmap( int x, int z )
{
	return heightmap[z << 4 | x] & 0xff;
}

void LevelChunk::recalcBlockLights()
{

}

int LevelChunk::getTile( int x, int y, int z )
{
	return blocks.get(x << 11 | z << 7 | y);
}

void LevelChunk::setData( int x, int y, int z, int val )
{
	//this->unsaved = true;
	data.set(x, y, z, val);
}

int LevelChunk::getBrightness( const LightLayer& layer, int x, int y, int z )
{
	if (&layer == &LightLayer::Sky) return skyLight.get(x, y, z);
	else if (&layer == &LightLayer::Block) return blockLight.get(x, y, z);
	else return 0;
}

void LevelChunk::setBrightness( const LightLayer& layer, int x, int y, int z, int brightness )
{
	//this->unsaved = true;
	if (&layer == &LightLayer::Sky) skyLight.set(x, y, z, brightness);
	else if (&layer == &LightLayer::Block) blockLight.set(x, y, z, brightness);
	else return;
}

int LevelChunk::getRawBrightness( int x, int y, int z, int skyDampen )
{
	int light = skyLight.get(x, y, z);
	if (light > 0) LevelChunk::touchedSky = true;
	light -= skyDampen;
	int block = blockLight.get(x, y, z);
	if (block > light) light = block;

	return light;
}

void LevelChunk::addEntity( Entity* e )
{
	lastSaveHadEntities = true;

	int xc = Mth::floor(e->x / 16);
	int zc = Mth::floor(e->z / 16);
	if (xc != this->x || zc != this->z) {
		LOGE("ERR: WRONG LOCATION : %d, %d, %d, %d", xc, x, zc, z);
		//Thread.dumpStack();
	}
	int yc = Mth::floor(e->y / 16);
	if (yc < 0) yc = 0;
	if (yc >= EntityBlocksArraySize) yc = EntityBlocksArraySize - 1;
	e->inChunk = true;
	e->xChunk = x;
	e->yChunk = yc;
	e->zChunk = z;
	entityBlocks[yc].push_back(e);
}

void LevelChunk::removeEntity( Entity* e )
{
	removeEntity(e, e->yChunk);
}

void LevelChunk::removeEntity( Entity* e, int yc )
{
	if (yc < 0) yc = 0;
	if (yc >= EntityBlocksArraySize) yc = EntityBlocksArraySize - 1;

	EntityList::iterator newEnd = std::remove( entityBlocks[yc].begin(), entityBlocks[yc].end(), e);
	entityBlocks[yc].erase(newEnd, entityBlocks[yc].end());
}

bool LevelChunk::isSkyLit( int x, int y, int z )
{
	return y >= (heightmap[z << 4 | x] & 0xff);
}

void LevelChunk::load()
{
	loaded = true;
	/*        level->tileEntityList.addAll(tileEntities.values());
	for (int i = 0; i < entityBlocks.length; i++) {
	level->addEntities(entityBlocks[i]);
	}
	*/
}

void LevelChunk::unload()
{
	loaded = false;
	/*        level->tileEntityList.removeAll(tileEntities.values());
	for (int i = 0; i < entityBlocks.length; i++) {
	level->removeEntities(entityBlocks[i]);
	}
	*/
}

void LevelChunk::markUnsaved()
{
	this->unsaved = true;
}

void LevelChunk::getEntities( Entity* except, const AABB& bb, std::vector<Entity*>& es )
{
	int yc0 = Mth::floor((bb.y0 - 2) / 16);
	int yc1 = Mth::floor((bb.y1 + 2) / 16);
	if (yc0 < 0) yc0 = 0;
	if (yc1 >= EntityBlocksArraySize) yc1 = EntityBlocksArraySize - 1;
	for (int yc = yc0; yc <= yc1; yc++) {
		std::vector<Entity*>& entities = entityBlocks[yc];
		for (unsigned int i = 0; i < entities.size(); i++) {
			Entity* e = entities[i];
			if (e != except && e->bb.intersects(bb)){
				es.push_back(e);
			}
		}
	}
}

void LevelChunk::getEntitiesOfType( int entityType, const AABB& bb, EntityList& list )
{
	int yc0 = Mth::floor((bb.y0 - 2) / 16);
	int yc1 = Mth::floor((bb.y1 + 2) / 16);
	if (yc0 < 0) {
		yc0 = 0;
	} else if (yc0 >= EntityBlocksArraySize) {
		yc0 = EntityBlocksArraySize - 1;
	}
	if (yc1 >= EntityBlocksArraySize) {
		yc1 = EntityBlocksArraySize - 1;
	} else if (yc1 < 0) {
		yc1 = 0;
	}
	for (int yc = yc0; yc <= yc1; yc++) {
		std::vector<Entity*>& entities = entityBlocks[yc];
		for (unsigned int i = 0; i < entities.size(); i++) {
			Entity* e = entities[i];
			if (e->getEntityTypeId() == entityType && e->bb.intersects(bb))
				list.push_back(e);
			//if (baseClass.isAssignableFrom(e.getClass()) && e.bb.intersects(bb)) es.add(e);
		}
	}
}

void LevelChunk::getEntitiesOfClass( int type, const AABB& bb, EntityList& list )
{
	int yc0 = Mth::floor((bb.y0 - 2) / 16);
	int yc1 = Mth::floor((bb.y1 + 2) / 16);
	if (yc0 < 0) {
		yc0 = 0;
	} else if (yc0 >= EntityBlocksArraySize) {
		yc0 = EntityBlocksArraySize - 1;
	}
	if (yc1 >= EntityBlocksArraySize) {
		yc1 = EntityBlocksArraySize - 1;
	} else if (yc1 < 0) {
		yc1 = 0;
	}
	for (int yc = yc0; yc <= yc1; yc++) {
		std::vector<Entity*>& entities = entityBlocks[yc];
		for (unsigned int i = 0; i < entities.size(); i++) {
			Entity* e = entities[i];
			if (e->getCreatureBaseType() == type && e->bb.intersects(bb))
				list.push_back(e);
			//if (baseClass.isAssignableFrom(e.getClass()) && e.bb.intersects(bb)) es.add(e);
		}
	}
}

int LevelChunk::countEntities()
{
	int entityCount = 0;
	for (int yc = 0; yc < EntityBlocksArraySize; yc++) {
		entityCount += entityBlocks[yc].size();
	}
	return entityCount;
}

//@note: @todo @te Verify
TileEntity* LevelChunk::getTileEntity(int x, int y, int z) {
	TilePos pos(x, y, z);
	TEMap::iterator cit = tileEntities.find(pos);
	TileEntity* tileEntity = NULL;
	//bool ex = cit != tileEntities.end();
	//LOGI("Getting tile entity @ %d, %d, %d. Already existing? %d (%p)\n", x, y, z, ex, ex?cit->second:0);
	if (cit == tileEntities.end())
	{
		int t = getTile(x, y, z);
		if (t <= 0 || !Tile::isEntityTile[t])
			return NULL;

		if (tileEntity == NULL) {
			tileEntity = Tile::tiles[t]->newTileEntity();
			level->setTileEntity(xt + x, y, zt + z, tileEntity);
		}
		// @attn @bug @fix: Don't go via level->setTileEntity since we
		//                  know this tile is loaded if we are here
		//cit = tileEntities.find(pos);
		//tileEntity = (cit != tileEntities.end())? cit->second : NULL;
	}
	else {
		tileEntity = cit->second;
	}
	if (tileEntity != NULL && tileEntity->isRemoved()) {
		tileEntities.erase(cit);
		return NULL;
	}

	return tileEntity;
}

bool LevelChunk::hasTileEntityAt( int x, int y, int z )
{
	return tileEntities.find(TilePos(x, y, z)) != tileEntities.end();
}
bool LevelChunk::hasTileEntityAt( TileEntity* te )
{
	return tileEntities.find(TilePos(te->x & 15, te->y, te->z & 15)) != tileEntities.end();
}

void LevelChunk::addTileEntity(TileEntity* te) {

	int xx = te->x - xt;
	int yy = te->y;
	int zz = te->z - zt;
	setTileEntity(xx, yy, zz, te);
	if (loaded) {
		level->tileEntities.push_back(te);
	}
}

void LevelChunk::setTileEntity(int x, int y, int z, TileEntity* tileEntity)
{
	tileEntity->setLevelAndPos(level, xt + x, y, zt + z);
	int t = getTile(x, y, z);
	if (t == 0 || !Tile::isEntityTile[t]) {
		LOGW("Attempted to place a tile entity where there was no entity tile! %d, %d, %d\n",
			tileEntity->x, tileEntity->y, tileEntity->z);
		return;
	}

	tileEntity->clearRemoved();
	tileEntities.insert(std::make_pair(TilePos(x, y, z), tileEntity));
}

void LevelChunk::removeTileEntity(int x, int y, int z) {
	if (loaded) {
		TilePos pos(x, y, z);
		TEMap::iterator cit = tileEntities.find(pos);
		if (cit != tileEntities.end()) {
			cit->second->setRemoved();

			if (!level->isClientSide) {
				for (unsigned int i = 0; i < level->players.size(); ++i) {
					level->players[i]->tileEntityDestroyed(cit->second->runningId);
				}
			}
			tileEntities.erase(cit);
		}
	}
}


int LevelChunk::getBlocksAndData( unsigned char* data, int x0, int y0, int z0, int x1, int y1, int z1, int p )
{
	int len = y1 - y0;
	for (int x = x0; x < x1; x++)
	for (int z = z0; z < z1; z++) {
		int slot = x << 11 | z << 7 | y0;
		for (int i = 0; i < len; ++i) data[p + i] = (unsigned char)blocks.get(slot + i); //System.arraycopy(blocks, slot, data, p, len);
		p += len;
	}

	len = (y1 - y0) / 2;
	for (int x = x0; x < x1; x++)
	for (int z = z0; z < z1; z++) {
		int slot = (x << 11 | z << 7 | y0) >> 1;
		for (int i = 0; i < len; ++i) data[p + i] = (unsigned char)(this->data.get(slot * 2 + i * 2) | this->data.get(slot * 2 + i * 2 + 1) << 4); //System.arraycopy(this->data.data, slot, data, p, len);
		p += len;
	}

	//len = (y1 - y0) / 2;
	for (int x = x0; x < x1; x++)
	for (int z = z0; z < z1; z++) {
		int slot = (x << 11 | z << 7 | y0) >> 1;
		for (int i = 0; i < len; ++i) data[p + i] = (unsigned char)(blockLight.get(slot * 2 + i * 2) | blockLight.get(slot * 2 + i * 2 + 1) << 4); //System.arraycopy(blockLight.data, slot, data, p, len);
		p += len;
	}

	//len = (y1 - y0) / 2;
	for (int x = x0; x < x1; x++)
	for (int z = z0; z < z1; z++) {
		int slot = (x << 11 | z << 7 | y0) >> 1;
		for (int i = 0; i < len; ++i) data[p + i] = (unsigned char)(skyLight.get(slot * 2 + i * 2) | skyLight.get(slot * 2 + i * 2 + 1) << 4); //System.arraycopy(skyLight.data, slot, data, p, len);
		p += len;
	}

	return p;
}

int LevelChunk::setBlocksAndData( unsigned char* data, int x0, int y0, int z0, int x1, int y1, int z1, int p )
{
	int len = y1 - y0;
	for (int x = x0; x < x1; x++)
	for (int z = z0; z < z1; z++) {
		int slot = x << 11 | z << 7 | y0;
		for (int i = 0; i < len; ++i) blocks.set(slot + i, data[p + i]); //System.arraycopy(data, p, blocks, slot, len);
		p += len;
	}

	recalcHeightmapOnly();

	len = (y1 - y0) / 2;
	for (int x = x0; x < x1; x++)
	for (int z = z0; z < z1; z++) {
		int slot = (x << 11 | z << 7 | y0) >> 1;
		for (int i = 0; i < len; ++i) { this->data.set(slot * 2 + i * 2, data[p + i] & 15); this->data.set(slot * 2 + i * 2 + 1, data[p + i] >> 4); } //System.arraycopy(data, p, this->data.data, slot, len);
		p += len;
	}

	//len = (y1 - y0) / 2;
	for (int x = x0; x < x1; x++)
	for (int z = z0; z < z1; z++) {
		int slot = (x << 11 | z << 7 | y0) >> 1;
		for (int i = 0; i < len; ++i) { blockLight.set(slot * 2 + i * 2, data[p + i] & 15); blockLight.set(slot * 2 + i * 2 + 1, data[p + i] >> 4); } //System.arraycopy(data, p, blockLight.data, slot, len);
		p += len;
	}

	//len = (y1 - y0) / 2;
	for (int x = x0; x < x1; x++)
	for (int z = z0; z < z1; z++) {
		int slot = (x << 11 | z << 7 | y0) >> 1;
		for (int i = 0; i < len; ++i) { skyLight.set(slot * 2 + i * 2, data[p + i] & 15); skyLight.set(slot * 2 + i * 2 + 1, data[p + i] >> 4); } //System.arraycopy(data, p, skyLight.data, slot, len);
		p += len;
	}

	return p;
}

bool LevelChunk::isEmpty()
{
	return false;
}

const LevelChunk::TEMap& LevelChunk::getTileEntityMap() const {
    return tileEntities;
}
