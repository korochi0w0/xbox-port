#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__JavaTiles_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__JavaTiles_H__

// Blocks of Java 1.12.2 that this version never had, with Java's ids and data values.
// Pictures, names and recipes come out of the Java jar: project/xbox/tools_import_content.py

#include "Tile.h"
#include "JavaTextures.h"

namespace JavaId {
	enum {
		SPONGE = 19, PUMPKIN = 86, LIT_PUMPKIN = 91, CAKE = 92, STAINED_GLASS = 95, IRON_BARS = 101, PUMPKIN_STEM = 104, NETHER_WART = 115,
		ENCHANTING_TABLE = 116, CAULDRON = 118, WOOD_SLAB2 = 125, WOOD_SLAB = 126, EMERALD_ORE = 129, EMERALD_BLOCK = 133,
		STAIRS_SPRUCE = 134, STAIRS_BIRCH = 135, STAIRS_JUNGLE = 136, WALL = 139, CARROTS = 141, POTATOES = 142, ANVIL = 145, REDSTONE_BLOCK = 152,
		STAINED_PANE = 160, STAIRS_ACACIA = 163, STAIRS_DARK_OAK = 164, SLIME = 165, PRISMARINE = 168, SEA_LANTERN = 169, HAY = 170, CARPET = 171,
		COAL_BLOCK = 173, PACKED_ICE = 174, DOUBLE_PLANT = 175, RED_SANDSTONE = 179, STAIRS_RED_SANDSTONE = 180, RED_SAND_SLAB2 = 181, RED_SAND_SLAB = 182,
		GATE_SPRUCE = 183, FENCE_SPRUCE = 188, DOOR_SPRUCE = 193, DOOR_BIRCH, DOOR_JUNGLE, DOOR_ACACIA, DOOR_DARK_OAK,
		PURPUR = 201, PURPUR_PILLAR = 202, STAIRS_PURPUR = 203, PURPUR_SLAB2 = 204, PURPUR_SLAB = 205, END_BRICKS = 206, BEETROOTS = 207,
		MAGMA = 213, WART_BLOCK = 214, RED_NETHER_BRICK = 215, BONE_BLOCK = 216, CONCRETE = 251, CONCRETE_POWDER = 252,

		DISPENSER = 23, NOTE_BLOCK = 25, POWERED_RAIL = 27, DETECTOR_RAIL = 28, STICKY_PISTON = 29, PISTON = 33, PISTON_HEAD = 34, SPAWNER = 52, WIRE = 55,
		RAIL = 66, LEVER = 69, STONE_PLATE = 70, WOOD_PLATE = 72, TORCH_OFF = 75, TORCH_ON = 76, STONE_BUTTON = 77, JUKEBOX = 84, REPEATER_OFF = 93, REPEATER_ON = 94,
		INFESTED = 97, BREWING_STAND = 117, LAMP = 123, LAMP_ON = 124, COCOA = 127, ENDER_CHEST = 130, BEACON = 138, FLOWER_POT = 140, WOOD_BUTTON = 143, SKULL = 144,
		TRAPPED_CHEST = 146, GOLD_PLATE = 147, IRON_PLATE = 148, COMPARATOR = 149, DAYLIGHT = 151, HOPPER = 154, ACTIVATOR_RAIL = 157, DROPPER = 158, IRON_TRAPDOOR = 167,
		DAYLIGHT_INVERTED = 178, END_ROD = 198, CHORUS_PLANT = 199, CHORUS_FLOWER = 200, GRASS_PATH = 208, END_GATEWAY = 209, FROSTED_ICE = 212, OBSERVER = 218, SHULKER_BOX = 229, GLAZED = 235,

		TRIPWIRE_HOOK = 131, TRIPWIRE = 132, COMMAND = 137, BARRIER = 166, BANNER = 176, WALL_BANNER = 177, COMMAND_REPEAT = 210, COMMAND_CHAIN = 211,
		STRUCTURE_VOID = 217, STRUCTURE = 239, // Java's 255 is something else here

