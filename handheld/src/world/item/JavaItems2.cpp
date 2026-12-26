#include "JavaItems.h"
#include "Item.h"
#include "ItemCategory.h"
#include "FoodItem.h"
#include "../Facing.h"
#include "TilePlanterItem.h"
#include "../entity/JavaMobs.h"
#include "../entity/MobFactory.h"
#include "../entity/Vehicles.h"
#include "../entity/player/Player.h"
#include "../entity/player/Inventory.h"
#include "../entity/projectile/ThrownPotion.h"
#include "../level/Level.h"
#include "../level/MobSpawner.h"
#include "../level/material/Material.h"
#include "../level/tile/JavaTiles.h"
#include "../level/tile/Redstone.h"
#include "../level/tile/entity/JavaTileEntity.h"
#include "../phys/HitResult.h"
#include "../../client/sound/SoundEngine.h"
#include "../../util/Mth.h"

using namespace JavaId;
using namespace JavaTex;

static HitResult looksAt(Level* level, Player* player, bool liquid) {
	const float pitch = player->xRot * Mth::DEGRAD, yaw = player->yRot * Mth::DEGRAD, r = 5;
	return level->clip(Vec3(player->x, player->y, player->z), Vec3(player->x - Mth::sin(yaw) * Mth::cos(pitch) * r, player->y - Mth::sin(pitch) * r, player->z + Mth::cos(yaw) * Mth::cos(pitch) * r), liquid);
}
static void spend(Player* player, ItemInstance* it) { if (!player->abilities.instabuild) it->count--; }

/// The fifteen different liquids, in the order the sheet has them
int JavaItems::potionIcon(int form, int potion) {
	static const unsigned char LIQUID[] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 3, 4, 4, 5, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 10, 11, 11, 11, 12, 12, 12, 13, 13, 14 };
	const int k = potion >= 0 && potion < (int)sizeof(LIQUID) ? LIQUID[potion] : 0;
	return (form == 0 ? I_potion_0 : form == 1 ? I_splash_0 : form == 2 ? I_lingering_0 : I_tipped_0) + k;
}

class PotionItem: public Item
{
	int form;
public:
	PotionItem(int id, int form): Item(id), form(form) { maxStackSize = form == 3 ? 64 : 1; }
	int getIcon(int aux) { return JavaItems::potionIcon(form, aux); }
	bool isStackedByData() { return true; }
	int getUseDuration(ItemInstance*) { return 32; }
	UseAnim::UseAnimation getUseAnimation() { return form == 0 ? UseAnim::drink : UseAnim::none; }
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		if (form == 0) player->startUsingItem(*it, 32);
		else if (form < 3) {
			level->playSound(player, form == 1 ? "entity.splash_potion.throw" : "entity.lingeringpotion.throw", 0.5f, 0.4f / (level->random.nextFloat() * 0.4f + 0.8f));
			if (!level->isClientSide) level->addEntity(new ThrownPotion(level, player, it->getAuxValue(), form == 2));
			spend(player, it);
		}
		return it;
	}
	ItemInstance useTimeDepleted(ItemInstance* it, Level* level, Player* player) {
		Potion::apply(it->getAuxValue(), player, player, 1);
		if (!player->abilities.instabuild) *it = ItemInstance(374, 1, 0);
		return *it;
	}
};

class BottleItem: public Item
{
public:
	BottleItem(): Item(374 - 256) {}
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		EntityList near;
		level->getEntitiesOfType(EntityTypes::IdPotionCloud, player->bb.grow(5, 2, 5), near);
		for (unsigned i = 0; i < near.size(); ++i) { // some of the dragon's breath
			PotionCloud* c = (PotionCloud*)near[i];
			if (!c->breath || c->distanceTo(player) > c->radius + 2) continue;
			c->radius -= 0.5f;
			level->playSound(player, "item.bottle.fill_dragonbreath", 1, 1);
			JavaItems::swap(player, it, 437);
			return it;
		}
		const HitResult hit = looksAt(level, player, true);
		if (!hit.isHit() || hit.type != TILE) return it;
		const int t = level->getTile(hit.x, hit.y, hit.z);
		if (t == CAULDRON) {
			const int d = level->getData(hit.x, hit.y, hit.z);
			if (!(d & 3)) return it;
			level->setData(hit.x, hit.y, hit.z, d - 1);
			level->setTilesDirty(hit.x, hit.y, hit.z, hit.x, hit.y, hit.z);
		} else if (level->getMaterial(hit.x, hit.y, hit.z) != Material::water) return it;
		level->playSound(player, "item.bottle.fill", 1, 1);
		JavaItems::swap(player, it, 373);
		return it;
	}
};

