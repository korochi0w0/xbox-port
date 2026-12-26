#include "JavaItems.h"
#include "Item.h"
#include "ItemCategory.h"
#include "../Facing.h"
#include "../entity/Mob.h"
#include "../entity/player/Player.h"
#include "../level/Level.h"
#include "../level/dimension/Dimension.h"
#include "../level/material/Material.h"
#include "../phys/HitResult.h"
#include "FoodItem.h"
#include "DoorItem.h"
#include "SeedItem.h"
#include "TilePlanterItem.h"
#include "enchantment/Enchant.h"
#include "../entity/ExperienceOrb.h"
#include "../entity/player/Inventory.h"
#include "../level/tile/JavaTiles.h"

using namespace JavaId;
using namespace JavaTex;

void JavaItems::swap(Player* player, ItemInstance* held, int newId) {
	if (player->abilities.instabuild) return;
	ItemInstance other(newId, 1, 0);
	if (held->count == 1) { *held = other; return; }
	held->count--;
	if (!player->inventory->add(&other) || other.count > 0) player->drop(new ItemInstance(other), false);
}

/// Empty, water or lava
class BucketItem: public Item
{
	int liquid;
public:
	BucketItem(int id, int liquid): Item(id), liquid(liquid) { maxStackSize = liquid ? 1 : 16; }
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		const float pitch = player->xRot * Mth::DEGRAD, yaw = player->yRot * Mth::DEGRAD, far_ = 5;
		const Vec3 from(player->x, player->y, player->z);
		const Vec3 to(from.x - Mth::sin(yaw) * Mth::cos(pitch) * far_, from.y - Mth::sin(pitch) * far_, from.z + Mth::cos(yaw) * Mth::cos(pitch) * far_);
		const HitResult hit = level->clip(from, to, liquid == 0);
		if (!hit.isHit() || hit.type != TILE) return it;
		int x = hit.x, y = hit.y, z = hit.z;
		if (liquid == 0) {
			if (level->getData(x, y, z) != 0) return it; // only from a source
			const Material* m = level->getMaterial(x, y, z);
			if (m != Material::water && m != Material::lava) return it;
			level->setTile(x, y, z, 0);
			level->playSound(player, "random.splash", 0.3f, 1.4f);
			JavaItems::swap(player, it, m == Material::water ? WATER_BUCKET : LAVA_BUCKET);
			return it;
		}
		const int there = level->getTile(x, y, z);
		if (there != Tile::topSnow->id && there != Tile::tallgrass->id) { x += Facing::STEP_X[hit.f]; y += Facing::STEP_Y[hit.f]; z += Facing::STEP_Z[hit.f]; }
		if (!level->isEmptyTile(x, y, z) && level->getMaterial(x, y, z)->isSolid()) return it;
		if (liquid == Tile::water->id && level->dimension->id == Dimension::NETHER) level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.fizz", 0.5f, 2.6f);
		else level->setTileAndData(x, y, z, liquid, 0);
		JavaItems::swap(player, it, BUCKET);
		return it;
	}
	void interactEnemy(ItemInstance* it, Mob* mob) {
		if (liquid || mob->getEntityTypeId() != MobTypes::Cow || mob->isBaby()) return;
		Player* p = mob->level->players.empty() ? NULL : mob->level->players[0];
		if (p) JavaItems::swap(p, it, MILK);
	}
};

