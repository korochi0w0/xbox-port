#include "MenuScreens.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../renderer/Textures.h"
#include "../../../util/Mth.h"

using namespace ConsoleGui;

enum Picture { NONE, HUD_BAR, CREATIVE_MENU, INVENTORY, CHEST, CRAFTING, FURNACE, DISPENSER, BREWING, ENCHANTING, ANVIL, TRADING, HOPPER, PHOTO };
struct Topic { const char *name, *text; int picture; const char* photo; };

/// {A} and the like become pictures of the buttons, | starts a new line
static const Topic TOPICS[] = {
	{ "What's New", "New in this version:||- The game runs smoother, most of all when you walk into new land.|- A bigger Nether with new Fortresses, and a bigger End with islands and cities all around.|- Eyes of Ender stand in their frames. Portals and lava move. Lava lights up caves.|- Fire works like in Java Edition: it climbs, jumps and eats what it burns. Rain puts it out.|- Flint and Steel lights fires. Lava, lightning and Ghasts do too.|- Particles from Java Edition: splashes, drips, magic, sparks and dust.|- Fall onto an enemy for a critical hit.|- Nether Portals of any size up to 21 blocks.|- Slime bounces, Magma burns, Vines grow.|- The Ender Dragon spits its breath. Catch some in a Glass Bottle.", NONE, 0 },
	{ "Basics", "Minecraft is a game about placing blocks to build anything you can imagine. At night monsters come out, so build a shelter before that happens.||Use {RS} to look around.||Use {LS} to move around.||Press {A} to jump.||Push {LS} forward twice quickly to sprint. While you hold it forward you go on sprinting, until your food runs low.||Hold {RT} to mine and chop with your hand or what you are holding. Some blocks need the right tool.||Press {LT} to use what you hold, or to put a block down.||Press {B} to drop what you hold, or hold it to drop the whole stack.||Click {RSC} to sneak. You don't fall off edges then.", NONE, 0 },
	{ "HUD", "The HUD shows how you are doing: your health, your air when you are under water, and your hunger.||The green bar is your experience, with the level above it. Armor shows over your health.||Hunger goes down when you sprint, jump and fight. Eat to fill it. With a full bar your health comes back by itself; with an empty one you starve.||{W} and {K} choose what you hold.", HUD_BAR, 0 },
	{ "Creative Mode", "The creative menu has every block and item. Things don't run out when you place or use them, and nothing can hurt you.||Press {X} to open it. {W} and {K} change the page.||{A} takes one, {Y} a full stack, and {X} clears the bar at the bottom.||To fly, press {A} twice quickly. Hold {A} to go up and {RSC} to go down, or use {PAD}. Press {A} twice again to stop.", CREATIVE_MENU, 0 },
	{ "Inventory", "Press {Y} to view your inventory.||This screen shows what you can hold and everything else you carry. Your armor is here too, and the slot for your other hand.||Move the pointer with {LS}. {A} picks up what is under it, {X} picks up half.||Put a stack down with {A}, or one at a time with {X}.||Move the pointer off the side with a stack and press {A} to throw it out.||{Y} sends a thing straight to where it belongs.", INVENTORY, 0 },
	{ "Chests", "Once you have made a Chest you can put it down and use it with {LT} to keep things in.||What is in a Chest stays there until you take it out. Its lid needs room above it.||An Ender Chest shows the same things wherever it stands.||A Shulker Box opens to the side it was placed against.", CHEST, 0 },
	{ "Crafting", "Press {X} to open crafting. It shows what can be made, sorted by kind.||{W} and {K} change the kind, {LS} picks the thing, and {A} makes it. What you are missing is shown in red.||In your hand you can make small things. A Crafting Table, used with {LT}, makes everything.", CRAFTING, 0 },
	{ "Furnace", "A Furnace changes things by heating them: ore into iron, sand into glass, raw meat into food.||Put the fuel at the bottom and what is to be heated at the top. The result comes out at the right.||Coal, charcoal, wood and a bucket of lava all burn.||Smelting gives experience when you take the result.", FURNACE, 0 },
	{ "Dispenser", "A Dispenser shoots out what is inside when it gets a Redstone signal.||Arrows, eggs, snowballs, potions and fire charges are fired. Water and lava are poured. Most other things just drop out.||Which one comes out is a matter of chance.", DISPENSER, 0 },
	{ "Brewing", "Potions are made in a Brewing Stand from Glass Bottles filled with water. Blaze Powder is its fuel.||Nearly every potion starts with Nether Wart. That gives an Awkward Potion; add one more ingredient to give it an effect:||Sugar - Swiftness|Magma Cream - Fire Resistance|Blaze Powder - Strength|Ghast Tear - Regeneration|Glistering Melon - Healing|Spider Eye - Poison|Golden Carrot - Night Vision|Pufferfish - Water Breathing|Rabbit's Foot - Leaping||Redstone makes it last, Glowstone makes it stronger, a Fermented Spider Eye turns it bad, Gunpowder makes it a splash potion.", BREWING, 0 },
	{ "Enchantment", "Experience from mining, smelting, breeding and killing monsters can be spent on enchantments.||Put a tool, weapon, armor or book on an Enchanting Table with Lapis Lazuli, then choose one of the three offers. The number is the level you need.||Bookshelves around the table, one block away from it, make better offers: fifteen for the best.", ENCHANTING, 0 },
	{ "Anvil", "An Anvil repairs things, puts two of a kind together, adds enchanted books and gives new names.||Put the thing in the first slot and what is used up in the second. The price in levels is shown below.||An Anvil wears out, and hurts when it falls on something.", ANVIL, 0 },
	{ "Farming Animals", "Fence animals in to keep them in one place. A Lead ties one to you or to a fence.||Cows give milk to a bucket, and Mooshrooms stew to a bowl. Shears take the wool from a Sheep without harming it; dye it to change the color.||Chickens lay eggs every few minutes. A saddled Pig follows a Carrot on a Stick.", PHOTO, "farm" },
	{ "Breeding Animals", "Feed two animals of a kind what they like, and they will have a baby.||Wheat: Cows, Sheep, Mooshrooms|Carrots: Pigs, Rabbits|Seeds: Chickens|Meat: tame Wolves|Fish: tame Ocelots|Hay: Llamas|Golden Apples or Golden Carrots: Horses||Bones tame a Wolf, raw fish an Ocelot. A tame one sits when you use {LT} on it.", PHOTO, "breeding" },
	{ "Trading", "Villagers live in villages and trade for Emeralds. What they offer goes by their job.||Use {LT} on one, choose an offer and press {A}. Offers you can't pay are red.||Trading more opens new offers.", TRADING, 0 },
	{ "Horses", "Horses and Donkeys live on plains and in savannas. Get on one with an empty hand and hold on: after a few tries it is tame.||With a Saddle you can steer it. Horses can wear armor, Donkeys and Mules can carry a Chest.||Llamas are tamed the same way and carry Chests too.", PHOTO, "horses" },
	{ "Beacons", "A Beacon sends a beam into the sky and gives a power to those near it.||It stands on a pyramid of Iron, Gold, Emerald or Diamond blocks, three by three at the least. A larger one reaches further.||Use {LT} on it to change the power. The center block comes from the Wither.", PHOTO, "beacon" },
	{ "Fireworks", "Firework Rockets are made from Paper and Gunpowder. Use one with {LT} to launch it.||More Gunpowder makes it fly higher.||While you glide with Elytra, a rocket in your hand pushes you forward.", PHOTO, "fireworks" },
	{ "Hoppers", "A Hopper moves things. It picks up what lies on it, takes from a container above, and puts things into the one it points at.||That is the side you placed it against. A Redstone signal stops it.||Under a Furnace it takes out what is done.", HOPPER, 0 },
	{ "Droppers", "A Dropper drops one thing when it gets a Redstone signal. Unlike a Dispenser it never fires or uses it.||If it points at a container, the thing goes in there. A row of them can carry things upward.", DISPENSER, 0 },
	{ "Nether Portal", "A Nether Portal leads to the Nether, a place of fire. One block there is two here, so it is also a short way to far places.||Build a frame of Obsidian four wide and five high. The corners aren't needed. Light the inside with Flint and Steel.||In the Nether, look for a Fortress: Blaze Rods and Nether Wart come from there.", PHOTO, "nether" },
	{ "The End", "The End is reached through a portal in the Stronghold. Throw an Eye of Ender to see which way it lies.||The portal needs an Eye of Ender in each of its twelve frames.||The Ender Dragon lives there. The crystals on the towers heal it, so break them first.", PHOTO, "end" },
	{ "End Cities", "After the Dragon is beaten, look at the edge of the island: a tower stands there with Shulkers in it.||Their bullets make you float. Two of their shells and a Chest make a Shulker Box.||There is treasure at the top, and a pair of Elytra.", PHOTO, "city" },
	{ "Elytra", "Elytra are wings. Wear them in place of a chestplate.||Jump from somewhere high, and press {A} again while you fall to open them. Look down to go faster and up to slow down.||They wear out. Repair them on an Anvil with Leather, or put two together.", PHOTO, "elytra" },
	{ "Command Blocks", "Command Blocks work in Creative Mode. Use {LT} on one to type a line, then power it.||give diamond 3|time set night|weather rain|summon cow|setblock ~ ~2 ~ glass|gamemode 0|tp ~ ~10 ~", NONE, 0 },
	{ "Host and Player Options", "When you make a world, More Options sets how it is made and its rules.||World Options: the seed, how large the biomes are, structures, a bonus chest, a flat world, and whether fire spreads and TNT explodes.||Game Options: whether mobs and blocks drop things and health comes back by itself. With Host Privileges on, also the time of day, the weather, keeping your things when you die, and what mobs may do.||Press {BACK} while you play and choose Host Options to change the rules later.", NONE, 0 },
};
static const int TOPIC_COUNT = sizeof(TOPICS) / sizeof(TOPICS[0]);

