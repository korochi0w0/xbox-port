#include "Enchant.h"
#include "../Item.h"
#include "../ShearsItem.h"
#include "../JavaItems.h"
#include "../../level/tile/JavaTiles.h"
#include "../../../util/Mth.h"

namespace Enchant {

enum { ARMOR = 1, HEAD = 2, CHEST = 4, FEET = 8, SWORD = 16, DIGGER = 32, BOW = 64, BREAKABLE = 128, AXE = 256, ROD = 512 };
enum { PROTECTS = 1, SHARPENS, TOUCHES }; // of these an item has one
// weight, most levels, lowest cost = a + b per level, highest = lowest + c, or 51 + 10 per level where c is 0
static const struct { const char* name; short weight, levels, a, b, c, where, only; } T[KINDS] = {
	{ "", 0, 0, 0, 0, 0, 0, 0 },
	{ "Protection", 10, 4, 1, 11, 11, ARMOR, PROTECTS }, { "Fire Protection", 5, 4, 10, 8, 8, ARMOR, PROTECTS }, { "Feather Falling", 5, 4, 5, 6, 6, FEET, 0 },
	{ "Blast Protection", 2, 4, 5, 8, 8, ARMOR, PROTECTS }, { "Projectile Protection", 5, 4, 3, 6, 6, ARMOR, PROTECTS },
	{ "Respiration", 2, 3, 10, 10, 30, HEAD, 0 }, { "Aqua Affinity", 2, 1, 1, 0, 40, HEAD, 0 }, { "Thorns", 1, 3, 10, 20, 0, CHEST, 0 }, { "Depth Strider", 2, 3, 10, 10, 15, FEET, 0 },
	{ "Sharpness", 10, 5, 1, 11, 20, SWORD | AXE, SHARPENS }, { "Smite", 5, 5, 5, 8, 20, SWORD | AXE, SHARPENS }, { "Bane of Arthropods", 5, 5, 5, 8, 20, SWORD | AXE, SHARPENS },
	{ "Knockback", 5, 2, 5, 20, 0, SWORD, 0 }, { "Fire Aspect", 2, 2, 10, 20, 0, SWORD, 0 }, { "Looting", 2, 3, 15, 9, 0, SWORD, 0 },
	{ "Efficiency", 10, 5, 1, 10, 0, DIGGER, 0 }, { "Silk Touch", 1, 1, 15, 0, 0, DIGGER, TOUCHES }, { "Unbreaking", 5, 3, 5, 8, 0, BREAKABLE, 0 }, { "Fortune", 2, 3, 15, 9, 0, DIGGER, TOUCHES },
	{ "Power", 10, 5, 1, 10, 15, BOW, 0 }, { "Punch", 2, 2, 12, 20, 25, BOW, 0 }, { "Flame", 2, 1, 20, 0, 30, BOW, 0 }, { "Infinity", 1, 1, 20, 0, 30, BOW, 0 },
	{ "Mending", 2, 1, 25, 25, 50, BREAKABLE, 0 },
	{ "Lure", 2, 3, 15, 9, 0, ROD, 0 }, { "Luck of the Sea", 2, 3, 15, 9, 0, ROD, 0 }, { "Frost Walker", 2, 2, 10, 10, 15, FEET, 0 }, { "Sweeping Edge", 2, 3, 5, 9, 15, SWORD, 0 },
};

int maxLevel(int kind) { return T[kind].levels; }

std::string name(int kind, int level) {
	static const char* ROMAN[] = { "", " I", " II", " III", " IV", " V", " VI", " VII" };
	return std::string(T[kind].name) + (T[kind].levels > 1 ? ROMAN[level & 7] : "");
}

bool compatible(int a, int b) {
	if (a == b || (T[a].only && T[a].only == T[b].only)) return false;
	if ((a == FROST_WALKER && b == DEPTH_STRIDER) || (a == DEPTH_STRIDER && b == FROST_WALKER)) return false;
	return !((a == INFINITY_ARROWS && b == MENDING) || (a == MENDING && b == INFINITY_ARROWS));
}

/// tier 0 wood, 1 stone, 2 iron, 3 diamond, 4 gold; -1 not a tool
static int toolTier(int id) {
	if (id >= 256 && id <= 258) return 2;
	if (id == 267 || id == 292) return 2;
	if (id >= 268 && id <= 271) return 0;
	if (id >= 272 && id <= 275) return 1;
	if (id >= 276 && id <= 279) return 3;
	if (id >= 283 && id <= 286) return 4;
	if (id >= 290 && id <= 294) { static const int HOE[5] = { 0, 1, 2, 3, 4 }; return HOE[id - 290]; }
	return -1;
}
static bool isSword(int id) { return id == 267 || id == 268 || id == 272 || id == 276 || id == 283; }
static bool isHoe(int id) { return id >= 290 && id <= 294; }
static bool isAxe(int id) { return id == 258 || id == 271 || id == 275 || id == 279 || id == 286; }
static bool isBook(int id) { return id == Item::book->id || id == JavaId::ENCHANTED_BOOK; }

static int kindsOf(int id) {
	int w = 0;
	if (id >= 298 && id <= 317) { static const int PART[4] = { HEAD, CHEST, 0, FEET }; w = ARMOR | BREAKABLE | PART[(id - 298) & 3]; }
	else if (id == Item::bow->id) w = BOW | BREAKABLE;
	else if (isSword(id)) w = SWORD | BREAKABLE;
	else if (toolTier(id) >= 0) w = BREAKABLE | (isHoe(id) ? 0 : DIGGER) | (isAxe(id) ? AXE : 0);
	else if (id == 346) w = ROD | BREAKABLE;
	else if (id == Item::flintAndSteel->id || id == Item::shears->id) w = BREAKABLE;
	return w;
}

bool fits(int kind, const ItemInstance& item, bool anvil) {
	if (isBook(item.id)) return true;
	const int has = kindsOf(item.id), wants = T[kind].where;
	if (anvil && kind == THORNS && (has & ARMOR)) return true;
	if (!anvil && (wants & AXE)) return (has & SWORD) != 0;
	if (kind == EFFICIENCY && anvil && item.id == Item::shears->id) return true;
	return (has & wants) != 0;
}

int enchantability(const ItemInstance& item) {
	const int id = item.id;
	if (id == Item::book->id || id == Item::bow->id || id == 346) return 1;
	if (id >= 298 && id <= 317) { static const int A[5] = { 15, 12, 9, 10, 25 }; return A[(id - 298) / 4]; }
	const int t = isHoe(id) ? -1 : toolTier(id);
	static const int TOOL[5] = { 15, 5, 14, 10, 22 };
	return t < 0 ? 0 : TOOL[t];
}

int cost(Random& r, int slot, int power, const ItemInstance& item) {
	if (enchantability(item) <= 0) return 0;
	if (power > 15) power = 15;
	const int j = r.nextInt(8) + 1 + (power >> 1) + r.nextInt(power + 1);
	return slot == 0 ? Mth::Max(j / 3, 1) : slot == 1 ? j * 2 / 3 + 1 : Mth::Max(j, power * 2);
}

static Pick draw(Random& r, const List& from) {
	int total = 0;
	for (unsigned i = 0; i < from.size(); ++i) total += T[from[i].kind].weight;
	int n = r.nextInt(total);
	for (unsigned i = 0; i < from.size(); ++i) if ((n -= T[from[i].kind].weight) < 0) return from[i];
	return from[0];
}

List choose(Random& r, const ItemInstance& item, int level) {
	List out, can;
	const int e = enchantability(item);
	if (e <= 0) return out;
	level += 1 + r.nextInt(e / 4 + 1) + r.nextInt(e / 4 + 1);
	const float f = (r.nextFloat() + r.nextFloat() - 1) * 0.15f;
	level = Mth::Max(Mth::floor(level + level * f + 0.5f), 1);
	for (int k = 1; k < KINDS; ++k) {
		if (k == MENDING || k == FROST_WALKER || !fits(k, item)) continue; // mending is only found
		for (int l = T[k].levels; l >= 1; --l) {
			const int low = T[k].a + (l - 1) * T[k].b, high = T[k].c ? low + T[k].c : 51 + 10 * l;
			if (level >= low && level <= high) { const Pick p = { k, l }; can.push_back(p); break; }
		}
	}
	if (can.empty()) return out;
	out.push_back(draw(r, can));
	while (r.nextInt(50) <= level) {
		const int last = out.back().kind;
		for (unsigned i = 0; i < can.size();) if (!compatible(can[i].kind, last)) can.erase(can.begin() + i); else ++i;
		if (can.empty()) break;
		out.push_back(draw(r, can));
		level /= 2;
	}
	if (item.id == Item::book->id && out.size() > 1) out.erase(out.begin() + r.nextInt(out.size()));
	return out;
}

void apply(ItemInstance& item, const List& list) {
	if (item.id == Item::book->id) item.id = JavaId::ENCHANTED_BOOK;
	for (unsigned i = 0; i < list.size(); ++i) item.setEnchant(list[i].kind, list[i].level);
}

static bool repairs(int id, const ItemInstance& with) {
	static const int TOOL[5] = { 5, 4, 265, 264, 266 }, WEAR[5] = { 334, 265, 265, 264, 266 };
	if (id >= 298 && id <= 317) return with.id == WEAR[(id - 298) / 4];
	const int t = toolTier(id);
	return t >= 0 && with.id == TOOL[t];
}

bool anvil(const ItemInstance& left, const ItemInstance& right, ItemInstance& out, int& price, int& used) {
	price = used = 0;
	if (left.isNull() || right.isNull() || left.count != 1) return false;
	const int max = left.getMaxDamage();
	const bool wears = (kindsOf(left.id) & BREAKABLE) != 0, book = right.id == JavaId::ENCHANTED_BOOK;
	if (!wears && !isBook(left.id)) return false;
	if (left.id == Item::book->id) return false;
	out = left;
	int work = 0;
	used = 1;
	if (wears && repairs(left.id, right)) {
		int n = 0, damage = left.getAuxValue(), step = Mth::Min(damage, max / 4);
		if (step <= 0) return false;
		for (; step > 0 && n < right.count; ++n) { damage -= step; ++work; step = Mth::Min(damage, max / 4); }
		out.setAuxValue(damage);
		used = n;
	} else {
		if (!book && (left.id != right.id || !wears)) return false;
		if (wears && !book) {
			const int damage = Mth::Max(max - (max - left.getAuxValue()) - (max - right.getAuxValue() + max * 12 / 100), 0);
			if (damage < left.getAuxValue()) { out.setAuxValue(damage); work += 2; }
		}
		bool took = false, refused = false;
		for (int i = 0; i < ItemInstance::MAX_ENCHANTS; ++i) {
			const int k = right.enchantKind(i);
			if (!k) continue;
			const int have = left.enchant(k);
			int level = right.enchant(k);
			level = Mth::Min(have == level ? level + 1 : Mth::Max(level, have), maxLevel(k));
			bool ok = fits(k, left, true);
			for (int j = 0; j < ItemInstance::MAX_ENCHANTS; ++j) {
				const int o = out.enchantKind(j);
				if (o && o != k && !compatible(o, k)) { ok = false; ++work; }
			}
			if (!ok) { refused = true; continue; }
			took = true;
			out.setEnchant(k, level);
			const int w = T[k].weight, rare = w >= 10 ? 1 : w >= 5 ? 2 : w >= 2 ? 4 : 8;
			work += (book ? Mth::Max(1, rare / 2) : rare) * level;
		}
		if (refused && !took) return false;
	}
	if (work <= 0) return false;
	price = work + left.repairCost + right.repairCost;
	out.repairCost = (unsigned char)Mth::Min(Mth::Max(left.repairCost, right.repairCost) * 2 + 1, 255);
	return true;
}

}