/// What eating or drinking does besides filling up
class EffectFood: public FoodItem
{
public:
	EffectFood(int id, int food, float sat, bool meat = false): FoodItem(id, food, meat, sat) {}
	bool isStackedByData() { return id == GOLDEN_APPLE; }
	ItemInstance useTimeDepleted(ItemInstance* it, Level* level, Player* player) {
		const int aux = it->getAuxValue();
		if (id != MILK) FoodItem::useTimeDepleted(it, level, player);
		switch (id) {
		case GOLDEN_APPLE:
			player->addEffect(MobEffect::REGENERATION, aux ? 400 : 100, 2);
			player->addEffect(MobEffect::ABSORPTION, 2400, aux ? 4 : 1);
			if (aux) { player->addEffect(MobEffect::RESISTANCE, 6000); player->addEffect(MobEffect::FIRE_RESISTANCE, 6000); }
			player->effects.absorption = Mth::Max(player->effects.absorption, aux ? 16 : 4);
			break;
		case ROTTEN_FLESH: if (level->random.nextFloat() < 0.8f) player->addEffect(MobEffect::HUNGER, 600); break;
		case SPIDER_EYE:   player->addEffect(MobEffect::POISON, 100); break;
		case POISON_POTATO: if (level->random.nextFloat() < 0.6f) player->addEffect(MobEffect::POISON, 100); break;
		case MILK:         player->effects.clear(); player->effectList.clear(); *it = ItemInstance(BUCKET, 1, 0); break;
		case BEETROOT_SOUP: *it = ItemInstance(Item::bowl); break;
		}
		return *it;
	}
	UseAnim::UseAnimation getUseAnimation() { return id == MILK ? UseAnim::drink : UseAnim::eat; }
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		if (id == MILK || id == GOLDEN_APPLE) { player->startUsingItem(*it, getUseDuration(it)); return it; }
		return FoodItem::use(it, level, player);
	}
};

/// Carrots and potatoes are their own seed
class SeedFood: public FoodItem
{
	int crop;
public:
	SeedFood(int id, int food, float sat, int crop): FoodItem(id, food, false, sat), crop(crop) {}
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float, float, float) {
		if (face != 1 || level->getTile(x, y, z) != Tile::farmland->id || !level->isEmptyTile(x, y + 1, z)) return false;
		level->setTile(x, y + 1, z, crop);
		it->count--;
		return true;
	}
};

class XpBottleItem: public Item
{
public:
	XpBottleItem(int id): Item(id) {}
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		if (!player->abilities.instabuild) it->count--;
		level->playSound(player, "random.bow", 0.5f, 0.5f);
		level->addEntity(new ThrownXpBottle(level, player));
		return it;
	}
};

class EnchantedBookItem: public Item
{
public:
	EnchantedBookItem(int id): Item(id) { maxStackSize = 1; }
};

/// The cake and the cauldron put down their own block
class BlockItem: public TilePlanterItem
{
public:
	BlockItem(int id, int tile, int stack): TilePlanterItem(id, Tile::tiles[tile]) { maxStackSize = stack; }
};

static Item* put(Item* it, int icon, int category) { it->setIcon(icon)->setCategory(category)->setDescriptionId("java"); it->setMaxDamage(0); return it; }

