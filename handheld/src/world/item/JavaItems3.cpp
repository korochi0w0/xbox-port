#include "JavaItems.h"
#include "Item.h"
#include "ItemCategory.h"
#include "../Direction.h"
#include "../Facing.h"
#include "BedItem.h"
#include "../entity/MoreThings.h"
#include "../entity/Vehicles.h"
#include "../entity/animal/Pig.h"
#include "../entity/boss/EnderDragon.h"
#include "../entity/player/Player.h"
#include "../entity/player/Inventory.h"
#include "../level/Level.h"
#include "../level/MapStore.h"
#include "../level/dimension/Dimension.h"
#include "../level/levelgen/StructureBuilder.h"
#include "../level/tile/JavaTiles.h"
#include "../level/tile/entity/JavaTileEntity.h"
#include "../../client/sound/SoundEngine.h"
#include "../../util/Mth.h"

using namespace JavaId;
using namespace JavaTex;

static void spend(Player* player, ItemInstance* it) { if (!player->abilities.instabuild) it->count--; }
static void step(int& x, int& y, int& z, int face) { x += Facing::STEP_X[face]; y += Facing::STEP_Y[face]; z += Facing::STEP_Z[face]; }

/// Something with sixteen colours
class DyedItem: public Item
{
	int first;
public:
	DyedItem(int id, int first): Item(id), first(first) {}
	bool isStackedByData() { return true; }
	int getIcon(int aux) { return first + (aux & 15); }
};

class ColouredBedItem: public BedItem
{
public:
	ColouredBedItem(): BedItem(355 - 256) { maxStackSize = 1; }
	bool isStackedByData() { return true; }
	int getIcon(int aux) { return I_beditem_0 + (aux & 15); }
};

class EmptyMapItem: public Item
{
public:
	EmptyMapItem(): Item(395 - 256) {}
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		const int n = MapStore::create(level, player);
		if (n < 0) return it;
		spend(player, it);
		ItemInstance map(358, 1, n);
		if (it->count <= 0) *it = map; // the hand is free again
		else if (!player->inventory->add(&map)) player->drop(new ItemInstance(map), false);
		return it;
	}
};

class MapItem: public Item
{
public:
	MapItem(): Item(358 - 256) {}
	bool isStackedByData() { return true; }
};

/// A book to write in, and one that is signed
class PageItem: public Item
{
public:
	PageItem(int id): Item(id) { maxStackSize = 1; }
	ItemInstance* use(ItemInstance* it, Level*, Player* player) { player->openBook(); return it; }
};

class KnowledgeItem: public Item
{
public:
	KnowledgeItem(): Item(453 - 256) { maxStackSize = 1; }
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) { player->displayClientMessage("You already know every recipe"); spend(player, it); return it; }
};

class FrameItem: public Item
{
public:
	FrameItem(): Item(389 - 256) {}
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float, float, float) {
		if (face < 2) return false;
		ItemFrame* f = new ItemFrame(level, x, y, z, Direction::FACING_DIRECTION[face]);
		if (!f->survives()) { delete f; return false; }
		level->addEntity(f);
		level->playSound(f, "entity.itemframe.place", 1, 1);
		spend(player, it);
		return true;
	}
};

class StandItem: public Item
{
public:
	StandItem(): Item(416 - 256) { maxStackSize = 16; }
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float, float, float) {
		if (face == 0) return false;
		step(x, y, z, face);
		ArmorStand* s = new ArmorStand(level);
		s->moveTo(x + 0.5f, (float)y, z + 0.5f, Mth::floor((player->yRot - 180 + 22.5f) / 45) * 45.0f, 0);
		if (!level->getCubes(s, s->bb).empty() || !level->isUnobstructed(s->bb)) { delete s; return false; }
		level->addEntity(s);
		level->playSound(s, "entity.armorstand.place", 0.75f, 0.8f);
		spend(player, it);
		return true;
	}
};

class LeadItem: public Item
{
public:
	LeadItem(): Item(420 - 256) {}
	bool useOn(ItemInstance*, Player* player, Level* level, int x, int y, int z, int, float, float, float) { return LeashKnot::tie(player, level, x, y, z); }
};

