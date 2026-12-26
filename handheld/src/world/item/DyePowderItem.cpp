#include "DyePowderItem.h"
#include "../level/tile/JavaTiles.h"
#include "../entity/Mob.h"
#include "../entity/animal/Sheep.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"
#include "../entity/item/ItemEntity.h"
#include "../level/levelgen/feature/BiomeTrees.h"
#include "../level/tile/Tile.h"
#include "../level/tile/Sapling.h"
#include "../level/tile/GrassTile.h"
#include "../../util/Mth.h"
#include "../level/tile/ClothTile.h"
#include "../level/tile/CropTile.h"
#include "../level/tile/StemTile.h"

const std::string DyePowderItem::COLOR_DESCS[] = {
	"black", "red", "green", "brown", "blue", "purple", "cyan", "silver", "gray", "pink", "lime", "yellow", "lightBlue", "magenta", "orange", "white"
};

const int DyePowderItem::COLOR_RGB[] = {
	0x1e1b1b, 0xb3312c, 0x3b511a, 0x51301a, 0x253192, 0x7b2fbe, 0x287697, 0x287697, 0x434343, 0xd88198, 0x41cd34, 0xdecf2a, 0x6689d3, 0xc354cd, 0xeb8844, 0xf0f0f0
};

DyePowderItem::DyePowderItem( int id )
:	super(id)
{
	setStackedByData(true);
	setMaxDamage(0);
}

int DyePowderItem::getIcon( int itemAuxValue )
{
	int colorValue = Mth::clamp(itemAuxValue, 0, 15);
	return icon + (colorValue % 8) * ICON_COLUMNS + (colorValue / 8);
}

std::string DyePowderItem::getDescriptionId( const ItemInstance* itemInstance ) const
{
	int colorValue = Mth::clamp(itemInstance->getAuxValue(), 0, 15);
	return super::getDescriptionId() + "." + COLOR_DESCS[colorValue];
}

/// Java's green sparkles over whatever grew
bool DyePowderItem::useOn( ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ )
{
	const int before = itemInstance->count;
	const bool meal = itemInstance->getAuxValue() == 15;
	const bool done = useOnTile(itemInstance, player, level, x, y, z, face, clickX, clickY, clickZ);
	if (meal && itemInstance->count < before) sparkle(level, x, y, z);
	return done;
}

void DyePowderItem::sparkle(Level* level, int x, int y, int z) {
	const int t = level->getTile(x, y, z);
	if (!t) return;
	Random& r = level->random;
	const float high = Tile::tiles[t]->yy1 + (t == Tile::grass->id ? 1 : 0);
	for (int i = 0; i < 15; ++i)
		level->addParticle(PARTICLETYPE(happyVillager), x + r.nextFloat(), y + (high > 1 ? 1 : 0) + r.nextFloat() * (high > 1 ? high - 1 : high), z + r.nextFloat(), r.nextGaussian() * 0.02f, r.nextGaussian() * 0.02f, r.nextGaussian() * 0.02f);
}