		REPEATER_ITEM = 356, BREWING_ITEM = 379, SPAWN_EGG = 383, FIRE_CHARGE = 385, FLOWER_POT_ITEM = 390, SKULL_ITEM = 397, COMPARATOR_ITEM = 404, CHORUS_FRUIT = 432,
		RECORD_13 = 500, // the twelve discs; Java's 2256 on are out of reach here

		GOLDEN_APPLE = 322, BUCKET = 325, WATER_BUCKET, LAVA_BUCKET, REDSTONE = 331, MILK = 335, CAKE_ITEM = 354, COOKIE = 357, PUMPKIN_SEEDS = 361,
		ROTTEN_FLESH = 367, WART_ITEM = 372, SPIDER_EYE = 375, FERMENTED_EYE, CAULDRON_ITEM = 380, GLISTERING_MELON = 382, XP_BOTTLE = 384, EMERALD = 388,
		CARROT = 391, POTATO, BAKED_POTATO, POISON_POTATO, GOLDEN_CARROT = 396, PUMPKIN_PIE = 400, ENCHANTED_BOOK = 403, PRISMARINE_SHARD = 409,
		PRISMARINE_CRYSTALS, MUTTON = 423, COOKED_MUTTON, DOOR_ITEM = 427, BEETROOT = 434, BEETROOT_SEEDS, BEETROOT_SOUP, IRON_NUGGET = 452
	};
}

namespace JavaTiles {
	void init();        // after the game's own tiles
	void initItems();   // after the game's own items
	/// Every new block and variant, for the creative inventory
	void creative(std::vector<ItemInstance>& out);
	void initMore();    // redstone and the rest: Redstone.cpp, JavaTiles2.cpp
	void creativeMore(std::vector<ItemInstance>& out);
	void initLast();    // banners, tripwire, command blocks: JavaTiles3.cpp
	void creativeLast(std::vector<ItemInstance>& out);
	/// After a pumpkin or a skull was put down
	void buildGolem(Level* level, int x, int y, int z);
	void buildWither(Level* level, int x, int y, int z);
	/// Farmland stays farmland under these
	bool isCrop(int id);
	int shulkerDye(int data);
	/// What you would hold to put such a block down; a null item for water, fire and the like
	ItemInstance itemOf(int tile, int data);
}

/// A block of several boxes. The renderer, collision and the pointer all go through select().
class BoxTile: public Tile
{
public:
	static const int SHAPE_BOXES = 30;
	BoxTile(int id, int tex, const Material* material): Tile(id, tex, material), box(0) {}
	/// A plant that stands in it: its picture, or -1
	virtual int cross(LevelSource* level, int x, int y, int z, int data) { return -1; }
	/// Sets the shape to box i, false when there are no more. level is NULL for an item.
	virtual bool select(LevelSource* level, int x, int y, int z, int data, int i) = 0;
	/// One of the models in client/renderer/JavaModels.h that is drawn instead of the boxes, or -1; how it's turned, in quarters: over, then around
	enum { MODEL_REPEATER = 0, MODEL_COMPARATOR = 8, MODEL_LEVER = 12, MODEL_HOOK = 14 };
	virtual int model(int data, int& over, int& around) { return -1; }
	int getRenderShape() { return SHAPE_BOXES; }
	int getRenderLayer() { return Tile::RENDERLAYER_ALPHATEST; }
	bool isSolidRender() { return false; }
	bool isCubeShaped() { return false; }
	void updateShape(LevelSource* level, int x, int y, int z);
	void addAABBs(Level* level, int x, int y, int z, const AABB* area, std::vector<AABB>& boxes);
protected:
	void part(int i, float x0, float y0, float z0, float x1, float y1, float z1) { box = i; setShape(x0 / 16, y0 / 16, z0 / 16, x1 / 16, y1 / 16, z1 / 16); }
	int box;
};
#endif
