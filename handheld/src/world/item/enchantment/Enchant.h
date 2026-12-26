#ifndef NET_MINECRAFT_WORLD_ITEM_ENCHANTMENT__Enchant_H__
#define NET_MINECRAFT_WORLD_ITEM_ENCHANTMENT__Enchant_H__
#include <string>
#include <vector>
#include "../ItemInstance.h"
#include "../../../util/Random.h"

/**
 * Java 1.12.2's enchantments, table and anvil. An item keeps up to eight, one byte each:
 * the kind in the low five bits, the level in the high three.
 */
namespace Enchant
{
	enum Kind { NONE, PROTECTION, FIRE_PROTECTION, FEATHER_FALLING, BLAST_PROTECTION, PROJECTILE_PROTECTION, RESPIRATION, AQUA_AFFINITY, THORNS, DEPTH_STRIDER,
		SHARPNESS, SMITE, BANE, KNOCKBACK, FIRE_ASPECT, LOOTING, EFFICIENCY, SILK_TOUCH, UNBREAKING, FORTUNE, POWER, PUNCH, FLAME, INFINITY_ARROWS, MENDING, LURE, LUCK_OF_THE_SEA, FROST_WALKER, SWEEPING, KINDS };
	struct Pick { int kind, level; };
	typedef std::vector<Pick> List;

	std::string name(int kind, int level);
	int maxLevel(int kind);
	bool compatible(int a, int b);
	/// Whether the kind belongs on the item: what the table offers, or with anvil what an anvil takes as well
	bool fits(int kind, const ItemInstance& item, bool anvil = false);
	/// How well the item takes to magic; 0: not at the table
	int enchantability(const ItemInstance& item);

	/// The level asked for by one of the table's three offers
	int cost(Random& r, int slot, int bookshelves, const ItemInstance& item);
	/// What that offer brings
	List choose(Random& r, const ItemInstance& item, int cost);
	void apply(ItemInstance& item, const List& list);

	/// Result, price in levels and how much of the second item it takes; false if they don't go together
	bool anvil(const ItemInstance& left, const ItemInstance& right, ItemInstance& out, int& price, int& used);
}
#endif