bool DyePowderItem::useOnTile( ItemInstance* itemInstance, Player* player, Level* level, int x, int y, int z, int face, float clickX, float clickY, float clickZ )
{
	//if (!player->mayBuild(x, y, z)) return false;

	if (itemInstance->getAuxValue() == 3 && face >= 2 && level->getTile(x, y, z) == 17 && (level->getData(x, y, z) & 3) == 3) {
		// cocoa beans hang on the side of a jungle log
		static const int WAY[] = { 0, 0, 0, 2, 3, 1 };
		const int cx = x + (face == 5) - (face == 4), cz = z + (face == 3) - (face == 2);
		if (!level->isEmptyTile(cx, y, cz)) return false;
		level->setTileAndData(cx, y, cz, JavaId::COCOA, WAY[face]);
		itemInstance->count--;
		return true;
	}

	if (itemInstance->getAuxValue() == WHITE) {
		// bone meal is a fertilizer, so instantly grow trees and stuff

		// the chances and steps of Java 1.12.2
		Random& r = level->random;
		const int tile = level->getTile(x, y, z), data = level->getData(x, y, z);
		if (tile == Tile::sapling->id) { // less than one in two helps, and it takes two that do
			if (!level->isClientSide && r.nextFloat() < 0.45f) {
				if (data & 8) ((Sapling*)Tile::sapling)->growTree(level, x, y, z, &r);
				else level->setData(x, y, z, data | 8);
			}
			itemInstance->count--;
			return true;
		} else if (tile == 39 || tile == 40) { // two in five become a huge mushroom, where there is room
			if (!level->isClientSide && r.nextFloat() < 0.4f) {
				level->setTile(x, y, z, 0);
				if (!BigMushroomFeature(tile == 39).place(level, &r, x, y, z)) level->setTile(x, y, z, tile);
			}
			itemInstance->count--;
			return true;
		} else if (tile == Tile::melonStem->id || tile == JavaId::PUMPKIN_STEM || tile == JavaId::CARROTS || tile == JavaId::POTATOES || tile == Tile::crops->id) {
			if (data >= 7) return false;
			if (!level->isClientSide) level->setData(x, y, z, Mth::Min(7, data + 2 + r.nextInt(4)));
			itemInstance->count--;
			return true;
		} else if (tile == JavaId::BEETROOTS) {
			if (data >= 3) return false;
			if (!level->isClientSide && r.nextInt(3)) level->setData(x, y, z, data + 1);
			itemInstance->count--;
			return true;
		} else if (tile == JavaId::COCOA) {
			if (data >= 8) return false;
			if (!level->isClientSide) { level->setData(x, y, z, data + 4); level->setTilesDirty(x, y, z, x, y, z); }
			itemInstance->count--;
			return true;
		} else if (tile == JavaId::DOUBLE_PLANT) { // another flower drops off; tall grass has none
			const int low = data & 8 ? level->getData(x, y - 1, z) & 7 : data & 7;
			if (low == 2 || low == 3) return false;
			if (!level->isClientSide) level->addEntity(new ItemEntity(level, x + 0.5f, y + 0.5f, z + 0.5f, ItemInstance(JavaId::DOUBLE_PLANT, 1, low)));
			itemInstance->count--;
			return true;
		} else if (tile == Tile::tallgrass->id && (data == 1 || data == 2)) { // grows to twice the height
			if (!level->isEmptyTile(x, y + 1, z)) return false;
			if (!level->isClientSide) { level->setTileAndDataNoUpdate(x, y, z, JavaId::DOUBLE_PLANT, data == 1 ? 2 : 3); level->setTileAndData(x, y + 1, z, JavaId::DOUBLE_PLANT, 8); level->setTilesDirty(x, y, z, x, y + 1, z); }
			itemInstance->count--;
			return true;
		  } else if (tile == Tile::grass->id) {
			  if (!level->isClientSide) {
				  
				  for (int j = 0; j < 32; j++) {
					  int xx = x;
					  int yy = y + 1;
					  int zz = z;
					  bool continueMainLoop = false;
					  for (int i = 0; i < j / 16; i++) {
						  xx += random.nextInt(3) - 1;
						  yy += (random.nextInt(3) - 1) * random.nextInt(3) / 2;
						  zz += random.nextInt(3) - 1;
						  if (level->getTile(xx, yy - 1, zz) != Tile::grass->id || level->isSolidBlockingTile(xx, yy, zz)) {
							  continueMainLoop = true;
							  break;
						  }
					  }
					  if(continueMainLoop)
						  continue;

					  if (level->getTile(xx, yy, zz) == 0) {
						  if (random.nextInt(8) != 0) level->setTileAndData(xx, yy, zz, Tile::tallgrass->id, 1);
						  else if (random.nextInt(3) != 0) {
							  level->setTile(xx, yy, zz, Tile::flower->id);
						  } else {
							  level->setTile(xx, yy, zz, Tile::rose->id);
						  }
					  }
				  }
			  }
			  itemInstance->count--;
			  return true;
		}
	}
	return false;
}

void DyePowderItem::interactEnemy( ItemInstance* itemInstance, Mob* mob )
{
	if (mob->getEntityTypeId() == MobTypes::Sheep) {
		Sheep* sheep = (Sheep*) mob;
		// convert to tile-based color value (0 is white instead of black)
		int newColor = ClothTile::getTileDataForItemAuxValue(itemInstance->getAuxValue());
		if (!sheep->isSheared() && sheep->getColor() != newColor) {
			sheep->setColor(newColor);
			itemInstance->count--;
		}
	}
}