void ConsoleHowToList::init() { place((width - 216) / 2, 76, 216, 134); rebuild(); focus = start; }
void ConsoleHowToList::build() { for (int i = 0; i < TOPIC_COUNT; ++i) add(BUTTON, i, TOPICS[i].name); }
void ConsoleHowToList::chosen(int id) { minecraft->setScreen(new ConsoleHowTo(id)); }
void ConsoleHowToList::back() { minecraft->setScreen(new ConsoleHelp()); }
void ConsoleHowToList::drawAround() { logo(minecraft, width / 2, 14); }

void ConsoleHowTo::init() {
	std::string head = TOPICS[page].name;
	for (unsigned i = 0; i < head.size(); ++i) head[i] = toupper(head[i]);
	words.set(minecraft, TOPICS[page].text, TOPICS[page].picture == NONE ? 268 : 136);
	line = fits = 0;
}

void ConsoleHowTo::render(int xm, int ym, float a) {
	if (minecraft->level) rect(0, 0, (float)width, (float)height, 0xa0000000); else panorama(minecraft);
	logo(minecraft, width / 2, 14);
	const Topic& t = TOPICS[page];
	const int o = Mth::Max(0, (width - 320) / 2), x = o + 16, y = 74, w = t.picture == NONE ? 288 : 154, h = 138;
	slate(x, y, w, h);
	std::string head = std::string("How to play : ") + t.name;
	if (font->width(head) > w - 26) head = t.name;
	for (unsigned i = 0; i < head.size(); ++i) head[i] = toupper(head[i]);
	text(minecraft, head, x + 9, y + 8, 0xff20c020);
	fits = words.draw(minecraft, x + 9, y + 24, h - 24 - 13, line);
	more(x + w - 5, y + h - 9, line > 0, line + fits < (int)words.lines.size());
	if (t.picture != NONE) picture(x + w + 6, y, width - o - 16 - (x + w + 6), h);
	int hx = hint(minecraft, safeX(width) + 4, height - 22, KEY_A, "Next Page");
	hx = hint(minecraft, hx, height - 22, KEY_B, "Back");
	hint(minecraft, hx, height - 22, KEY_X, "Previous Page");
}

