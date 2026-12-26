#include "FurnaceRecipes.h"
#include "../../level/tile/JavaTiles.h"
#include "../../level/tile/Tile.h"
#include "../DyePowderItem.h"
#include "../CoalItem.h"

/*static*/
FurnaceRecipes* FurnaceRecipes::instance = NULL;

const FurnaceRecipes* FurnaceRecipes::getInstance()
{
	if (!instance) instance = new FurnaceRecipes();
	return instance;
}

void FurnaceRecipes::addFurnaceRecipe( int itemId, const ItemInstance& result )
{
	recipes.insert(std::make_pair(itemId, result));
}

bool FurnaceRecipes::isFurnaceItem( int itemId ) const
{
	return recipes.find(itemId) != recipes.end();
}

ItemInstance FurnaceRecipes::getResult( int itemId, int data ) const
{
	if (itemId == 159) return ItemInstance(JavaId::GLAZED + (data >> 2 & 3), 1, (data & 3) << 2);
	if (itemId == 349) return data < 2 ? ItemInstance(350, 1, data) : ItemInstance();
	Map::const_iterator cit = recipes.find(itemId);
	return (cit != recipes.end())? cit->second : ItemInstance();
}

const FurnaceRecipes::Map& FurnaceRecipes::getRecipes() const
{
	return recipes;
}

FurnaceRecipes::FurnaceRecipes()
{
	addFurnaceRecipe(Tile::ironOre->id,     ItemInstance(Item::ironIngot));
	addFurnaceRecipe(Tile::goldOre->id,     ItemInstance(Item::goldIngot));
	addFurnaceRecipe(Tile::emeraldOre->id,  ItemInstance(Item::emerald));
	addFurnaceRecipe(Tile::sand->id,        ItemInstance(Tile::glass));
	addFurnaceRecipe(Item::porkChop_raw->id,ItemInstance(Item::porkChop_cooked));
	addFurnaceRecipe(Item::beef_raw->id,    ItemInstance(Item::beef_cooked));
	addFurnaceRecipe(Item::chicken_raw->id, ItemInstance(Item::chicken_cooked));
	//addFurnaceRecipe(Item::fish_raw->id,    ItemInstance(Item::fish_cooked));
	addFurnaceRecipe(Tile::stoneBrick->id,  ItemInstance(Tile::rock));
	addFurnaceRecipe(Item::clay->id,        ItemInstance(Item::brick));
	addFurnaceRecipe(Tile::cactus->id,      ItemInstance(Item::dye_powder, 1, DyePowderItem::GREEN));
	addFurnaceRecipe(Tile::mushroom2->id, ItemInstance(Item::dye_powder, 1, DyePowderItem::RED));
	addFurnaceRecipe(Tile::treeTrunk->id,   ItemInstance(Item::coal, 1, CoalItem::CHAR_COAL));
	addFurnaceRecipe(Tile::log2->id,        ItemInstance(Item::coal, 1, CoalItem::CHAR_COAL));
	addFurnaceRecipe(Tile::clay->id,        ItemInstance(Tile::hardenedClay, 1, 0));
	addFurnaceRecipe(Tile::netherrack->id,  ItemInstance(Item::netherbrick));
	addFurnaceRecipe(Tile::sponge->id,       ItemInstance(Tile::sponge));
	addFurnaceRecipe(Tile::coalOre->id,      ItemInstance(Item::coal));
	addFurnaceRecipe(Tile::lapisOre->id,     ItemInstance(Item::dye_powder, 1, DyePowderItem::BLUE));
	addFurnaceRecipe(Tile::redStoneOre->id,  ItemInstance(JavaId::REDSTONE, 1, 0));
	addFurnaceRecipe(Tile::netherQuartzOre->id, ItemInstance(Item::netherQuartz));
	addFurnaceRecipe(JavaId::EMERALD_ORE,    ItemInstance(JavaId::EMERALD, 1, 0));
	addFurnaceRecipe(JavaId::POTATO,         ItemInstance(JavaId::BAKED_POTATO, 1, 0));
	addFurnaceRecipe(411,                    ItemInstance(412, 1, 0));
	addFurnaceRecipe(JavaId::CHORUS_FRUIT,   ItemInstance(433, 1, 0));
	addFurnaceRecipe(JavaId::MUTTON,         ItemInstance(JavaId::COOKED_MUTTON, 1, 0));
	/*
		// special silk touch related recipes:
		addFurnaceRecipe(Tile::coalOre->id, ItemInstance(Item::coal));
		addFurnaceRecipe(Tile::redStoneOre->id, ItemInstance(Item::redStone));
		addFurnaceRecipe(Tile::lapisOre->id, ItemInstance(Item::dye_powder, 1, DyePowderItem::BLUE));
	*/
}

float FurnaceRecipes::experience(int id, int data) {
	if (id == Item::ironIngot->id) return 0.7f;
	if (id == Item::goldIngot->id || id == Item::emerald->id || id == JavaId::EMERALD) return 1.0f;
	if (id == Item::brick->id) return 0.3f;
	if (id == Item::coal->id) return data == CoalItem::CHAR_COAL ? 0.15f : 0.1f;
	if (id == Item::dye_powder->id || id == Item::netherQuartz->id) return 0.2f;
	if (id == Tile::glass->id || id == Tile::rock->id || id == Item::netherbrick->id) return 0.1f;
	if (id == JavaId::REDSTONE) return 0.7f;
	if (id == Tile::sponge->id) return 0.15f;
	return 0.35f; // food, hardened clay
}

void FurnaceRecipes::teardownFurnaceRecipes()
{
	if (instance) {
		delete instance;
		instance = NULL;
	}
}
