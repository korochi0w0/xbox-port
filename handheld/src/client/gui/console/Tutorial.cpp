#include "Tutorial.h"
#include "ConsoleGui.h"
#include "../../Minecraft.h"
#include "../../player/LocalPlayer.h"
#include "../../player/input/IMoveInput.h"
#include "../../../world/entity/player/Inventory.h"
#include "../../../world/item/Item.h"
#include "../../../world/level/Level.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../util/Mth.h"
#include "../../../world/level/tile/JavaTiles.h"

const char* const Tutorial::WORLD = "Tutorial";
const int Tutorial::SEED = 3;

enum Step { NONE, LOOK, MOVE, JUMP, LOGS, PLANKS, TABLE, PLACE, PICKAXE, STONE, SWORD, FOOD, NIGHT, STEPS };

static const struct { const char *title, *text; } STEP[STEPS] = {
	{ "", "" },
	{ "Look", "Use {RS} to look around." },
	{ "Walk", "Use {LS} to walk. Push it forward twice to sprint." },
	{ "Jump", "Press {A} to jump." },
	{ "Wood", "Point at a tree trunk and hold {RT} until it breaks. Collect 3 blocks of wood." },
	{ "Planks", "Press {X} to open crafting and turn the wood into planks." },
	{ "Crafting Table", "Make a crafting table out of 4 planks." },
	{ "Place It", "Pick the table with {W} and {K} and put it down with {LT}." },
	{ "Pickaxe", "Craft sticks from planks. Then point at the table, press {LT} and make a wooden pickaxe." },
	{ "Stone", "Hold the pickaxe and mine 8 stone. Dig down in steps, never straight down!" },
	{ "Sword", "Monsters come out at night. Use the crafting table to make a sword." },
	{ "Food", "Sprinting makes you hungry. Hit a cow, pig or chicken with {RT} and take the meat." },
	{ "All Done!", "Hold {LT} to eat when hungry. Build a shelter before dark. This world is yours now." },
};

static bool s_seen[256];
static int s_look, s_lookTicks, s_card, s_cardData, s_cardTicks;
static ConsoleGui::Page s_page;

static int s_ticks = 0, s_shown = 0;
static bool s_done;
static float s_x, s_z, s_yRot, s_turned, s_walked;

static int count(Minecraft* mc, int id) {
	int n = 0;
	Inventory* inv = mc->player->inventory;
	for (int i = 0; i < inv->getContainerSize(); ++i) {
		const ItemInstance* it = inv->getItem(i);
		if (it && !it->isNull() && it->id == id) n += it->count;
	}
	return n;
}

static bool done(Minecraft* mc, int step) {
	const int planks = count(mc, Tile::wood->id), table = count(mc, Tile::workBench->id);
	const int logs = count(mc, Tile::treeTrunk->id) + count(mc, Tile::log2->id);
	switch (step) {
	case LOOK: return s_turned > 120;
	case MOVE: return s_walked > 8;
	case JUMP: return mc->player->input->jumping;
	case LOGS: return logs >= 3 || planks || table;
	case PLANKS: return planks || table;
	case TABLE: return table > 0;
	case PLACE: return table == 0;
	case PICKAXE: return count(mc, Item::pickAxe_wood->id) || count(mc, Item::pickAxe_stone->id);
	case STONE: return count(mc, Tile::stoneBrick->id) >= 8;
	case SWORD: return count(mc, Item::sword_wood->id) || count(mc, Item::sword_stone->id);
	case FOOD: return count(mc, Item::beef_raw->id) || count(mc, Item::porkChop_raw->id) || count(mc, Item::chicken_raw->id);
	case NIGHT: return s_ticks > 20 * 20;
	}
	return false;
}

bool Tutorial::off = false;

void Tutorial::tick(Minecraft* mc) {
	if (!mc->level || !mc->player) { s_shown = 0; s_cardTicks = 0; return; }
	lookTick(mc);
	LevelData* data = mc->level->getLevelData();
	const int step = data->getTutorialStep();
	const LocalPlayer* p = mc->player;
	if (step != s_shown) { s_shown = step; s_ticks = 0; s_done = false; s_turned = s_walked = 0; s_x = p->x; s_z = p->z; s_yRot = p->yRot; }
	if (step == NONE || step >= STEPS) return;
	s_turned += Mth::abs(p->yRot - s_yRot);
	s_walked += Mth::abs(p->x - s_x) + Mth::abs(p->z - s_z);
	s_x = p->x; s_z = p->z; s_yRot = p->yRot;
	s_done = s_done || done(mc, step);
	if (++s_ticks < 40 || !s_done) return; // long enough to be read
	data->setTutorialStep(step + 1 == STEPS ? NONE : step + 1);
	ConsoleGui::click(mc);
}

void Tutorial::lookTick(Minecraft* mc) {
	if (s_cardTicks > 0) --s_cardTicks;
	if (off || !mc->options.showHints || mc->screen || mc->hitResult.type != TILE) { s_look = 0; return; }
	const HitResult& h = mc->hitResult;
	const int t = mc->level->getTile(h.x, h.y, h.z);
	if (t != s_look) { s_look = t; s_lookTicks = 0; return; }
	if (++s_lookTicks < 8 || t <= 0 || s_seen[t]) return;
	s_seen[t] = true;
	s_card = t; s_cardData = mc->level->getData(h.x, h.y, h.z); s_cardTicks = 20 * 6;
	const ItemInstance it = JavaTiles::itemOf(s_card, s_cardData);
	s_page.set(mc, it.isNull() ? "" : ConsoleGui::describe(it), 130);
	if (it.isNull()) s_cardTicks = 0;
}

bool Tutorial::lookRender(Minecraft* mc, int screenWidth) {
	if (off || s_cardTicks <= 0) return false;
	const ItemInstance it = JavaTiles::itemOf(s_card, s_cardData);
	const bool words = !s_page.lines.empty() && !s_page.lines[0].empty();
	const int w = 144, h = 12 + 10 + (words ? s_page.lines.size() * 11 + 2 : 3) + 23, x = screenWidth - w - ConsoleGui::safeX(screenWidth), y = ConsoleGui::safeY(mc->guiHeight()) + 4;
	ConsoleGui::slate(x, y, w, h);
	ConsoleGui::text(mc, it.getName(), x + 7, y + 7, 0xffffffff);
	if (words) s_page.draw(mc, x + 7, y + 19, 200, 0);
	ConsoleGui::slots(mc, x + w / 2 - 9, y + h - 24, 1, 1);
	ConsoleGui::item(mc, &it, x + w / 2 - 8.0f, y + h - 23.0f);
	return true;
}

void Tutorial::render(Minecraft* mc, int screenWidth) {
	if (off) return;
	const int step = mc->level->getLevelData()->getTutorialStep();
	if (step == NONE || step >= STEPS) { lookRender(mc, screenWidth); return; }
	static ConsoleGui::Page page;
	static int shown = 0;
	const int w = 144;
	if (shown != step) { shown = step; page.set(mc, STEP[step].text, w - 14); }
	const int h = 25 + page.lines.size() * 11, x = screenWidth - w - ConsoleGui::safeX(screenWidth), y = ConsoleGui::safeY(mc->guiHeight()) + 4;
	ConsoleGui::slate(x, y, w, h);
	ConsoleGui::text(mc, STEP[step].title, x + 7, y + 7, 0xffffff55);
	page.draw(mc, x + 7, y + 20, 200, 0);
}