void JavaItems::init() {
	const int BUILD = ItemCategory::Structures, TOOLS = ItemCategory::Tools, FOOD = ItemCategory::FoodArmor, DECO = ItemCategory::Decorations;
	#define ID(n) ((n) - 256)
	put(new EffectFood(ID(GOLDEN_APPLE), 4, 1.2f), I_apple_golden, FOOD);
	put(new BucketItem(ID(BUCKET), 0), I_bucket_empty, TOOLS);
	put(new BucketItem(ID(WATER_BUCKET), Tile::water->id), I_bucket_water, TOOLS);
	put(new BucketItem(ID(LAVA_BUCKET), Tile::lava->id), I_bucket_lava, TOOLS);
	put(new EffectFood(ID(MILK), 0, 0), I_bucket_milk, FOOD)->setMaxStackSize(1);
	put(new BlockItem(ID(CAKE_ITEM), CAKE, 1), I_cake, FOOD);
	put(new FoodItem(ID(COOKIE), 2, false, 0.1f), I_cookie, FOOD);
	put(new SeedItem(ID(PUMPKIN_SEEDS), PUMPKIN_STEM, Tile::farmland->id), I_seeds_pumpkin, FOOD);
	put(new EffectFood(ID(ROTTEN_FLESH), 4, 0.1f, true), I_rotten_flesh, FOOD);
	put(new SeedItem(ID(WART_ITEM), NETHER_WART, Tile::hellSand->id), I_nether_wart, DECO);
	put(new EffectFood(ID(SPIDER_EYE), 2, 0.8f), I_spider_eye, FOOD);
	put(new Item(ID(FERMENTED_EYE)), I_spider_eye_fermented, DECO);
	put(new BlockItem(ID(CAULDRON_ITEM), CAULDRON, 64), I_cauldron, DECO);
	put(new Item(ID(GLISTERING_MELON)), I_melon_speckled, DECO);
	put(new XpBottleItem(ID(XP_BOTTLE)), I_experience_bottle, TOOLS);
	put(new Item(ID(EMERALD)), I_emerald, DECO);
	put(new SeedFood(ID(CARROT), 3, 0.6f, CARROTS), I_carrot, FOOD);
	put(new SeedFood(ID(POTATO), 1, 0.3f, POTATOES), I_potato, FOOD);
	put(new FoodItem(ID(BAKED_POTATO), 5, false, 0.6f), I_potato_baked, FOOD);
	put(new EffectFood(ID(POISON_POTATO), 2, 0.3f), I_potato_poisonous, FOOD);
	put(new FoodItem(ID(GOLDEN_CARROT), 6, false, 1.2f), I_carrot_golden, FOOD);
	put(new FoodItem(ID(PUMPKIN_PIE), 8, false, 0.3f), I_pumpkin_pie, FOOD);
	put(new EnchantedBookItem(ID(ENCHANTED_BOOK)), I_book_enchanted, TOOLS);
	put(new Item(ID(PRISMARINE_SHARD)), I_prismarine_shard, DECO);
	put(new Item(ID(PRISMARINE_CRYSTALS)), I_prismarine_crystals, DECO);
	put(new FoodItem(ID(MUTTON), 2, true, 0.3f), I_mutton_raw, FOOD);
	put(new FoodItem(ID(COOKED_MUTTON), 6, true, 0.8f), I_mutton_cooked, FOOD);
	put(new FoodItem(ID(BEETROOT), 1, false, 0.6f), I_beetroot, FOOD);
	put(new SeedItem(ID(BEETROOT_SEEDS), BEETROOTS, Tile::farmland->id), I_beetroot_seeds, FOOD);
	put(new EffectFood(ID(BEETROOT_SOUP), 6, 0.6f), I_beetroot_soup, FOOD)->setMaxStackSize(1);
	put(new Item(ID(IRON_NUGGET)), I_iron_nugget, DECO);
	initMore();
	initLast();
	for (int i = 0; i < 5; ++i) {
		static const int ICON[5] = { I_door_spruce, I_door_birch, I_door_jungle, I_door_acacia, I_door_dark_oak };
		put(new DoorItem(ID(DOOR_ITEM + i), Material::wood, DOOR_SPRUCE + i), ICON[i], BUILD);
	}
}

static bool silky(int t) {
	if (t == 130 || t == INFESTED) return true;
	switch (t) {
	case 20: case 102: case 95: case 160: case 169: case 47: case 82: case 89: case 103: case 79: case 80: case 174: return true;
	case 1: case 2: case 110: case 14: case 15: case 16: case 21: case 56: case 73: case 74: case 129: case 153: case 99: case 100: case 18: case 161: return true;
	}
	return false;
}

