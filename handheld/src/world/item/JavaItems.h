#ifndef NET_MINECRAFT_WORLD_ITEM__JavaItems_H__
#define NET_MINECRAFT_WORLD_ITEM__JavaItems_H__
#include <vector>
#include <string>
#include "ItemInstance.h"
class Player;
class Level;
class Mob;

namespace JavaItems
{
	void init();
	void initMore();
	void initLast();    // everything else: JavaItems3.cpp
	void creativeLast(std::vector<ItemInstance>& out);
	/// What stands under the name of fireworks, banners and signed books
	std::vector<std::string> moreLines(const ItemInstance& item);
	/// Banner patterns: a letter for the pattern and one digit for the wool colour, in pairs
	int patternCount();
	const char* patternFile(char pattern);
	int patternColor(char c);
	std::string patternName(char pattern, char color);
	int dye(int color); // 0xRRGGBB, by wool colour
	void creativeMore(std::vector<ItemInstance>& out);
	/// A creature out of a spawn egg, or NULL
	Mob* hatch(Level* level, int type, float x, float y, float z);
	/// The sound event of a disc
	const char* recordName(int id);
	std::string potionName(int id, int aux);
	std::vector<std::string> potionLines(int id, int aux);
	/// Picture of a potion: 0 to drink, 1 splash, 2 lingering, 3 on an arrow
	int potionIcon(int form, int potion);
	void creative(std::vector<ItemInstance>& out);
	/// One of the held stack becomes something else (a filled bucket); what doesn't fit is dropped
	void swap(Player* player, ItemInstance* held, int newId);
	/// What a mined block leaves: silk touch, fortune and experience
	void harvest(Level* level, Player* player, const ItemInstance& tool, int tile, int data, int x, int y, int z);
	/// Everything here has a picture on the lower half of its sheet, not in the old icon atlas
	bool isNew(int id, int aux);
}
#endif