/// aux: see Firework::set
class RocketItem: public Item
{
public:
	RocketItem(): Item(401 - 256) {}
	bool isStackedByData() { return true; }
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float cx, float cy, float cz) {
		if (player->gliding) return false;
		Firework* f = new Firework(level);
		f->moveTo(x + cx + Facing::STEP_X[face] * 0.15f, y + cy + Facing::STEP_Y[face] * 0.15f, z + cz + Facing::STEP_Z[face] * 0.15f, 0, 0);
		f->set(it->getAuxValue(), NULL);
		level->addEntity(f);
		spend(player, it);
		return true;
	}
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		if (!player->gliding) return it;
		Firework* f = new Firework(level);
		f->moveTo(player->x, player->bb.y0, player->z, 0, 0);
		f->set(it->getAuxValue(), player);
		level->addEntity(f);
		spend(player, it);
		return it;
	}
};

class CommandCartItem: public Item
{
public:
	CommandCartItem(): Item(422 - 256) { maxStackSize = 1; }
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int, float, float, float) {
		const int t = level->getTile(x, y, z);
		if (t != RAIL && t != POWERED_RAIL && t != DETECTOR_RAIL && t != ACTIVATOR_RAIL) return false;
		Minecart* c = new Minecart(level, Minecart::COMMANDS);
		c->moveTo(x + 0.5f, y + 0.5f, z + 0.5f, 0, 0);
		level->addEntity(c);
		spend(player, it);
		return true;
	}
};

class BannerItem: public DyedItem
{
public:
	BannerItem(): DyedItem(425 - 256, I_banner_0) { maxStackSize = 16; }
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float, float, float) {
		if (face == 0 || !level->getMaterial(x, y, z)->isSolid()) return false;
		step(x, y, z, face);
		if (!level->isEmptyTile(x, y, z)) return false;
		const int turn = Mth::floor((player->yRot + 180) * 16 / 360 + 0.5f) & 15;
		level->setTileAndData(x, y, z, face == 1 ? BANNER : WALL_BANNER, face == 1 ? turn : face);
		if (JavaTileEntity* e = JavaBoxes::java(level, x, y, z)) { e->v[0] = it->getAuxValue() & 15; e->v[1] = turn; e->words = it->text; e->setChanged(); }
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.wood.place", 1, 0.8f);
		spend(player, it);
		return true;
	}
	ItemInstance* use(ItemInstance* it, Level*, Player* player) { player->openBanner(); return it; }
};

class CrystalItem: public Item
{
public:
	CrystalItem(): Item(426 - 256) {}
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int, float, float, float) {
		const int t = level->getTile(x, y, z);
		if ((t != Tile::obsidian->id && t != Tile::unbreakable->id) || !level->isEmptyTile(x, y + 1, z) || !level->isEmptyTile(x, y + 2, z)) return false;
		if (!level->getEntities(NULL, AABB((float)x, y + 1.0f, (float)z, x + 1.0f, y + 3.0f, z + 1.0f)).empty()) return false;
		EnderCrystal* c = new EnderCrystal(level);
		c->moveTo(x + 0.5f, y + 1.0f, z + 0.5f, 0, 0);
		level->addEntity(c);
		spend(player, it);
		if (level->dimension->id == Dimension::END) StructureBuilder::callDragon(level);
		return true;
	}
};

class ShieldItem: public Item
{
public:
	ShieldItem(): Item(442 - 256) { maxStackSize = 1; setMaxDamage(336); }
	int getUseDuration(ItemInstance*) { return 72000; }
	UseAnim::UseAnimation getUseAnimation() { return UseAnim::block; }
	ItemInstance* use(ItemInstance* it, Level*, Player* player) { player->startUsingItem(*it, 72000); return it; }
};

class ElytraItem: public Item
{
public:
	ElytraItem(): Item(443 - 256) { maxStackSize = 1; setMaxDamage(432); }
	int getIcon(int aux) { return aux >= 431 ? I_broken_elytra : I_elytra; }
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		if (player->getArmor(1)) return it;
		player->setArmor(1, it);
		it->count = 0;
		level->playSound(player, "item.armor.equip_elytra", 1, 1);
		return it;
	}
};