Mob* JavaItems::hatch(Level* level, int type, float x, float y, float z) {
	if (level->isClientSide) return NULL;
	Mob* m = MobFactory::CreateMob(type, level);
	if (!m) return NULL;
	if (m->getEntityTypeId() == MobTypes::Wither) ((JavaMob*)m)->passive = true;
	m->moveTo(x, y, z, level->random.nextFloat() * 360, 0);
	level->addEntity(m);
	m->playAmbientSound();
	return m;
}

class SpawnEggItem: public Item
{
public:
	SpawnEggItem(): Item(SPAWN_EGG - 256) {}
	bool isStackedByData() { return true; }
	int getIcon(int aux) { return I_egg_0 + EGG[aux & 63]; }
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float, float, float) {
		if (level->getTile(x, y, z) == SPAWNER) { if (Tile::tiles[SPAWNER]->use(level, x, y, z, player)) { spend(player, it); return true; } }
		x += Facing::STEP_X[face]; y += Facing::STEP_Y[face]; z += Facing::STEP_Z[face];
		if (!JavaItems::hatch(level, it->getAuxValue(), x + 0.5f, (float)y, z + 0.5f)) return false;
		spend(player, it);
		return true;
	}
};

class BoatItem: public Item
{
	int wood;
public:
	BoatItem(int id, int wood): Item(id), wood(wood) { maxStackSize = 1; }
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		const HitResult hit = looksAt(level, player, true);
		if (!hit.isHit() || hit.type != TILE || level->isClientSide) return it;
		const bool water = level->getMaterial(hit.x, hit.y, hit.z)->isLiquid();
		Boat* b = new Boat(level, wood);
		b->moveTo(hit.x + 0.5f, water ? hit.y + 0.9f : hit.y + 1.0f, hit.z + 0.5f, player->yRot, 0);
		b->yRotO = b->yRot;
		if (!level->getCubes(b, b->bb).empty()) { delete b; return it; }
		level->addEntity(b);
		spend(player, it);
		return it;
	}
};

class MinecartItem: public Item
{
	int load;
public:
	MinecartItem(int id, int load): Item(id), load(load) { maxStackSize = 1; }
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int, float, float, float) {
		const int t = level->getTile(x, y, z);
		if (t != RAIL && t != POWERED_RAIL && t != DETECTOR_RAIL && t != ACTIVATOR_RAIL) return false;
		if (!level->isClientSide) { Minecart* c = new Minecart(level, load); c->moveTo(x + 0.5f, y + 0.5f, z + 0.5f, 0, 0); level->addEntity(c); }
		spend(player, it);
		return true;
	}
};

class RodItem: public Item
{
public:
	RodItem(): Item(346 - 256) { maxStackSize = 1; setMaxDamage(64); }
	bool isHandEquipped() const { return true; }
	bool isMirroredArt() const { return true; }
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		if (level->isClientSide) return it;
		EntityList hooks;
		level->getEntitiesOfType(EntityTypes::IdFishingHook, player->bb.grow(40, 40, 40), hooks);
		for (unsigned i = 0; i < hooks.size(); ++i) {
			FishingHook* h = (FishingHook*)hooks[i];
			if (h->owner() != player || h->removed) continue;
			const int wear = h->reel(player);
			if (!player->abilities.instabuild) it->hurt(wear);
			player->swing();
			return it;
		}
		level->playSound(player, "entity.bobber.throw", 0.5f, 0.4f / (level->random.nextFloat() * 0.4f + 0.8f));
		level->addEntity(new FishingHook(level, player));
		player->swing();
		return it;
	}
};

