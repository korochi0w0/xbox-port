#ifndef NET_MINECRAFT_WORLD_ITEM_CRAFTING__Recipe_H__
#define NET_MINECRAFT_WORLD_ITEM_CRAFTING__Recipe_H__

//package net.minecraft.world.item.crafting;

//#include "../../inventory/CraftingContainer.h"
#include "../ItemInstance.h"
#include <map>
#include <vector>

class CraftingContainer;

class ItemPack {
public:
	typedef std::map<int, int> Map;
	//typedef std::vector<std::pair<int, int> > TypeCountList;

	void add(int id, int count = 1);
	int  getCount(int id) const;
	void print() const;

	int getMaxMultipliesOf(ItemPack& v) const;
	std::vector<ItemInstance> getItemInstances() const;

	static int getIdForItemInstance(const ItemInstance* ii);
	static int getIdForItemInstanceAnyAux( const ItemInstance* ii );
	static ItemInstance getItemInstanceForId(int id);
private:
	Map items;
};


class Recipe
{
public:
	static const int SIZE_2X2;// = 0;
	static const int SIZE_3X3;// = 1;
	static const int ANY_AUX_VALUE = -1;

	virtual ~Recipe() {}
    virtual bool matches(CraftingContainer* craftSlots) = 0;
	virtual const ItemPack& getItemPack() { return myItems; }
	virtual int getMaxCraftCount(ItemPack& fromItems) = 0;

    virtual int size() = 0;

    virtual ItemInstance assemble(CraftingContainer* craftSlots) = 0;
    virtual ItemInstance getResultItem() const = 0;

	static bool isAnyAuxValue(const ItemInstance* ii) {
		return ii->getAuxValue() == ANY_AUX_VALUE || isAnyAuxValue(ii->id);
	}

	virtual int getCraftingSize() = 0;
	/// The ingredients as laid out in a grid of the given width; empty cells are null
	virtual void getLayout(ItemInstance out[9], int gridWidth) = 0;
private:
	static bool isAnyAuxValue(int id);
protected:
	ItemPack myItems;
};

#endif /*NET_MINECRAFT_WORLD_ITEM_CRAFTING__Recipe_H__*/