/// String on the ground is tripwire
class StringItem: public Item
{
public:
	StringItem(): Item(287 - 256) {}
	bool useOn(ItemInstance* it, Player* player, Level* level, int x, int y, int z, int face, float, float, float) {
		step(x, y, z, face);
		if (!level->isEmptyTile(x, y, z)) return false;
		level->setTile(x, y, z, TRIPWIRE);
		spend(player, it);
		return true;
	}
};

/// Gives the pig under you a push
class CarrotRod: public Item
{
public:
	CarrotRod(): Item(398 - 256) { maxStackSize = 1; setMaxDamage(25); }
	bool isHandEquipped() const { return true; }
	bool isMirroredArt() const { return true; }
	ItemInstance* use(ItemInstance* it, Level* level, Player* player) {
		Entity* e = player->vehicleId ? level->getEntity(player->vehicleId) : NULL;
		if (!e || !e->isEntityType(MobTypes::Pig) || ((Pig*)e)->boost > 0) return it;
		((Pig*)e)->boost = 60 + level->random.nextInt(40);
		if (!player->abilities.instabuild) it->hurt(1);
		return it;
	}
};

static Item* put(Item* it, int icon, int category, bool wears = false) { it->setIcon(icon)->setCategory(category)->setDescriptionId("java"); if (!wears) it->setMaxDamage(0); return it; }

void JavaItems::initLast() {
	const int TOOLS = ItemCategory::Tools, DECO = ItemCategory::Decorations;
	#define ID(n) ((n) - 256)
	Item::bed = put(new ColouredBedItem(), I_beditem_0, DECO);
	const int stringIcon = Item::string->getIcon(0);
	Item::string = (new StringItem())->setIcon(stringIcon)->setCategory(DECO)->setDescriptionId("string");
	put(new EmptyMapItem(), I_map_empty, TOOLS);
	put(new MapItem(), I_map_filled, TOOLS);
	put(new PageItem(ID(386)), I_book_writable, TOOLS);
	put(new PageItem(ID(387)), I_book_written, TOOLS);
	put(new FrameItem(), I_item_frame, DECO);
	put(new RocketItem(), I_fireworks, DECO);
	put(new DyedItem(ID(402), I_charge_0), I_charge_0, DECO);
	put(new StandItem(), I_wooden_armorstand, DECO);
	put(new Item(ID(417)), I_iron_horse_armor, TOOLS)->setMaxStackSize(1);
	put(new Item(ID(418)), I_gold_horse_armor, TOOLS)->setMaxStackSize(1);
	put(new Item(ID(419)), I_diamond_horse_armor, TOOLS)->setMaxStackSize(1);
	put(new LeadItem(), I_lead, TOOLS);
	put(new Item(ID(421)), I_name_tag, TOOLS);
	put(new CommandCartItem(), I_minecart_command_block, TOOLS);
	put(new BannerItem(), I_banner_0, DECO);
	put(new CrystalItem(), I_end_crystal, DECO);
	put(new Item(ID(439)), I_spectral_arrow, TOOLS);
	put(new ShieldItem(), I_shieldicon, TOOLS, true);
	put(new ElytraItem(), I_elytra, TOOLS, true);
	put(new KnowledgeItem(), I_knowledge_book, TOOLS);
	put(new CarrotRod(), I_carrot_on_a_stick, TOOLS, true);
}

void JavaItems::creativeLast(std::vector<ItemInstance>& out) {
	static const short LIST[] = { 395, 386, 389, 416, 417, 418, 419, 420, 421, 422, 426, 439, 442, 443, 453 };
	for (unsigned i = 0; i < sizeof(LIST) / sizeof(LIST[0]); ++i) out.push_back(ItemInstance(LIST[i], 1, 0));
	for (int c = 0; c < 16; ++c) out.push_back(ItemInstance(355, 1, c));
	for (int c = 0; c < 16; ++c) out.push_back(ItemInstance(425, 1, c));
	for (int f = 1; f < 4; ++f) out.push_back(ItemInstance(401, 1, f));
	static const unsigned char SHOW[] = { 14, 4 | 16, 11 | 32, 5 | 48, 2 | 64, 1, 3 | 16, 10 | 32, 0 | 64 };
	for (unsigned i = 0; i < sizeof(SHOW); ++i) out.push_back(ItemInstance(401, 1, 2 | (SHOW[i] + 1) << 2));
	for (int c = 0; c < 16; ++c) out.push_back(ItemInstance(402, 1, c));
}