static void put(Minecraft* mc, int id, int aux, int count, int x, int y) { ItemInstance it(id, count, aux); item(mc, &it, (float)x, (float)y); }

/// The player's own slots with a few things in them, as every such screen has them
static void belongings(Minecraft* mc, int x, int y) {
	static const short A[][3] = { { 4, 0, 32 }, { 5, 0, 17 }, { 0, 0, 0 }, { 107, 0, 2 }, { 0, 0, 0 }, { 0, 0, 0 }, { 262, 0, 64 }, { 280, 0, 10 }, { 47, 0, 3 },
		{ 0, 0, 0 }, { 324, 0, 1 }, { 0, 0, 0 }, { 388, 0, 5 }, { 0, 0, 0 }, { 13, 0, 7 }, { 323, 0, 1 }, { 0, 0, 0 }, { 263, 0, 24 },
		{ 1, 0, 16 }, { 0, 0, 0 }, { 58, 0, 1 }, { 45, 0, 15 }, { 0, 0, 0 }, { 278, 0, 1 }, { 339, 0, 21 }, { 318, 0, 15 }, { 0, 0, 0 },
		{ 276, 0, 1 }, { 261, 0, 1 }, { 262, 0, 64 }, { 259, 0, 1 }, { 347, 0, 1 }, { 359, 0, 1 }, { 279, 0, 1 }, { 346, 0, 1 }, { 345, 0, 1 } };
	for (int i = 0; i < 36; ++i) if (A[i][0]) put(mc, A[i][0], A[i][1], A[i][2], x + i % 9 * 18, y + i / 9 * 18 + (i > 26 ? 4 : 0));
}