class CarrotStickItem: public Item { public: CarrotStickItem(): Item(398 - 256) { maxStackSize = 1; setMaxDamage(25); } };

class FireChargeItem: public Item
{
public:
	FireChargeItem(): Item(FIRE_CHARGE - 256) {}
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float, float, float) {
		x += Facing::STEP_X[face]; y += Facing::STEP_Y[face]; z += Facing::STEP_Z[face];
		if (!level->isEmptyTile(x, y, z)) return false;
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "item.firecharge.use", 1, 1);
		level->setTile(x, y, z, 51);
		spend(player, it);
		return true;
	}
};

class SkullItem: public Item
{
public:
	SkullItem(): Item(SKULL_ITEM - 256) {}
	bool isStackedByData() { return true; }
	int getIcon(int aux) { return I_skull_0 + (aux < 5 ? aux : 0); }
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float, float, float) {
		if (face == 0) return false;
		if (level->getTile(x, y, z) != Tile::topSnow->id) { x += Facing::STEP_X[face]; y += Facing::STEP_Y[face]; z += Facing::STEP_Z[face]; }
		if (!level->isEmptyTile(x, y, z) && level->getTile(x, y, z) != Tile::topSnow->id) return false;
		const int kind = it->getAuxValue();
		level->setTileAndData(x, y, z, SKULL, face);
		if (JavaTileEntity* e = JavaBoxes::java(level, x, y, z)) { e->v[0] = kind; e->v[1] = Mth::floor(player->yRot * 16 / 360 + 0.5f) & 15; e->setChanged(); }
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.stone.place", 1, 0.8f);
		spend(player, it);
		if (kind == 1) JavaTiles::buildWither(level, x, y, z);
		return true;
	}
};

/// Fish by data value; the others have only one kind
class FishItem: public FoodItem
{
	bool cooked;
public:
	FishItem(int id, bool cooked): FoodItem(id, cooked ? 5 : 2, false, cooked ? 0.6f : 0.1f), cooked(cooked) {}
	bool isStackedByData() { return true; }
	int getIcon(int aux) { return cooked ? (aux == 1 ? I_fish_salmon_cooked : I_fish_cod_cooked) : aux == 1 ? I_fish_salmon_raw : aux == 2 ? I_fish_clownfish_raw : aux == 3 ? I_fish_pufferfish_raw : I_fish_cod_raw; }
	ItemInstance useTimeDepleted(ItemInstance* it, Level* level, Player* player) {
		if (!cooked && it->getAuxValue() == 3) { player->addEffect(MobEffect::POISON, 1200, 4); player->addEffect(MobEffect::HUNGER, 300, 3); player->addEffect(MobEffect::NAUSEA, 300, 2); }
		return FoodItem::useTimeDepleted(it, level, player);
	}
};

class ChorusFruitItem: public FoodItem
{
public:
	ChorusFruitItem(): FoodItem(CHORUS_FRUIT - 256, 4, false, 0.3f) { setCanAlwaysEat(); }
	ItemInstance useTimeDepleted(ItemInstance* it, Level* level, Player* player) {
		FoodItem::useTimeDepleted(it, level, player);
		for (int i = 0; i < 16; ++i) {
			const int x = Mth::floor(player->x + (level->random.nextFloat() - 0.5f) * 16), z = Mth::floor(player->z + (level->random.nextFloat() - 0.5f) * 16);
			int y = Mth::clamp(Mth::floor(player->y) + level->random.nextInt(16) - 8, 1, 125);
			while (y > 1 && !level->isSolidBlockingTile(x, y - 1, z)) --y;
			if (y <= 1 || level->getTile(x, y, z) || level->getTile(x, y + 1, z)) continue;
			player->moveTo(x + 0.5f, y + player->heightOffset, z + 0.5f, player->yRot, player->xRot);
			level->playSound(player, "item.chorus_fruit.teleport", 1, 1);
			break;
		}
		return *it;
	}
};

