#include "ChestTile.h"
#include "entity/ChestTileEntity.h"
#include "../Level.h"
#include "../material/Material.h"
#include "../../Facing.h"
#include "../../entity/item/ItemEntity.h"

ChestTile::ChestTile( int id )
:	super(id, Material::wood)
{
	tex = 10 + 16;
	const float m = 0.025f;
	setShape(m, 0, m, 1-m, 1-m-m, 1-m);
}

bool ChestTile::isSolidRender()
{
	return false;
}

bool ChestTile::isCubeShaped()
{
	return false;
}

int ChestTile::getRenderShape()
{
	return super::getRenderShape();
	//return Tile::SHAPE_ENTITYTILE_ANIMATED;
}

/// Where the other half of a joined chest is: a facing, or -1
int ChestTile::partner( LevelSource* level, int x, int y, int z )
{
	const int id = level->getTile(x, y, z);
	for (int f = Facing::NORTH; f <= Facing::EAST; ++f)
		if (level->getTile(x + Facing::STEP_X[f], y, z + Facing::STEP_Z[f]) == id) return f;
	return -1;
}

void ChestTile::onPlace( Level* level, int x, int y, int z )
{
	super::onPlace(level, x, y, z);
	join(level, x, y, z);
}

/// Both halves look the same way, across the line they stand in
void ChestTile::join( Level* level, int x, int y, int z )
{
	if (level->isClientSide) return;
	const int f = partner(level, x, y, z);
	if (f < 0) return;
	const int nx = x + Facing::STEP_X[f], nz = z + Facing::STEP_Z[f];
	const bool alongZ = f == Facing::NORTH || f == Facing::SOUTH;
	int facing = level->getData(nx, y, nz), mine = level->getData(x, y, z);
	const int lo = alongZ ? Facing::WEST : Facing::NORTH, hi = lo + 1;
	if (facing != lo && facing != hi) facing = mine;
	if (facing != lo && facing != hi) facing = hi;
	// not against a wall if the other side is free
	const int bx = Facing::STEP_X[facing], bz = Facing::STEP_Z[facing];
	const bool shut = Tile::solid[level->getTile(x + bx, y, z + bz)] || Tile::solid[level->getTile(nx + bx, y, nz + bz)];
	const bool back = Tile::solid[level->getTile(x - bx, y, z - bz)] || Tile::solid[level->getTile(nx - bx, y, nz - bz)];
	if (shut && !back) facing ^= 1;
	if (mine != facing) level->setData(x, y, z, facing);
	if (level->getData(nx, y, nz) != facing) level->setData(nx, y, nz, facing);
}

void ChestTile::setPlacedBy( Level* level, int x, int y, int z, Mob* by )
{
	static const int TOWARDS[4] = { Facing::NORTH, Facing::EAST, Facing::SOUTH, Facing::WEST };
	const int facing = TOWARDS[Mth::floor(by->yRot * 4 / (360) + 0.5f) & 3], f = partner(level, x, y, z);
	if (f < 0) { level->setData(x, y, z, facing); return; }
	const bool alongZ = f == Facing::NORTH || f == Facing::SOUTH;
	if (alongZ == (facing == Facing::WEST || facing == Facing::EAST)) {
		level->setData(x + Facing::STEP_X[f], y, z + Facing::STEP_Z[f], facing);
		level->setData(x, y, z, facing);
	} else join(level, x, y, z);
}

void ChestTile::updateShape( LevelSource* level, int x, int y, int z )
{
	const float m = 0.025f;
	const int f = partner(level, x, y, z);
	setShape(f == Facing::WEST ? 0 : m, 0, f == Facing::NORTH ? 0 : m, f == Facing::EAST ? 1 : 1 - m, 1 - m - m, f == Facing::SOUTH ? 1 : 1 - m);
}

void ChestTile::updateDefaultShape()
{
	const float m = 0.025f;
	setShape(m, 0, m, 1 - m, 1 - m - m, 1 - m);
}

int ChestTile::getTexture( LevelSource* level, int x, int y, int z, int face )
{
	if (face == 1 || face == 0) return tex - 1;
	return face == level->getData(x, y, z) ? tex + 1 : tex;
}

int ChestTile::getTexture( int face )
{
	if (face == 1) return tex - 1;
	if (face == 0) return tex - 1;
	if (face == 3) return tex + 1;
	return tex;
}

bool ChestTile::mayPlace( Level* level, int x, int y, int z, unsigned char face )
{
	int chests = 0;
	for (int f = Facing::NORTH; f <= Facing::EAST; ++f) {
		const int nx = x + Facing::STEP_X[f], nz = z + Facing::STEP_Z[f];
		if (level->getTile(nx, y, nz) != id) continue;
		if (partner(level, nx, y, nz) >= 0) return false; // that one has its other half
		++chests;
	}
	return chests <= 1 && super::mayPlace(level, x, y, z, face);
}

void ChestTile::neighborChanged( Level* level, int x, int y, int z, int type )
{
	super::neighborChanged(level, x, y, z, type);
	TileEntity* te = level->getTileEntity(x, y, z);
	if (te != NULL) te->clearCache();
}

void ChestTile::onRemove( Level* level, int x, int y, int z )
{
	if (!level->isClientSide) {
		TileEntity* te = level->getTileEntity(x, y, z);
		if (te != NULL && te->type == TileEntityType::Chest) {
			Container* container = (ChestTileEntity*) te;
			for (int i = 0; i < container->getContainerSize(); i++) {
				ItemInstance* item = container->getItem(i);
				if (item != NULL) {
					float xo = random.nextFloat() * 0.8f + 0.1f;
					float yo = random.nextFloat() * 0.8f + 0.1f;
					float zo = random.nextFloat() * 0.8f + 0.1f;

					while (item->count > 0) {
						int count = random.nextInt(21) + 10;
						if (count > item->count) count = item->count;
						item->count -= count;
						ItemEntity* itemEntity = new ItemEntity(level, x + xo, y + yo, z + zo, ItemInstance(item->id, count, item->getAuxValue()));
						float pow = 0.05f;
						itemEntity->xd = (float) random.nextGaussian() * pow;
						itemEntity->yd = (float) random.nextGaussian() * pow + 0.2f;
						itemEntity->zd = (float) random.nextGaussian() * pow;
						//if (item->hasTag()) {
						//    itemEntity->item->setTag((CompoundTag*) item->getTag()->copy());
						//}
						level->addEntity(itemEntity);
					}
				}
			}
		}
	}
	super::onRemove(level, x, y, z);
}

bool ChestTile::use( Level* level, int x, int y, int z, Player* player )
{
	TileEntity* te = level->getTileEntity(x, y, z);
	if (!TileEntity::isType(te, TileEntityType::Chest))
		return true;

	ChestTileEntity* chest = (ChestTileEntity*) te;

	if (level->isSolidBlockingTile(x, y + 1, z)) return true;
	const int f = partner(level, x, y, z);
	if (f >= 0 && level->isSolidBlockingTile(x + Facing::STEP_X[f], y + 1, z + Facing::STEP_Z[f])) return true;

	if (level->isClientSide) {
		return true;
	}

	player->openContainer(chest);

	return true;
}

TileEntity* ChestTile::newTileEntity()
{
	return TileEntityFactory::createTileEntity(TileEntityType::Chest);
}