void ConsoleHowTo::picture(int x, int y, int w, int h) {
	Minecraft* mc = minecraft;
	const Topic& t = TOPICS[page];
	if (t.picture == PHOTO) {
		slate(x, y, w, w + 4 > h ? h : w + 4);
		icon(mc, (std::string("gui/help/") + t.photo + ".png").c_str(), x + 3.0f, y + 3.0f, w - 6.0f, w - 2.0f, 0, 0, 1, 1);
		return;
	}
	const float k = w / 178.0f;
	glPushMatrix2();
	glTranslatef2((float)x, (float)y, 0);
	glScalef2(k, k, 1);
	switch (t.picture) {
	case HUD_BAR: {
		glScalef2(0.94f, 0.94f, 1);
		glTranslatef2(4, 0, 0);
		slate(-4, 20, 190, 74);
		image(mc, "gui/widgets.png", 0, 62, 0, 0, 182, 22);
		for (int i = 0; i < 9; ++i) { image(mc, "gui/icons.png", 2.0f + i * 8, 40, 16, 0, 9, 9); image(mc, "gui/icons.png", 2.0f + i * 8, 40, i < 7 ? 52 : i == 7 ? 61 : 16, 0, 9, 9); image(mc, "gui/icons.png", 171.0f - i * 8, 40, 16, 27, 9, 9); image(mc, "gui/icons.png", 171.0f - i * 8, 40, i < 8 ? 52 : 61, 27, 9, 9); image(mc, "gui/icons.png", 2.0f + i * 8, 29, i < 5 ? 34 : 16, 9, 9, 9); }
		image(mc, "gui/icons.png", 0, 54, 0, 64, 182, 5); image(mc, "gui/icons.png", 0, 54, 0, 69, 110, 5);
		static const short HELD[9] = { 276, 278, 279, 261, 262, 50, 364, 297, 58 };
		for (int i = 0; i < 9; ++i) put(mc, HELD[i], 0, i == 4 ? 32 : i == 5 ? 16 : i == 6 ? 8 : 1, 3 + i * 20, 65);
		break;
	}
	case CREATIVE_MENU: {
		static const short THINGS[30] = { 1, 2, 3, 4, 12, 24, 45, 49, 98, 121, 17, 5, 35, 41, 42, 57, 133, 22, 152, 173, 14, 15, 16, 56, 129, 73, 21, 153, 87, 112 };
		static const short TABS_[8] = { 5, 321, 331, 280, 260, 278, 373, 327 };
		for (int i = 0; i < 8; ++i) { panel(mc, i * 22, i ? 5 : 0, 23, 30); put(mc, TABS_[i], TABS_[i] == 373 ? 5 : 0, 1, 3 + i * 22, i ? 9 : 6); }
		panel(mc, 0, 24, 178, 130);
		rect(4, 22, 15, 6, 0xffc6c6c6);
		text(mc, "Building Blocks", 89 - mc->font->width("Building Blocks") / 2, 31);
		slots(mc, 8, 42, 9, 5);
		for (int i = 0; i < 30; ++i) put(mc, THINGS[i], 0, 1, 9 + i % 9 * 18, 43 + i / 9 * 18);
		slots(mc, 8, 134, 9, 1);
		break;
	}
	case INVENTORY:
		panel(mc, 0, 0, 178, 178);
		slots(mc, 40, 5, 1, 4, 19);
		slots(mc, 121, 60, 1, 1);
		put(mc, 306, 0, 1, 41, 6); put(mc, 307, 0, 1, 41, 25); put(mc, 442, 0, 1, 122, 61);
		rect(63, 5, 54, 76, 0xff000000);
		doll(mc, mc->options.skinFile(), 90, 78, 66, 20, 0.4f);
		text(mc, "Inventory", 9, 86);
		slots(mc, 8, 97, 9, 3); slots(mc, 8, 155, 9, 1);
		belongings(mc, 9, 98);
		break;
	case CHEST:
		image(mc, "gui/container/generic_54.png", 0, 0, 0, 0, 176, 71); image(mc, "gui/container/generic_54.png", 0, 71, 0, 126, 176, 96);
		text(mc, "Chest", 8, 6); text(mc, "Inventory", 8, 74);
		put(mc, 4, 0, 64, 8, 18); put(mc, 4, 0, 64, 26, 18); put(mc, 263, 0, 40, 62, 18); put(mc, 265, 0, 12, 80, 36); put(mc, 296, 0, 30, 134, 54);
		belongings(mc, 8, 85);
		break;
	case FURNACE:
		image(mc, "gui/container/furnace.png", 0, 0, 0, 0, 176, 166); image(mc, "gui/container/furnace.png", 56, 38, 176, 2, 14, 12); image(mc, "gui/container/furnace.png", 79, 34, 176, 14, 15, 16);
		text(mc, "Furnace", 68, 6); text(mc, "Inventory", 8, 73);
		put(mc, 15, 0, 12, 56, 17); put(mc, 263, 0, 8, 56, 53); put(mc, 265, 0, 4, 116, 35);
		belongings(mc, 8, 84);
		break;
	case DISPENSER:
		image(mc, "gui/container/dispenser.png", 0, 0, 0, 0, 176, 166);
		{ const char* s = t.name[1] == 'r' ? "Dropper" : "Dispenser"; text(mc, s, 88 - mc->font->width(s) / 2, 6); } text(mc, "Inventory", 8, 73);
		put(mc, 262, 0, 64, 62, 17); put(mc, 262, 0, 64, 80, 17); put(mc, 332, 0, 16, 98, 17); put(mc, 326, 0, 1, 80, 53);
		belongings(mc, 8, 84);
		break;
	case BREWING:
		image(mc, "gui/container/brewing_stand.png", 0, 0, 0, 0, 176, 166);
		text(mc, "Brewing Stand", 88 - mc->font->width("Brewing Stand") / 2, 6); text(mc, "Inventory", 8, 73);
		put(mc, 372, 0, 5, 79, 17); put(mc, 377, 0, 3, 17, 17); put(mc, 373, 0, 1, 56, 51); put(mc, 373, 0, 1, 79, 58); put(mc, 373, 0, 1, 102, 51);
		belongings(mc, 8, 84);
		break;
	case ENCHANTING:
		image(mc, "gui/container/enchanting_table.png", 0, 0, 0, 0, 176, 166);
		text(mc, "Enchant", 12, 5); text(mc, "Inventory", 8, 73);
		put(mc, 276, 0, 1, 15, 47); put(mc, 351, 4, 12, 35, 47);
		for (int i = 0; i < 3; ++i) {
			image(mc, "gui/container/enchanting_table.png", 60, 14.0f + i * 19, 0, 166, 108, 19);
			for (int c = 0; c < 9; ++c) rune(mc, 65 + (i * 7 + c * 5) % 26, 80.0f + c * 8, 17.0f + i * 19, 0xff685e4a);
			char s[4]; sprintf(s, "%d", 3 + i * 12); text(mc, s, 166 - mc->font->width(s), 22 + i * 19, 0xff80ff20, true);
		}
		belongings(mc, 8, 84);
		break;
	case ANVIL:
		image(mc, "gui/container/anvil.png", 0, 0, 0, 0, 176, 166); image(mc, "gui/container/anvil.png", 59, 20, 0, 166, 110, 16);
		text(mc, "Repair & Name", 60, 6); text(mc, "Inventory", 8, 73);
		text(mc, "Old Friend", 62, 24, 0xffffffff, true); text(mc, "Cost: 4", 168 - mc->font->width("Cost: 4"), 69, 0xff80ff20, true);
		put(mc, 278, 0, 1, 27, 47); put(mc, 264, 0, 2, 76, 47); put(mc, 278, 0, 1, 134, 47);
		belongings(mc, 8, 84);
		break;
	case HOPPER:
		image(mc, "gui/container/hopper.png", 0, 0, 0, 0, 176, 133);
		text(mc, "Item Hopper", 8, 6); text(mc, "Inventory", 8, 39);
		put(mc, 15, 0, 9, 44, 20); put(mc, 14, 0, 3, 62, 20);
		belongings(mc, 8, 51);
		break;
	case TRADING: {
		panel(mc, 0, 0, 178, 132);
		text(mc, "Farmer offers Bread", 89 - mc->font->width("Farmer offers Bread") / 2, 8);
		slots(mc, 8, 22, 7, 1, 23);
		static const short OUT[5] = { 297, 400, 260, 357, 354 };
		for (int i = 0; i < 5; ++i) put(mc, OUT[i], 0, i ? 1 : 4, 12 + i * 23, 25);
		text(mc, "Required Items", 9, 54); text(mc, "For Trade", 9, 64);
		slots(mc, 8, 76, 1, 1); put(mc, 388, 0, 1, 9, 77); text(mc, "Emerald", 30, 81);
		pointer(mc, 21, 34);
		break;
	}
	case CRAFTING:
		panel(mc, 0, 0, 178, 150);
		text(mc, "Structures", 89 - mc->font->width("Structures") / 2, 8);
		slots(mc, 8, 22, 9, 1);
		{ static const short MAKE[9] = { 5, 280, 58, 54, 61, 85, 324, 53, 50 }; for (int i = 0; i < 9; ++i) put(mc, MAKE[i], 0, 1, 9 + i * 18, 23); }
		highlight(45, 23);
		slots(mc, 14, 62, 3, 3); slots(mc, 100, 80, 1, 1);
		put(mc, 5, 0, 1, 15, 63); put(mc, 5, 0, 1, 33, 63); put(mc, 5, 0, 1, 15, 81); put(mc, 5, 0, 1, 33, 81); put(mc, 58, 0, 1, 101, 81);
		text(mc, "Crafting Table", 74, 62);
		image(mc, "gui/container/furnace.png", 72, 81, 79, 35, 23, 16);
		break;
	}
	glPopMatrix2();
}

bool ConsoleHowTo::padEvent(int e) {
	int step = 0;
	if (e == PAD_A || e == PAD_RIGHT || e == PAD_NEXT) step = 1;
	if (e == PAD_X || e == PAD_LEFT || e == PAD_PREV) step = TOPIC_COUNT - 1;
	if (step) {
		if (TOPICS[page].photo) minecraft->textures->unload(std::string("gui/help/") + TOPICS[page].photo + ".png");
		page = (page + step) % TOPIC_COUNT;
		click(minecraft);
		init();
	}
	if (e == PAD_UP && line > 0) line = Mth::Max(0, line - 3);
	if (e == PAD_DOWN && line + fits < (int)words.lines.size()) line = Mth::Min(line + 3, (int)words.lines.size() - fits);
	if (e == PAD_B) { click(minecraft); minecraft->setScreen(new ConsoleHowToList(page)); }
	return true;
}