class RecordItem: public Item
{
public:
	RecordItem(int id): Item(id) { maxStackSize = 1; }
	bool useOn(ItemInstance*, Player* player, Level* level, int x, int y, int z, int, float, float, float) { return level->getTile(x, y, z) == JUKEBOX && level->getData(x, y, z) == 0 && Tile::tiles[JUKEBOX]->use(level, x, y, z, player); }
};

const char* JavaItems::recordName(int id) {
	static const char* const N[] = { "13", "cat", "blocks", "chirp", "far", "mall", "mellohi", "stal", "strad", "ward", "11", "wait" };
	return id >= RECORD_13 && id < RECORD_13 + 12 ? N[id - RECORD_13] : "";
}

class PlaceItem: public TilePlanterItem { public: PlaceItem(int id, int tile): TilePlanterItem(id, Tile::tiles[tile]) {} };

static Item* put(Item* it, int icon, int category, bool wears = false) { it->setIcon(icon)->setCategory(category)->setDescriptionId("java"); if (!wears) it->setMaxDamage(0); return it; }

void JavaItems::initMore() {
	const int TOOLS = ItemCategory::Tools, FOOD = ItemCategory::FoodArmor, DECO = ItemCategory::Decorations;
	#define ID(n) ((n) - 256)
	Redstone::initItems();
	put(new PotionItem(ID(373), 0), I_potion_0, TOOLS);
	put(new PotionItem(ID(438), 1), I_splash_0, TOOLS);
	put(new PotionItem(ID(441), 2), I_lingering_0, TOOLS);
	put(new PotionItem(ID(440), 3), I_tipped_0, TOOLS);
	put(new BottleItem(), I_potion_bottle_empty, TOOLS);
	put(new SpawnEggItem(), I_egg_0, DECO);
	static const int BOATS[] = { I_oak_boat, I_spruce_boat, I_birch_boat, I_jungle_boat, I_acacia_boat, I_dark_oak_boat };
	for (int i = 0; i < 6; ++i) put(new BoatItem(ID(i ? 443 + i : 333), i), BOATS[i], TOOLS);
	put(new MinecartItem(ID(328), Minecart::EMPTY), I_minecart_normal, TOOLS);
	put(new MinecartItem(ID(342), Minecart::CHEST), I_minecart_chest, TOOLS);
	put(new MinecartItem(ID(343), Minecart::FURNACE), I_minecart_furnace, TOOLS);
	put(new MinecartItem(ID(407), Minecart::TNT), I_minecart_tnt, TOOLS);
	put(new MinecartItem(ID(408), Minecart::HOPPER), I_minecart_hopper, TOOLS);
	put(new RodItem(), I_fishing_rod_uncast, TOOLS, true);
	put(new CarrotStickItem(), I_carrot_on_a_stick, TOOLS, true);
	put(new Item(ID(329)), I_saddle, TOOLS)->setMaxStackSize(1);
	put(new FireChargeItem(), I_fireball, TOOLS);
	put(new SkullItem(), I_skull_0, DECO);
	put(new FishItem(ID(349), false), I_fish_cod_raw, FOOD);
	put(new FishItem(ID(350), true), I_fish_cod_cooked, FOOD);
	put(new FoodItem(ID(411), 3, true, 0.3f), I_rabbit_raw, FOOD);
	put(new FoodItem(ID(412), 5, true, 0.6f), I_rabbit_cooked, FOOD);
	put(new FoodItem(ID(413), 10, false, 0.6f), I_rabbit_stew, FOOD)->setMaxStackSize(1);
	put(new Item(ID(414)), I_rabbit_foot, DECO);
	put(new Item(ID(415)), I_rabbit_hide, DECO);
	put(new Item(ID(399)), I_nether_star, DECO);
	put(new Item(ID(437)), I_dragon_breath, DECO);
	put(new Item(ID(449)), I_totem, TOOLS)->setMaxStackSize(1);
	put(new Item(ID(450)), I_shulker_shell, DECO);
	put(new ChorusFruitItem(), I_chorus_fruit, FOOD);
	put(new Item(ID(433)), I_chorus_fruit_popped, DECO);
	put(new PlaceItem(ID(REPEATER_ITEM), REPEATER_OFF), I_repeater, DECO);
	put(new PlaceItem(ID(COMPARATOR_ITEM), COMPARATOR), I_comparator, DECO);
	put(new PlaceItem(ID(BREWING_ITEM), BREWING_STAND), I_brewing_stand, DECO);
	put(new PlaceItem(ID(FLOWER_POT_ITEM), FLOWER_POT), I_flower_pot, DECO);
	for (int i = 0; i < 12; ++i) put(new RecordItem(ID(RECORD_13 + i)), I_record_13 + i, DECO);
}