void JavaItems::harvest(Level* level, Player* player, const ItemInstance& tool, int t, int data, int x, int y, int z) {
	Tile* tile = Tile::tiles[t];
	const bool magic = !tool.isNull() && tool.id != ENCHANTED_BOOK;
	Random& r = level->random;
	if (magic && silky(t) && tool.enchant(Enchant::SILK_TOUCH)) {
		const int id = t == 74 ? 73 : t;
		int aux = Item::items[id]->isStackedByData() ? data : 0;
		if (t == 18 || t == 161) aux &= 3;
		tile->popResource(level, x, y, z, ItemInstance(id, 1, aux));
		return;
	}
	tile->playerDestroy(level, player, x, y, z, data);
	const int fortune = magic ? tool.enchant(Enchant::FORTUNE) : 0;
	int xp = 0;
	switch (t) {
	case 16: xp = r.nextInt(3); break;
	case 56: case 129: xp = 3 + r.nextInt(5); break;
	case 21: case 153: xp = 2 + r.nextInt(4); break;
	case 73: case 74: xp = 1 + r.nextInt(5); break;
	}
	if (fortune) switch (t) {
	case 16: case 56: case 129: case 21: case 153:
		for (int n = r.nextInt(fortune + 2) - 1; n > 0; --n) tile->spawnResources(level, x, y, z, data, 1);
		break;
	case 73: case 74: for (int n = r.nextInt(fortune + 1); n > 0; --n) tile->popResource(level, x, y, z, ItemInstance(REDSTONE, 1, 0)); break;
	case 89: for (int n = r.nextInt(fortune + 1); n > 0; --n) tile->popResource(level, x, y, z, ItemInstance(Item::yellowDust)); break;
	case 103: for (int n = r.nextInt(fortune + 1); n > 0; --n) tile->popResource(level, x, y, z, ItemInstance(Item::melon)); break;
	case CARROTS: case POTATOES: case 59: case BEETROOTS:
		if (data >= (t == BEETROOTS ? 3 : 7))
			for (int i = 0; i < fortune; ++i) if (r.nextInt(7) < 4) tile->popResource(level, x, y, z, ItemInstance(t == CARROTS ? CARROT : t == POTATOES ? POTATO : t == 59 ? 295 : BEETROOT_SEEDS, 1, 0));
		break;
	}
	if (xp) ExperienceOrb::spawn(level, x + 0.5f, y + 0.5f, z + 0.5f, xp);
}

bool JavaItems::isNew(int id, int aux) {
	if (id >= 256) { const Item* it = Item::items[id]; return it && ((Item*)it)->getIcon(0) >= 256; }
	switch (id) {
	case 1: case 3: case 5: case 12: case 38: case 159: case 6: case 17: case 18: return aux != 0 && id != 6 && id != 17 && id != 18;
	case 98: return aux == 3;
	}
	return Tile::tiles[id] && Tile::tiles[id]->getName().find("java") != std::string::npos;
}

void JavaItems::creative(std::vector<ItemInstance>& out) {
	static const short LIST[] = { GOLDEN_APPLE, BUCKET, WATER_BUCKET, LAVA_BUCKET, MILK, CAKE_ITEM, COOKIE, PUMPKIN_PIE, CARROT, GOLDEN_CARROT, POTATO, BAKED_POTATO, POISON_POTATO, BEETROOT, BEETROOT_SOUP,
		BEETROOT_SEEDS, PUMPKIN_SEEDS, WART_ITEM, MUTTON, COOKED_MUTTON, ROTTEN_FLESH, SPIDER_EYE, FERMENTED_EYE, GLISTERING_MELON, XP_BOTTLE, EMERALD, IRON_NUGGET, PRISMARINE_SHARD, PRISMARINE_CRYSTALS,
		// the rest of the game's own tools, armour and things, which this list never had
		256, 257, 258, 277, 278, 279, 276, 293, 262, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307, 308, 309, 310, 311, 312, 313, 314, 315, 316, 317,
		260, 297, 319, 320, 363, 364, 365, 366, 360, 263, 264, 265, 266, 280, 287, 288, 289, 318, 334, 336, 337, 339, 340, 341, 348, 353, 352, 369, 370, 371, 377, 378, 405, 406, 359, 345, 347, 330, 332, 344 };
	for (unsigned i = 0; i < sizeof(LIST) / sizeof(LIST[0]); ++i) if (Item::items[LIST[i]]) out.push_back(ItemInstance(LIST[i], 1, 0));
	out.push_back(ItemInstance(GOLDEN_APPLE, 1, 1));
	creativeMore(out);
	creativeLast(out);
	for (int k = 1; k < Enchant::KINDS; ++k) {
		ItemInstance book(ENCHANTED_BOOK, 1, 0);
		book.setEnchant(k, Enchant::maxLevel(k));
		out.push_back(book);
	}
}