static const char* const FIRE_COLOURS[16] = { "White", "Orange", "Magenta", "Light Blue", "Yellow", "Lime", "Pink", "Gray", "Light Gray", "Cyan", "Purple", "Blue", "Brown", "Green", "Red", "Black" };
static const char* const FIRE_SHAPES[5] = { "Small Ball", "Large Ball", "Star-shaped", "Creeper-shaped", "Burst" };
static std::string star(int s) { return std::string(FIRE_COLOURS[s & 15]) + " " + FIRE_SHAPES[Mth::Min(s >> 4 & 7, 4)]; }

std::vector<std::string> JavaItems::moreLines(const ItemInstance& it) {
	std::vector<std::string> out;
	const int a = it.getAuxValue();
	if (it.id == 401) { char s[32]; sprintf(s, "Flight Duration: %d", Mth::Max(1, a & 3)); out.push_back(s); if (a >> 2) out.push_back(star((a >> 2) - 1)); }
	if (it.id == 402) out.push_back(star(a));
	if (it.id == 387) out.push_back("Signed");
	if (it.id == 425) { const std::string p = it.note(); for (unsigned i = 0; i + 1 < p.size() && i < 12; i += 2) out.push_back(patternName(p[i], p[i + 1])); }
	return out;
}

// Java's thirty-eight, by the name of their picture, with what they are called
static const char* const PATTERNS[][2] = {
	{ "square_bottom_left", "Base Dexter Canton" }, { "square_bottom_right", "Base Sinister Canton" }, { "square_top_left", "Chief Dexter Canton" }, { "square_top_right", "Chief Sinister Canton" },
	{ "stripe_bottom", "Base Fess" }, { "stripe_top", "Chief Fess" }, { "stripe_left", "Pale Dexter" }, { "stripe_right", "Pale Sinister" }, { "stripe_center", "Pale" }, { "stripe_middle", "Fess" },
	{ "stripe_downright", "Bend" }, { "stripe_downleft", "Bend Sinister" }, { "small_stripes", "Paly" }, { "cross", "Saltire" }, { "straight_cross", "Cross" }, { "triangle_bottom", "Chevron" }, { "triangle_top", "Inverted Chevron" },
	{ "triangles_bottom", "Base Indented" }, { "triangles_top", "Chief Indented" }, { "diagonal_left", "Per Bend Sinister" }, { "diagonal_up_right", "Per Bend" }, { "diagonal_up_left", "Per Bend Inverted" }, { "diagonal_right", "Per Bend Sinister Inverted" },
	{ "circle", "Roundel" }, { "rhombus", "Lozenge" }, { "half_vertical", "Per Pale" }, { "half_horizontal", "Per Fess" }, { "half_vertical_right", "Per Pale Inverted" }, { "half_horizontal_bottom", "Per Fess Inverted" },
	{ "border", "Bordure" }, { "gradient", "Gradient" }, { "gradient_up", "Base Gradient" }, { "bricks", "Field Masoned" }, { "curly_border", "Bordure Indented" }, { "creeper", "Creeper Charge" }, { "skull", "Skull Charge" }, { "flower", "Flower Charge" }, { "mojang", "Thing" } };

int JavaItems::patternCount() { return sizeof(PATTERNS) / sizeof(PATTERNS[0]); }
const char* JavaItems::patternFile(char p) { const int i = p - 'A'; return PATTERNS[i >= 0 && i < patternCount() ? i : 0][0]; }
int JavaItems::patternColor(char c) { return c >= 'a' ? c - 'a' + 10 : c - '0'; }
std::string JavaItems::patternName(char p, char c) { const int i = p - 'A'; return std::string(FIRE_COLOURS[patternColor(c) & 15]) + " " + PATTERNS[i >= 0 && i < patternCount() ? i : 0][1]; }
int JavaItems::dye(int c) { static const int C[] = { 0xF9FFFE, 0xF9801D, 0xC74EBD, 0x3AB3DA, 0xFED83D, 0x80C71F, 0xF38BAA, 0x474F52, 0x9D9D97, 0x169C9C, 0x8932B8, 0x3C44AA, 0x835432, 0x5E7C16, 0xB02E26, 0x1D1D21 }; return C[c & 15]; }