void JavaItems::creativeMore(std::vector<ItemInstance>& out) {
	static const short LIST[] = { 374, 333, 444, 445, 446, 447, 448, 328, 342, 343, 407, 408, 346, 398, 329, FIRE_CHARGE, 449, 350, 411, 412, 413, 432, 433, 414, 415, 399, 437, 450 };
	for (unsigned i = 0; i < sizeof(LIST) / sizeof(LIST[0]); ++i) out.push_back(ItemInstance(LIST[i], 1, 0));
	for (int i = 0; i < 4; ++i) out.push_back(ItemInstance(349, 1, i));
	for (int i = 0; i < 5; ++i) out.push_back(ItemInstance(SKULL_ITEM, 1, i));
	for (int i = 0; i < 12; ++i) out.push_back(ItemInstance(RECORD_13 + i, 1, 0));
	static const short FORMS[] = { 373, 438, 441, 440 };
	for (int f = 0; f < 4; ++f) for (int p = f == 3 ? 4 : 0; p < Potion::COUNT; ++p) out.push_back(ItemInstance(FORMS[f], 1, p));
	for (int t = 10; t < 60; ++t) if (t != MobTypes::Giant && t != MobTypes::EnderDragon && (t < 14 || (t >= 32 && t < 41) || MobKind::get(t))) out.push_back(ItemInstance(SPAWN_EGG, 1, t));
}

std::string JavaItems::potionName(int id, int aux) {
	const Potion& p = Potion::get(aux);
	const bool plain = aux < 4;
	std::string n = plain ? p.name : id == 440 ? std::string("Arrow of ") + p.name : std::string("Potion of ") + p.name;
	if (id == 440 && plain) n = "Tipped Arrow";
	return id == 438 ? "Splash " + n : id == 441 ? "Lingering " + n : n;
}

std::vector<std::string> JavaItems::potionLines(int id, int aux) {
	std::vector<std::string> out;
	const Potion& p = Potion::get(aux);
	for (int i = 0; i < 2 && p.fx[i].id; ++i) {
		std::string s = MobEffect::kind(p.fx[i].id).name;
		if (p.fx[i].level == 2) s += " II";
		if (p.fx[i].ticks > 20) { char t[16]; const int sec = p.fx[i].ticks / 20 / (id == 440 ? 8 : id == 441 ? 4 : 1); sprintf(t, " (%d:%02d)", sec / 60, sec % 60); s += t; }
		out.push_back((MobEffect::kind(p.fx[i].id).bad ? "\1" : "") + s);
	}
	if (out.empty()) { out.push_back("No Effects"); return out; }
	// what it does to you, in figures
	bool any = false;
	for (int i = 0; i < 2 && p.fx[i].id; ++i) {
		const int lv = p.fx[i].level < 1 ? 1 : p.fx[i].level;
		char t[40];
		switch (p.fx[i].id) {
			case MobEffect::SPEED: sprintf(t, "\3+%d%% Speed", 20 * lv); break;
			case MobEffect::SLOWNESS: sprintf(t, "\1-%d%% Speed", 15 * lv); break;
			case MobEffect::STRENGTH: sprintf(t, "\3+%d Attack Damage", 3 * lv); break;
			case MobEffect::WEAKNESS: sprintf(t, "\1-%d Attack Damage", 4 * lv); break;
			default: continue;
		}
		if (!any) { out.push_back(""); out.push_back("\2When Applied:"); any = true; }
		out.push_back(t);
	}
	return out;
}
