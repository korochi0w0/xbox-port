#include "ContainerScreens.h"
#include "MenuScreens.h"
#include "../../renderer/Textures.h"
#include "../../renderer/entity/ExperienceRenderers.h"
#include "../../../world/entity/ExperienceOrb.h"
#include "../../../world/level/Level.h"
#include "../../../world/item/DyePowderItem.h"
#include "../../../world/item/enchantment/Enchant.h"
#include "../../../world/level/tile/JavaTiles.h"
#include "../../../world/inventory/FillingContainer.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../player/LocalPlayer.h"
#include "../../renderer/gles.h"
#include "../../renderer/entity/EntityRenderDispatcher.h"
#include "../screens/crafting/CraftingFilters.h"
#include "../../../locale/I18n.h"
#include "../../../platform/time.h"
#include <algorithm>
#include <map>
#include "../../../world/entity/player/Inventory.h"
#include "../../../world/inventory/ContainerMenu.h"
#include "../../../world/item/ArmorItem.h"
#include "../../../world/item/ItemCategory.h"
#include "../../../world/item/crafting/Recipes.h"
#include "../../../world/item/crafting/FurnaceRecipes.h"
#include "../../../world/level/tile/entity/ChestTileEntity.h"
#include "../../../world/level/tile/entity/FurnaceTileEntity.h"
#include "../../../world/level/tile/entity/JavaTileEntity.h"
#include "../../../world/entity/JavaMobs.h"
#include "../../../platform/xbox/xbox_pad.h"

using namespace ConsoleGui;
enum { OFF_HAND = 40 };

static bool stacks(const ItemInstance& a, const ItemInstance& b) {
	return a.id == b.id && a.getAuxValue() == b.getAuxValue() && a.isStackable() && b.isStackable() && a.sameEnchants(b);
}

//
// Slots
//
SlotScreen::~SlotScreen() { delete menu; }

void SlotScreen::addInventory(int x, int y) {
	Inventory* inv = minecraft->player->inventory;
	const int base = Inventory::MAX_SELECTION_SIZE;
	for (int i = 0; i < 27; ++i) addSlot(inv, base + 9 + i, x + i % 9 * 18, y + i / 9 * 18, MAIN);
	for (int i = 0; i < 9; ++i) addSlot(inv, base + i, x + i * 18, y + 58, HOTBAR);
	cursor = list.size() - 9 + Mth::clamp(inv->selected, 0, 8);
}

ItemInstance SlotScreen::get(const Slot& s) const {
	if (s.kind == BUTTON) return ItemInstance();
	ItemInstance* i = s.kind == ARMOR && s.index == OFF_HAND ? minecraft->player->offHand() : s.kind == ARMOR ? minecraft->player->getArmor(s.index) : s.box->getItem(s.index);
	ItemInstance out;
	out.setNull();
	if (i && !i->isNull() && i->count > 0) out = *i;
	return out;
}

void SlotScreen::put(const Slot& s, const ItemInstance& item) {
	if (s.kind == BUTTON) return;
	const bool none = item.isNull() || item.count <= 0;
	const ItemInstance before = s.kind == RESULT ? get(s) : ItemInstance();
	ItemInstance copy = item;
	if (none) copy.setNull();
	if (s.kind == ARMOR && s.index == OFF_HAND) minecraft->player->setOffHand(copy);
	else if (s.kind == ARMOR) minecraft->player->setArmor(s.index, none ? NULL : &copy);
	else if (none && s.box == minecraft->player->inventory) minecraft->player->inventory->clearSlot(s.index);
	else s.box->setItem(s.index, &copy);
	if (s.kind == RESULT && before.count > (none ? 0 : item.count)) taken(s, before, before.count - (none ? 0 : item.count));
	changed(s);
}

bool SlotScreen::accepts(const Slot& s, const ItemInstance& item) const {
	switch (s.kind) {
	case RESULT: case BUTTON: return false;
	case ARMOR:  if (s.index == OFF_HAND) return true;
		if (s.index == 1 && item.id == 443) return true; // elytra
		if (s.index == 0 && (item.id == 397 || item.id == 86)) return true;
		return ItemInstance::isArmorItem(&item) && ((ArmorItem*)item.getItem())->slot == s.index;
	case FUEL:   return FurnaceTileEntity::isFuel(item);
	default:     return true;
	}
}

int SlotScreen::limit(const Slot& s, const ItemInstance& item) const { return s.kind == ARMOR && s.index != OFF_HAND ? 1 : item.getMaxStackSize(); }

void SlotScreen::merge(const Slot& s, ItemInstance& item) {
	if (item.isNull() || item.count <= 0 || !accepts(s, item)) return;
	ItemInstance here = get(s);
	const int max = limit(s, item);
	if (here.isNull()) {
		here = item;
		here.count = Mth::Min(item.count, max);
		item.count -= here.count;
	} else if (stacks(here, item) && here.count < max) {
		const int n = Mth::Min(item.count, max - here.count);
		here.count += n;
		item.count -= n;
	} else return;
	put(s, here);
	if (item.count <= 0) item.setNull();
}

void SlotScreen::sendAcross(const Slot& from) {
	ItemInstance item = get(from);
	if (item.isNull() || !mayTake(from)) return;
	if (from.kind == RESULT) {
		// all or nothing: what it cost is paid when it leaves the slot
		if (minecraft->player->inventory->getFreeSlot() < 0) return;
	}
	const bool mine = from.kind == MAIN || from.kind == HOTBAR;
	bool special = false; // somewhere better than the other half of the inventory
	for (unsigned i = 0; i < list.size(); ++i)
		if (list[i].kind != MAIN && list[i].kind != HOTBAR && !(list[i].kind == ARMOR && list[i].index == OFF_HAND && item.id != 442) && accepts(list[i], item) && !(menu == NULL && !get(list[i]).isNull())) special = true;
	for (int pass = 0; pass < 2; ++pass) // top up stacks first, then empty slots
		for (unsigned i = 0; i < list.size(); ++i) {
			const Slot& s = list[i];
			const bool other = s.kind != MAIN && s.kind != HOTBAR;
			const bool want = mine ? (special ? other : s.kind == (from.kind == MAIN ? HOTBAR : MAIN)) : !other;
			if (!want || get(s).isNull() == (pass == 0)) continue;
			if (mine && s.kind == ARMOR && s.index == OFF_HAND && item.id != 442) continue; // only shields go there by themselves
			// a furnace takes fuel in the fuel slot, everything else on top
			if (s.kind == OTHER && furnaceRules() && FurnaceRecipes::getInstance()->getResult(item.id, item.getAuxValue()).isNull()) continue;
			merge(s, item);
		}
	put(from, item);
}

void SlotScreen::move(int dx, int dy) {
	const Slot& from = list[cursor];
	int best = -1, score = 1 << 30;
	for (int pass = 0; pass < 2 && best < 0; ++pass)
		for (unsigned i = 0; i < list.size(); ++i) {
			int x = list[i].x - from.x, y = list[i].y - from.y;
			if (pass == 1) { x += dx * 1000; y += dy * 1000; } // off the edge: wrap round
			const int along = x * dx + y * dy, across = Mth::abs(x * dy) + Mth::abs(y * dx);
			if (along <= 4 || (int)i == cursor) continue;
			const int d = along + across * 3;
			if (d < score) { score = d; best = i; }
		}
	if (best >= 0) cursor = best;
}

bool SlotScreen::padEvent(int e) {
	if (e == PAD_BACK || (e == PAD_NEXT && (g_pad.now & XboxPad::RT))) { telling = !telling; return true; }
	if (held.isNull()) out = 0;
	if (out) { // the stack hangs beside the panel: A lets all of it go, X one
		if (e == PAD_A) throwOut(held.count);
		if (e == PAD_X) throwOut(1);
		if (e == (out < 0 ? PAD_RIGHT : PAD_LEFT) || e == PAD_UP || e == PAD_DOWN) out = 0;
		if (e == PAD_B || e == PAD_START) close();
		return true;
	}
	if (!held.isNull() && (e == PAD_LEFT || e == PAD_RIGHT)) {
		const int dx = e == PAD_LEFT ? -1 : 1, was = cursor;
		move(dx, 0);
		if ((list[cursor].x - list[was].x) * dx <= 0) { cursor = was; out = dx; } // nothing further that way
		return true;
	}
	const Slot s = list[cursor];
	ItemInstance here = get(s);
	if (s.kind == BUTTON && (e == PAD_A || e == PAD_X || e == PAD_Y)) { if (e == PAD_A) pressed(s); return true; }
	if ((e == PAD_A || e == PAD_X || e == PAD_Y) && !here.isNull() && !mayTake(s)) return true;
	switch (e) {
	case PAD_LEFT:  move(-1, 0); return true;
	case PAD_RIGHT: move(1, 0); return true;
	case PAD_UP:    move(0, -1); return true;
	case PAD_DOWN:  move(0, 1); return true;
	case PAD_A:
		if (held.isNull()) {
			if (!here.isNull()) { held = here; here.setNull(); put(s, here); }
		} else if (s.kind == RESULT) {
			if (!here.isNull() && stacks(here, held) && held.count + here.count <= held.getMaxStackSize()) { held.count += here.count; here.setNull(); put(s, here); }
		} else if (here.isNull() || stacks(here, held)) merge(s, held);
		else if (accepts(s, held) && held.count <= limit(s, held)) { put(s, held); held = here; }
		return true;
	case PAD_X:
		if (held.isNull()) {
			if (here.isNull()) return true;
			if (s.kind == RESULT && here.count == 1) { held = here; here.setNull(); put(s, here); return true; }
			held = here;
			held.count = (here.count + 1) / 2;
			here.count -= held.count;
			put(s, here);
		} else {
			ItemInstance one = held;
			one.count = 1;
			merge(s, one);
			if (one.isNull() && --held.count <= 0) held.setNull();
		}
		return true;
	case PAD_Y: if (held.isNull()) sendAcross(s); return true;
	case PAD_B: case PAD_START: close(); return true;
	}
	return false;
}

void SlotScreen::throwOut(int count) {
	ItemInstance* gone = new ItemInstance(held);
	gone->count = Mth::Min(count, held.count);
	if ((held.count -= gone->count) <= 0) { held.setNull(); out = 0; }
	minecraft->player->drop(gone, false);
}

void SlotScreen::close() {
	if (menu) minecraft->player->closeContainer();
	else minecraft->setScreen(NULL);
}

void SlotScreen::removed() {
	if (!held.isNull()) {
		if (!minecraft->player->inventory->add(&held) || held.count > 0) minecraft->player->drop(new ItemInstance(held), false);
		held.setNull();
	}
	if (minecraft->player->containerMenu == menu) minecraft->player->containerMenu = NULL;
	minecraft->gui.inventoryUpdated();
}

void SlotScreen::tick() { if (!minecraft->player->isAlive()) close(); }

void SlotScreen::render(int xm, int ym, float a) {
	drawPanel();
	drawExtra(a);
	for (unsigned i = 0; i < list.size(); ++i) {
		const Slot& s = list[i];
		const ItemInstance it = get(s);
		if (it.isNull() && s.kind == ARMOR && s.index == OFF_HAND) icon(minecraft, "gui/slot_shield.png", (float)s.x, (float)s.y, 16, 16, 0, 0, 1, 1);
		else if (it.isNull() && s.kind == ARMOR) icon(minecraft, "gui/items.png", (float)s.x, (float)s.y, 16, 16, 15 / 16.0f, s.index / 64.0f, 1 / 16.0f, 1 / 64.0f);
		item(minecraft, &it, (float)s.x, (float)s.y);
	}
	const Slot& c = list[cursor];
	const ItemInstance here = get(c);
	if (held.isNull()) out = 0;
	if (out) {
		int edge = c.x;
		for (unsigned i = 0; i < list.size(); ++i) edge = out < 0 ? Mth::Min(edge, list[i].x) : Mth::Max(edge, list[i].x);
		edge = Mth::clamp(edge + out * 40, 8, width - 30);
		glClear(GL_DEPTH_BUFFER_BIT);
		item(minecraft, &held, edge + 5.0f, c.y + 6.0f);
		pointer(minecraft, edge + 8, c.y + 8);
		int hx = hint(minecraft, safeX(width) + 4, height - safeY(height) - 11, KEY_A, "Drop All");
		hx = hint(minecraft, hx, height - safeY(height) - 11, KEY_X, "Drop One");
		hint(minecraft, hx, height - safeY(height) - 11, KEY_B, "Exit");
		return;
	}
	if (c.kind == BUTTON) drawFocus(c);
	else rect((float)c.x, (float)c.y, 16, 16, 0x60ffffff);
	if (!held.isNull()) {
		glClear(GL_DEPTH_BUFFER_BIT);
		item(minecraft, &held, c.x + 5.0f, c.y + 6.0f);
	} else if (!here.isNull()) tooltip(minecraft, here, c.x, c.y, width, height);
	if (c.kind != BUTTON) pointer(minecraft, c.x + 8, c.y + 8);
	if (telling && !here.isNull()) about(minecraft, here, width, height);
	const int y = height - safeY(height) - 11;
	int x = safeX(width) + 4;
	x = hint(minecraft, x, y, KEY_A, c.kind == BUTTON ? buttonName() : held.isNull() ? takeName() : "Place");
	x = hint(minecraft, x, y, KEY_B, "Exit");
	if (c.kind != BUTTON) x = hint(minecraft, x, y, KEY_X, held.isNull() ? "Half" : "Place one");
	if (held.isNull() && c.kind != BUTTON) x = hint(minecraft, x, y, KEY_Y, "Quick Move");
	hint(minecraft, x, y, KEY_RT, "What's This?");
}

void SlotScreen::drawFocus(const Slot& c) {
	const float bx = (float)c.x - 46, by = (float)c.y - 1;
	rect(bx - 1, by - 1, 110, 1, 0xffffffff); rect(bx - 1, by + 19, 110, 1, 0xffffffff);
	rect(bx - 1, by, 1, 19, 0xffffffff); rect(bx + 108, by, 1, 19, 0xffffffff);
}

//
// Inventory
//
void ConsoleInventoryScreen::init() {
	left = (width - 178) / 2; topY = 18;
	list.clear();
	for (int i = 0; i < 4; ++i) addSlot(NULL, i, left + 41, topY + 10 + i * 19, ARMOR);
	addSlot(NULL, OFF_HAND, left + 122, topY + 67, ARMOR);
	addInventory(left + 9, topY + 105);
}

void ConsoleInventoryScreen::drawPanel() {
	panel(minecraft, left, topY, 178, 188);
	slots(minecraft, left + 40, topY + 9, 1, 4, 19);
	slots(minecraft, left + 121, topY + 66, 1, 1);
	// the player stands in a dark frame
	rect(left + 63.0f, topY + 8.0f, 54, 78, 0xff373737);
	rect(left + 64.0f, topY + 9.0f, 53, 77, 0xffffffff);
	rect(left + 64.0f, topY + 9.0f, 52, 76, 0xff000000);
	text(minecraft, "Inventory", left + 9, topY + 93);
	slots(minecraft, left + 8, topY + 104, 9, 3);
	slots(minecraft, left + 8, topY + 162, 9, 1);
}

void ConsoleInventoryScreen::drawExtra(float a) {
	Player* p = minecraft->player;
	const float body = p->yBodyRot, yr = p->yRot, xr = p->xRot, turn = Mth::sin(getTimeS()) * 25;
	glPushMatrix2();
	glTranslatef2(left + 90.0f, topY + 80.0f, 0);
	glScalef2(-34, 34, 34);
	glRotatef2(180, 0, 0, 1);
	p->yBodyRot = p->yRot = turn + 180;
	p->xRot = 0;
	glTranslatef2(0, p->heightOffset, 0);
	EntityRenderDispatcher* rd = EntityRenderDispatcher::getInstance();
	rd->playerRotY = 180;
	glClear(GL_DEPTH_BUFFER_BIT);
	rd->render(p, 0, 0, 0, 0, 1);
	glPopMatrix2();
	p->yBodyRot = body; p->yRot = yr; p->xRot = xr;
	glClear(GL_DEPTH_BUFFER_BIT);
}

bool ConsoleInventoryScreen::padEvent(int e) {
	if (e == PAD_PREV) { minecraft->setScreen(new ConsoleCraftingScreen(ConsoleCraftingScreen::HAND)); return true; }
	return SlotScreen::padEvent(e);
}

//
// Chest and furnace
//
ConsoleChestScreen::ConsoleChestScreen(ChestTileEntity* c): chest(c), half(c->other()), opened(false) {
	if (half && !c->isFirst()) std::swap(chest, half);
	menu = new ContainerMenu(chest, chest->runningId);
}

/// Six rows and the player's own are taller than the picture allows: all of it a tenth smaller
static int wider(int n) { return n * 10 / 9; }

void ConsoleChestScreen::render(int xm, int ym, float a) {
	if (!half) { SlotScreen::render(xm, ym, a); return; }
	const int w = width, h = height;
	width = wider(w); height = wider(h);
	glPushMatrix2();
	glScalef2(0.9f, 0.9f, 1);
	SlotScreen::render(xm, ym, a);
	glPopMatrix2();
	width = w; height = h;
}

/// Somebody took one half away
void ConsoleChestScreen::tick() {
	if (half && chest->other() != half) { close(); return; }
	SlotScreen::tick();
}

void ConsoleChestScreen::removed() {
	if (opened && minecraft->level) JavaBoxes::lid(minecraft->level, chest, false);
	opened = false;
	SlotScreen::removed();
}

void ConsoleChestScreen::init() {
	minecraft->player->containerMenu = menu;
	if (!opened) { opened = true; JavaBoxes::lid(minecraft->level, chest, true); }
	if (half) {
		left = (wider(width) - 176) / 2; topY = (wider(height) - 222) / 2 - 8;
		list.clear();
		for (int i = 0; i < 54; ++i) addSlot(i < 27 ? chest : half, i % 27, left + 8 + i % 9 * 18, topY + 18 + i / 9 * 18, OTHER);
		addInventory(left + 8, topY + 140);
		return;
	}
	left = (width - 176) / 2; topY = 26;
	list.clear();
	for (int i = 0; i < chest->shown; ++i) {
		const int n = chest->shown;
		if (n == 9) addSlot(chest, i, left + 62 + i % 3 * 18, topY + 17 + i / 3 * 18, OTHER);
		else if (n == 5) addSlot(chest, i, left + 44 + i * 18, topY + 35, OTHER);
		else addSlot(chest, i, left + 8 + i % 9 * 18, topY + 18 + i / 9 * 18, OTHER);
	}
	addInventory(left + 8, topY + 85);
}

void ConsoleChestScreen::drawPanel() {
	const std::string title = half ? "Large Chest" : chest->title;
	if (half) {
		image(minecraft, "gui/container/generic_54.png", (float)left, (float)topY, 0, 0, 176, 222);
		text(minecraft, title, left + 8, topY + 6);
		text(minecraft, "Inventory", left + 8, topY + 128);
		return;
	}
	if (chest->shown < 27) {
		// nine slots in a square, or five in a row; the player's own below
		image(minecraft, "gui/container/dispenser.png", (float)left, (float)topY, 0, 0, 176, 71);
		if (chest->shown == 5) { rect(left + 55.0f, topY + 14.0f, 70, 57, 0xffc6c6c6); image(minecraft, "gui/container/hopper.png", left + 43.0f, topY + 34.0f, 43, 19, 90, 18); }
		image(minecraft, "gui/container/generic_54.png", (float)left, topY + 71.0f, 0, 126, 176, 96);
		text(minecraft, title, left + 88 - font->width(title) / 2, topY + 6);
		text(minecraft, "Inventory", left + 8, topY + 74);
		return;
	}
	image(minecraft, "gui/container/generic_54.png", (float)left, (float)topY, 0, 0, 176, 71);
	image(minecraft, "gui/container/generic_54.png", (float)left, topY + 71.0f, 0, 126, 176, 96);
	text(minecraft, title, left + 8, topY + 6);
	text(minecraft, "Inventory", left + 8, topY + 74);
}

ConsoleFurnaceScreen::ConsoleFurnaceScreen(FurnaceTileEntity* furnace): furnace(furnace) { menu = new ContainerMenu(furnace, furnace->runningId); }

void ConsoleFurnaceScreen::init() {
	minecraft->player->containerMenu = menu;
	left = (width - 176) / 2; topY = 26;
	list.clear();
	addSlot(furnace, FurnaceTileEntity::SLOT_INGREDIENT, left + 56, topY + 17, OTHER);
	addSlot(furnace, FurnaceTileEntity::SLOT_FUEL, left + 56, topY + 53, FUEL);
	addSlot(furnace, FurnaceTileEntity::SLOT_RESULT, left + 116, topY + 35, RESULT);
	addInventory(left + 8, topY + 84);
}

void ConsoleFurnaceScreen::drawPanel() {
	const char* sheet = "gui/container/furnace.png";
	image(minecraft, sheet, (float)left, (float)topY, 0, 0, 176, 166);
	text(minecraft, "Furnace", left + 88 - font->width("Furnace") / 2, topY + 6);
	text(minecraft, "Inventory", left + 8, topY + 73);
	if (furnace->isLit()) {
		const int n = Mth::clamp(furnace->getLitProgress(13), 0, 13);
		image(minecraft, sheet, left + 56.0f, topY + 36.0f + 12 - n, 176, 12 - n, 14, n + 1);
	}
	const int p = Mth::clamp(furnace->getBurnProgress(24), 0, 24);
	if (p > 0) image(minecraft, sheet, left + 79.0f, topY + 34.0f, 176, 14, p + 1, 16);
}

void ConsoleFurnaceScreen::drawExtra(float a) {}

/// Smelting pays when you take the result
void ConsoleFurnaceScreen::taken(const Slot& s, const ItemInstance& it, int count) {
	const float each = FurnaceRecipes::experience(it.id, it.getAuxValue()) * count;
	int xp = (int)each;
	if (Mth::random() < each - xp) ++xp;
	Player* p = minecraft->player;
	ExperienceOrb::spawn(p->level, p->x, p->y - 0.5f, p->z + 0.5f, xp);
}

//
// Enchanting table and anvil
//
class BenchContainer: public Container
{
public:
	BenchContainer(): Container(ContainerType::NONE) {}
	ItemInstance* getItem(int i) { return &items[i]; }
	void setItem(int i, ItemInstance* it) { if (it) items[i] = *it; else items[i].setNull(); }
	ItemInstance removeItem(int i, int n) { return items[i].remove(n); }
	std::string getName() const { return "Bench"; }
	int getContainerSize() const { return 3; }
	int getMaxStackSize() const { return 64; }
	bool stillValid(Player*) { return true; }
	void startOpen() {}
	void stopOpen() {}
	/// Back to the player when the screen closes
	void giveBack(Player* p) {
		for (int i = 0; i < 2; ++i) {
			if (items[i].isNull()) continue;
			if (!p->inventory->add(&items[i]) || items[i].count > 0) p->drop(new ItemInstance(items[i]), false);
			items[i].setNull();
		}
	}
	ItemInstance items[3];
};

static bool nearBlock(Player* p, int x, int y, int z, int tile) {
	return p->isAlive() && p->level->getTile(x, y, z) == tile && p->distanceToSqr(x + 0.5f, y + 0.5f, z + 0.5f) < 64;
}

/// Bookshelves two blocks away, with air between, on the table's level and the one above
static int countShelves(Level* level, int x, int y, int z) {
	int n = 0;
	for (int k = -1; k <= 1; ++k)
		for (int l = -1; l <= 1; ++l) {
			if ((!k && !l) || !level->isEmptyTile(x + l, y, z + k) || !level->isEmptyTile(x + l, y + 1, z + k)) continue;
			for (int h = 0; h < 2; ++h) {
				const int shelf = Tile::bookshelf->id;
				n += level->getTile(x + l * 2, y + h, z + k * 2) == shelf;
				if (l && k) { n += level->getTile(x + l * 2, y + h, z + k) == shelf; n += level->getTile(x + l, y + h, z + k * 2) == shelf; }
			}
		}
	return n;
}

ConsoleEnchantScreen::ConsoleEnchantScreen(int x, int y, int z): bench(new BenchContainer()), bx(x), by(y), bz(z), time(0), open(0), oOpen(0), flip(0), oFlip(0), flipTo(0), book(new BookModel()) {
	for (int i = 0; i < 3; ++i) cost[i] = clueKind[i] = clueLevel[i] = 0;
}
ConsoleEnchantScreen::~ConsoleEnchantScreen() { delete bench; delete book; }

void ConsoleEnchantScreen::init() {
	left = (width - 176) / 2; topY = 26;
	list.clear();
	addSlot(bench, 0, left + 15, topY + 47, OTHER);
	addSlot(bench, 1, left + 35, topY + 47, OTHER);
	for (int i = 0; i < 3; ++i) addSlot(NULL, i, left + 106, topY + 15 + i * 19, BUTTON);
	addInventory(left + 8, topY + 84);
}

void ConsoleEnchantScreen::removed() { bench->giveBack(minecraft->player); SlotScreen::removed(); }

void ConsoleEnchantScreen::tick() {
	if (!nearBlock(minecraft->player, bx, by, bz, JavaId::ENCHANTING_TABLE)) { close(); return; }
	time += 1;
	oOpen = open; oFlip = flip;
	const bool any = cost[0] || cost[1] || cost[2];
	open = Mth::clamp(open + (any ? 0.2f : -0.2f), 0.0f, 1.0f);
	flip += Mth::clamp((flipTo - flip) * 0.4f, -0.2f, 0.2f);
}

bool ConsoleEnchantScreen::accepts(const Slot& s, const ItemInstance& it) const {
	if (s.kind == OTHER) return s.index == 1 ? it.id == Item::dye_powder->id && it.getAuxValue() == DyePowderItem::BLUE : Enchant::enchantability(it) > 0 && !it.isEnchanted();
	return SlotScreen::accepts(s, it);
}
int ConsoleEnchantScreen::limit(const Slot& s, const ItemInstance& it) const { return s.kind == OTHER && s.index == 0 ? 1 : SlotScreen::limit(s, it); }

void ConsoleEnchantScreen::offer() {
	const ItemInstance& it = bench->items[0];
	const int seed = minecraft->player->xpSeed;
	const int had = cost[2];
	for (int i = 0; i < 3; ++i) cost[i] = clueKind[i] = clueLevel[i] = 0;
	if (it.isNull() || it.isEnchanted() || Enchant::enchantability(it) <= 0) return;
	const int shelves = countShelves(minecraft->level, bx, by, bz);
	Random r(seed);
	for (int i = 0; i < 3; ++i) {
		cost[i] = Enchant::cost(r, i, shelves, it);
		if (cost[i] < i + 1) cost[i] = 0;
	}
	for (int i = 0; i < 3; ++i) if (cost[i]) {
		Random q(seed + i);
		const Enchant::List l = Enchant::choose(q, it, cost[i]);
		if (l.empty()) continue;
		const Enchant::Pick p = l[q.nextInt(l.size())];
		clueKind[i] = p.kind; clueLevel[i] = p.level;
	}
	if (!had) flipTo += (float)(3 + (seed & 3));
}

bool ConsoleEnchantScreen::can(int i) const {
	return cost[i] > 0 && clueKind[i] && minecraft->player->xpLevel >= cost[i] && !bench->items[1].isNull() && bench->items[1].count > i;
}

void ConsoleEnchantScreen::pressed(const Slot& s) {
	const int i = s.index;
	if (!can(i)) return;
	Player* p = minecraft->player;
	Random q(p->xpSeed + i);
	const Enchant::List l = Enchant::choose(q, bench->items[0], cost[i]);
	Enchant::apply(bench->items[0], l);
	p->giveLevels(-(i + 1));
	if ((bench->items[1].count -= i + 1) <= 0) bench->items[1].setNull();
	p->xpSeed = p->level->random.nextInt();
	p->level->playSound(p, "random.enchant", 1, p->level->random.nextFloat() * 0.1f + 0.9f);
	offer();
	cursor = 0; // on the finished thing
}

/// The table's own alphabet
static void runes(Minecraft* mc, Random& r, int x, int y, int w, unsigned c) {
	for (int line = 0; line < 2; ++line) {
		const int letters = w / 6 - r.nextInt(line ? 8 : 3);
		for (int i = 0, gap = 3 + r.nextInt(4); i < letters; ++i) {
			if (i == gap) { gap += 4 + r.nextInt(4); continue; }
			const int ch = 'a' + r.nextInt(26);
			glColor4f2(1, 1, 1, 1);
			rune(mc, ch, x + i * 6.0f, y + line * 8.0f, c);
		}
	}
}

void ConsoleEnchantScreen::drawPanel() {
	const char* sheet = "gui/container/enchanting_table.png";
	image(minecraft, sheet, (float)left, (float)topY, 0, 0, 176, 166);
	text(minecraft, "Enchant", left + 12, topY + 5);
	text(minecraft, "Inventory", left + 8, topY + 72);
	Random r(minecraft->player->xpSeed);
	for (int i = 0; i < 3; ++i) {
		const int x = left + 60, y = topY + 14 + 19 * i;
		if (!cost[i]) { image(minecraft, sheet, (float)x, (float)y, 0, 185, 108, 19); continue; }
		const bool ok = can(i), on = list[cursor].kind == BUTTON && list[cursor].index == i;
		image(minecraft, sheet, (float)x, (float)y, 0, ok ? (on ? 204 : 166) : 185, 108, 19);
		image(minecraft, sheet, x + 1.0f, y + 1.0f, 16 * i, ok ? 223 : 239, 16, 16);
		char s[12];
		sprintf(s, "%d", cost[i]);
		const int sw = font->width(s);
		runes(minecraft, r, x + 20, y + 2, 84 - sw, ok ? (on ? 0xffffff80 : 0xff685e4a) : 0xff342f25);
		text(minecraft, s, x + 106 - sw, y + 9, ok ? 0xff80ff20 : 0xff407f10, true);
	}
	const Slot& c = list[cursor];
	if (c.kind == BUTTON && cost[c.index]) {
		const int i = c.index, n = minecraft->player->xpLevel;
		char s[64];
		std::string line;
		if (clueKind[i]) line = Enchant::name(clueKind[i], clueLevel[i]) + " . . . ?";
		if (n < cost[i]) sprintf(s, "   Needs level %d", cost[i]);
		else sprintf(s, "   %d lapis, %d level%s", i + 1, i + 1, i ? "s" : "");
		line += s;
		plate(minecraft, line, width / 2, topY + 171);
	}
}

void ConsoleEnchantScreen::drawExtra(float a) {
	const float o = oOpen + (open - oOpen) * a, f = oFlip + (flip - oFlip) * a;
	glPushMatrix2();
	glTranslatef2(left + 33.0f, topY + 31.0f, -40);
	glScalef2(-38, 38, 38);
	glRotatef2(180, 0, 0, 1);
	glRotatef2(20, 1, 0, 0);
	glTranslatef2((1 - o) * 0.2f, (1 - o) * 0.1f, (1 - o) * 0.25f);
	glRotatef2(-(1 - o) * 90 - 90, 0, 1, 0);
	glRotatef2(180, 1, 0, 0);
	minecraft->textures->loadAndBindTexture("item/book.png");
	glColor4f2(1, 1, 1, 1);
	glDisable2(GL_CULL_FACE);
	const float p1 = f + 0.25f, p2 = f + 0.75f;
	book->draw(0, Mth::clamp((p1 - Mth::floor(p1)) * 1.6f - 0.3f, 0.0f, 1.0f), Mth::clamp((p2 - Mth::floor(p2)) * 1.6f - 0.3f, 0.0f, 1.0f), o);
	glEnable2(GL_CULL_FACE);
	glPopMatrix2();
	glClear(GL_DEPTH_BUFFER_BIT);
}

ConsoleAnvilScreen::ConsoleAnvilScreen(int x, int y, int z): bench(new BenchContainer()), ax(x), ay(y), az(z), price(0), used(0), namedFor(0) {}
ConsoleAnvilScreen::~ConsoleAnvilScreen() { delete bench; }

void ConsoleAnvilScreen::init() {
	left = (width - 178) / 2; topY = 24;
	list.clear();
	addSlot(NULL, 0, left + 62, topY + 21, BUTTON); // the name
	addSlot(bench, 0, left + 16, topY + 50, OTHER);
	addSlot(bench, 1, left + 66, topY + 50, OTHER);
	addSlot(bench, 2, left + 134, topY + 50, RESULT);
	addInventory(left + 9, topY + 97);
	work();
}
void ConsoleAnvilScreen::removed() { bench->giveBack(minecraft->player); SlotScreen::removed(); }
void ConsoleAnvilScreen::tick() { if (!nearBlock(minecraft->player, ax, ay, az, JavaId::ANVIL)) close(); }

void ConsoleAnvilScreen::work() {
	const ItemInstance& l = bench->items[0];
	if (l.id != namedFor) { namedFor = l.id; wanted = l.isNull() ? "" : l.getName(); }
	bench->items[2].setNull();
	price = 0;
	ItemInstance out;
	const bool both = Enchant::anvil(l, bench->items[1], out, price, used);
	const bool renamed = !l.isNull() && !wanted.empty() && wanted != l.getName();
	if (!both) {
		if (!renamed || !bench->items[1].isNull()) { price = 0; return; }
		out = l; used = 0; price = l.repairCost;
	}
	if (renamed) { out.setGiven(wanted); ++price; if (!both && price > 39) price = 39; }
	if (price < 40) bench->items[2] = out;
}

void ConsoleAnvilScreen::pressed(const Slot& s) {
	if (bench->items[0].isNull()) return;
	// the keyboard is a screen of its own, so what lies here goes along in the player's bag and comes back
	Minecraft* mc = minecraft;
	const int x = ax, y = ay, z = az;
	const ItemInstance l = bench->items[0], r = bench->items[1];
	bench->items[0].setNull(); bench->items[1].setNull(); bench->items[2].setNull();
	mc->setScreen(new ConsoleKeyboard("Rename", ConsoleKeyboard::Lines(1, wanted), 24, [mc, x, y, z, l, r](const ConsoleKeyboard::Lines& typed) {
		ConsoleAnvilScreen* again = new ConsoleAnvilScreen(x, y, z);
		again->bench->items[0] = l; again->bench->items[1] = r;
		again->namedFor = l.id; again->wanted = typed[0].empty() ? l.getName() : typed[0];
		mc->setScreen(again);
	}));
}

void ConsoleAnvilScreen::drawFocus(const Slot& c) {
	const float x = left + 57.0f, y = topY + 18.0f;
	rect(x - 1, y - 1, 114, 1, 0xffffffff); rect(x - 1, y + 20, 114, 1, 0xffffffff); rect(x - 1, y, 1, 20, 0xffffffff); rect(x + 112, y, 1, 20, 0xffffffff);
	pointer(minecraft, left + 160, topY + 28);
}

bool ConsoleAnvilScreen::mayTake(const Slot& s) const { return s.kind != RESULT || minecraft->player->abilities.instabuild || minecraft->player->xpLevel >= price; }

void ConsoleAnvilScreen::taken(const Slot& s, const ItemInstance& it, int count) {
	Player* p = minecraft->player;
	if (!p->abilities.instabuild) p->giveLevels(-price);
	bench->items[0].setNull();
	if (used && (bench->items[1].count -= used) <= 0) bench->items[1].setNull();
	work();
	Level* level = p->level;
	level->playSound(p, "random.anvil", 0.6f, level->random.nextFloat() * 0.1f + 0.9f);
	if (level->random.nextFloat() < 0.12f) { // it wears out in the end
		const int data = level->getData(ax, ay, az);
		if (data >= 8) level->setTile(ax, ay, az, 0);
		else { level->setData(ax, ay, az, data + 4); level->setTilesDirty(ax, ay, az, ax, ay, az); }
	}
}

void ConsoleAnvilScreen::drawPanel() {
	const char* sheet = "gui/container/anvil.png";
	panel(minecraft, left, topY, 178, 181);
	text(minecraft, "Repair & Name", left + 89 - font->width("Repair & Name") / 2, topY + 7);
	icon(minecraft, sheet, left + 14.0f, topY + 14.0f, 32, 32, 17 / 256.0f, 7 / 256.0f, 30 / 256.0f, 30 / 256.0f); // the hammer
	rect(left + 57.0f, topY + 18.0f, 112, 20, 0xff202020);
	rect(left + 58.0f, topY + 19.0f, 110, 18, 0xff5a5a5a);
	const ItemInstance& l = bench->items[0];
	if (!l.isNull()) text(minecraft, wanted, left + 62, topY + 24, 0xffffffff, true);
	slots(minecraft, left + 15, topY + 49, 1, 1);
	slots(minecraft, left + 65, topY + 49, 1, 1);
	slots(minecraft, left + 133, topY + 49, 1, 1);
	rect(left + 47.0f, topY + 56.0f, 13, 3, 0xff8b8b8b); rect(left + 52.0f, topY + 51.0f, 3, 13, 0xff8b8b8b); // plus
	rect(left + 94.0f, topY + 56.0f, 18, 3, 0xff8b8b8b); // arrow
	for (int i = 0; i < 7; ++i) rect(left + 112.0f + i, topY + 51.0f + i, 1, 13.0f - i * 2, 0xff8b8b8b);
	if (!l.isNull() && !bench->items[1].isNull() && bench->items[2].isNull()) image(minecraft, sheet, left + 93.0f, topY + 47.0f, 176, 0, 28, 21);
	if (price > 0) {
		char s[32];
		if (price >= 40) sprintf(s, "Too Expensive!"); else sprintf(s, "Enchantment Cost: %d", price);
		const bool ok = price < 40 && (minecraft->player->abilities.instabuild || minecraft->player->xpLevel >= price);
		text(minecraft, s, left + 168 - font->width(s), topY + 72, ok ? 0xff208020 : 0xffb02020);
	}
	text(minecraft, "Inventory", left + 9, topY + 85);
	slots(minecraft, left + 8, topY + 96, 9, 3);
	slots(minecraft, left + 8, topY + 154, 9, 1);
}

//
// Brewing stand
//
ConsoleBrewingScreen::ConsoleBrewingScreen(JavaTileEntity* stand): stand(stand) { menu = new ContainerMenu(stand, stand->runningId); }

void ConsoleBrewingScreen::init() {
	minecraft->player->containerMenu = menu;
	left = (width - 176) / 2; topY = 26;
	list.clear();
	addSlot(stand, 0, left + 56, topY + 51, OTHER);
	addSlot(stand, 1, left + 79, topY + 58, OTHER);
	addSlot(stand, 2, left + 102, topY + 51, OTHER);
	addSlot(stand, 4, left + 17, topY + 17, OTHER);
	addSlot(stand, 3, left + 79, topY + 17, OTHER);
	addInventory(left + 8, topY + 84);
}

bool ConsoleBrewingScreen::accepts(const Slot& s, const ItemInstance& it) const {
	if (s.kind != OTHER) return SlotScreen::accepts(s, it);
	if (s.index < 3) return it.id == 373 || it.id == 438 || it.id == 441 || it.id == 374;
	return s.index == 3 ? Potion::isIngredient(it.id) : it.id == 377;
}

void ConsoleBrewingScreen::drawPanel() {
	const char* sheet = "gui/container/brewing_stand.png";
	image(minecraft, sheet, (float)left, (float)topY, 0, 0, 176, 166);
	text(minecraft, "Brewing Stand", left + 88 - font->width("Brewing Stand") / 2, topY + 6);
	text(minecraft, "Inventory", left + 8, topY + 73);
	const int fuel = Mth::clamp((18 * stand->v[1] + 19) / 20, 0, 18);
	if (fuel) image(minecraft, sheet, left + 60.0f, topY + 44.0f, 176, 29, fuel, 4);
	if (stand->v[0] <= 0) return;
	const int n = (int)(28 * (1 - stand->v[0] / 400.0f));
	if (n > 0) image(minecraft, sheet, left + 97.0f, topY + 16.0f, 176, 0, 9, n);
	static const int BUBBLES[] = { 29, 24, 20, 16, 11, 6, 0 };
	const int b = BUBBLES[stand->v[0] / 2 % 7];
	if (b) image(minecraft, sheet, left + 63.0f, topY + 14.0f + 29 - b, 185, 29 - b, 12, b);
}

//
// Villagers. Java's trades, a few to each trade; more open up as deals are made
//
struct Trade { short level, a, aMin, aMax, b, bMin, bMax, out, outMin, outMax, data; };
static const Trade FARMER[] = { { 0, 296, 18, 22, 0, 0, 0, 388, 1, 1, 0 }, { 0, 392, 15, 19, 0, 0, 0, 388, 1, 1, 0 }, { 0, 391, 15, 19, 0, 0, 0, 388, 1, 1, 0 }, { 0, 388, 1, 1, 0, 0, 0, 297, 2, 4, 0 }, { 1, 86, 8, 13, 0, 0, 0, 388, 1, 1, 0 },
	{ 1, 388, 1, 1, 0, 0, 0, 400, 2, 3, 0 }, { 2, 103, 7, 12, 0, 0, 0, 388, 1, 1, 0 }, { 2, 388, 1, 1, 0, 0, 0, 260, 5, 7, 0 }, { 3, 388, 1, 1, 0, 0, 0, 357, 6, 10, 0 }, { 3, 388, 1, 1, 0, 0, 0, 354, 1, 1, 0 } };
static const Trade LIBRARIAN[] = { { 0, 339, 24, 36, 0, 0, 0, 388, 1, 1, 0 }, { 0, 388, 5, 40, 340, 1, 1, 403, 1, 1, 0 }, { 1, 340, 8, 10, 0, 0, 0, 388, 1, 1, 0 }, { 1, 388, 10, 12, 0, 0, 0, 345, 1, 1, 0 }, { 1, 388, 3, 4, 0, 0, 0, 47, 1, 1, 0 },
	{ 2, 388, 10, 12, 0, 0, 0, 347, 1, 1, 0 }, { 2, 388, 1, 1, 0, 0, 0, 20, 3, 5, 0 }, { 3, 388, 5, 40, 340, 1, 1, 403, 1, 1, 0 } };
static const Trade PRIEST[] = { { 0, 367, 36, 40, 0, 0, 0, 388, 1, 1, 0 }, { 0, 266, 8, 10, 0, 0, 0, 388, 1, 1, 0 }, { 1, 388, 1, 1, 0, 0, 0, 331, 1, 4, 0 }, { 1, 388, 1, 1, 0, 0, 0, 351, 1, 2, 4 }, { 2, 388, 1, 1, 0, 0, 0, 89, 1, 3, 0 },
	{ 2, 388, 4, 7, 0, 0, 0, 368, 1, 1, 0 }, { 3, 388, 3, 11, 0, 0, 0, 384, 1, 1, 0 } };
static const Trade SMITH[] = { { 0, 263, 16, 24, 0, 0, 0, 388, 1, 1, 0 }, { 0, 388, 4, 6, 0, 0, 0, 306, 1, 1, 0 }, { 0, 388, 6, 8, 0, 0, 0, 258, 1, 1, 0 }, { 1, 265, 7, 9, 0, 0, 0, 388, 1, 1, 0 }, { 1, 388, 10, 14, 0, 0, 0, 307, 1, 1, 0 },
	{ 1, 388, 9, 10, 0, 0, 0, 267, 1, 1, 0 }, { 2, 264, 3, 4, 0, 0, 0, 388, 1, 1, 0 }, { 2, 388, 16, 19, 0, 0, 0, 311, 1, 1, 0 }, { 2, 388, 12, 15, 0, 0, 0, 276, 1, 1, 0 }, { 3, 388, 12, 15, 0, 0, 0, 278, 1, 1, 0 } };
static const Trade BUTCHER[] = { { 0, 319, 14, 18, 0, 0, 0, 388, 1, 1, 0 }, { 0, 365, 14, 18, 0, 0, 0, 388, 1, 1, 0 }, { 0, 334, 9, 12, 0, 0, 0, 388, 1, 1, 0 }, { 1, 263, 16, 24, 0, 0, 0, 388, 1, 1, 0 }, { 1, 388, 1, 1, 0, 0, 0, 320, 5, 7, 0 },
	{ 1, 388, 1, 1, 0, 0, 0, 366, 6, 8, 0 }, { 2, 388, 7, 12, 0, 0, 0, 299, 1, 1, 0 }, { 2, 388, 8, 10, 0, 0, 0, 329, 1, 1, 0 } };
static const struct { const char* name; const Trade* list; int n; } JOBS[5] = { { "Farmer", FARMER, 10 }, { "Librarian", LIBRARIAN, 8 }, { "Cleric", PRIEST, 7 }, { "Armorer", SMITH, 10 }, { "Butcher", BUTCHER, 8 } };

void ConsoleTradeScreen::init() {
	Entity* e = minecraft->level->getEntity(villager);
	left = (width - 252) / 2; topY = 44;
	list.clear(); offers.clear();
	if (e) {
		JavaMob* v = (JavaMob*)e;
		Random r(v->variant * 7919 + 13);
		const int job = v->variant % 5, level = v->trades >= 9 ? 3 : v->trades >= 5 ? 2 : v->trades >= 2 ? 1 : 0;
		for (int i = 0; i < JOBS[job].n; ++i) {
			const Trade& t = JOBS[job].list[i];
			#define COUNT(lo, hi) (t.lo + r.nextInt(t.hi - t.lo + 1))
			Offer o;
			o.a = ItemInstance(t.a, COUNT(aMin, aMax), 0);
			o.b.setNull();
			if (t.b) o.b = ItemInstance(t.b, COUNT(bMin, bMax), 0);
			o.out = ItemInstance(t.out, COUNT(outMin, outMax), t.data);
			#undef COUNT
			if (t.out == 403) { const int k = 1 + r.nextInt(Enchant::KINDS - 1); o.out.setEnchant(k, 1 + r.nextInt(Enchant::maxLevel(k))); }
			if (t.level <= level && Item::items[t.a] && Item::items[t.out] && offers.size() < 7) offers.push_back(o);
		}
	}
	for (unsigned i = 0; i < offers.size(); ++i) addSlot(NULL, i, left + 46 + i * 23, topY + 27, BUTTON);
	if (offers.empty()) addSlot(NULL, 99, left + 46, topY + 27, BUTTON);
	cursor = 0;
}

void ConsoleTradeScreen::tick() {
	Entity* e = minecraft->level->getEntity(villager);
	if (!e || !e->isAlive() || e->distanceToSqr(minecraft->player) > 64) close();
}

int ConsoleTradeScreen::have(int id) const {
	Inventory* inv = minecraft->player->inventory;
	int n = 0;
	for (int i = Inventory::MAX_SELECTION_SIZE; i < inv->getContainerSize(); ++i) { ItemInstance* it = inv->getItem(i); if (it && !it->isNull() && it->id == id) n += it->count; }
	return n;
}

void ConsoleTradeScreen::pressed(const Slot& s) {
	if (s.index == 99) { close(); return; }
	const Offer o = offers[s.index];
	if (have(o.a.id) < o.a.count || (!o.b.isNull() && have(o.b.id) < o.b.count)) { minecraft->level->playSound(minecraft->player, "entity.villager.no", 1, 1); return; }
	Player* p = minecraft->player;
	const ItemInstance* cost[2] = { &o.a, &o.b };
	for (int k = 0; k < 2; ++k) {
		int left_ = cost[k]->isNull() ? 0 : cost[k]->count;
		for (int i = Inventory::MAX_SELECTION_SIZE; i < p->inventory->getContainerSize() && left_ > 0; ++i) {
			ItemInstance* it = p->inventory->getItem(i);
			if (!it || it->isNull() || it->id != cost[k]->id) continue;
			const int n = Mth::Min(left_, it->count);
			left_ -= n;
			if ((it->count -= n) <= 0) p->inventory->clearSlot(i);
		}
	}
	ItemInstance got = o.out;
	if (!p->inventory->add(&got) || got.count > 0) p->drop(new ItemInstance(got), false);
	JavaMob* v = (JavaMob*)minecraft->level->getEntity(villager);
	if (v) { for (int i = 0; i < 5; ++i) v->moodPuff(true); ++v->trades; minecraft->level->playSound(v, "entity.villager.yes", 1, 1); }
	p->giveExperience(3 + p->level->random.nextInt(4));
	const int was = cursor;
	init();
	cursor = Mth::Min(was, (int)list.size() - 1);
}

void ConsoleTradeScreen::drawFocus(const Slot& c) { pointer(minecraft, c.x + 9, c.y + 9); }

void ConsoleTradeScreen::drawPanel() {
	Entity* e = minecraft->level->getEntity(villager);
	panel(minecraft, left, topY, 252, 144);
	const Offer* now = list[cursor].index < (int)offers.size() ? &offers[list[cursor].index] : NULL;
	const std::string title = std::string(e ? JOBS[((JavaMob*)e)->variant % 5].name : "Villager") + (now ? " offers " + now->out.getName() : " has nothing to offer");
	text(minecraft, title, left + 126 - font->width(title) / 2, topY + 9);
	for (int i = 0; i < 7; ++i) {
		const int x = left + 45 + i * 23, y = topY + 26;
		slots(minecraft, x, y, 1, 1);
		if (i >= (int)offers.size()) continue;
		const Offer& o = offers[i];
		const bool ok = have(o.a.id) >= o.a.count && (o.b.isNull() || have(o.b.id) >= o.b.count);
		if (!ok) rect(x + 1.0f, y + 1.0f, 16, 16, 0xffd03030);
		if (now == &o) { rect(x - 1.0f, y - 1.0f, 20, 1, 0xff20c020); rect(x - 1.0f, y + 18.0f, 20, 1, 0xff20c020); rect(x - 1.0f, (float)y, 1, 18, 0xff20c020); rect(x + 18.0f, (float)y, 1, 18, 0xff20c020); }
		item(minecraft, &o.out, x + 1.0f, y + 1.0f);
	}
	// the price
	rect(left + 7.0f, topY + 52.0f, 80, 85, 0xff8b8b8b); rect(left + 7.0f, topY + 52.0f, 80, 1, 0xff555555); rect(left + 7.0f, topY + 52.0f, 1, 85, 0xff555555);
	text(minecraft, "Required Items", left + 47 - font->width("Required Items") / 2, topY + 56, 0xff303030);
	text(minecraft, "For Trade", left + 47 - font->width("For Trade") / 2, topY + 66, 0xff303030);
	slots(minecraft, left + 11, topY + 79, 1, 2, 20);
	if (now) for (int k = 0; k < 2; ++k) {
		const ItemInstance& need = k ? now->b : now->a;
		if (need.isNull()) continue;
		const int y = topY + 81 + k * 20;
		if (have(need.id) < need.count) rect(left + 12.0f, y - 1.0f, 18, 18, 0xffd03030);
		item(minecraft, &need, left + 13.0f, (float)y);
		wrapped(minecraft, need.getName(), left + 33, y, 52, 0xffffffff);
	}
	// what he carries
	rect(left + 90.0f, topY + 52.0f, 155, 85, 0xff8b8b8b); rect(left + 90.0f, topY + 52.0f, 155, 1, 0xff555555); rect(left + 90.0f, topY + 52.0f, 1, 85, 0xff555555);
	text(minecraft, "Inventory", left + 167 - font->width("Inventory") / 2, topY + 55, 0xff303030);
	slots(minecraft, left + 91, topY + 65, 9, 3, 17);
	slots(minecraft, left + 91, topY + 119, 9, 1, 17);
	Inventory* inv = minecraft->player->inventory;
	for (int i = 0; i < 36; ++i) item(minecraft, inv->getItem(Inventory::MAX_SELECTION_SIZE + i), left + 91.0f + i % 9 * 17, i < 9 ? topY + 119.0f : topY + 65.0f + (i / 9 - 1) * 17);
	if (now) {
		std::string line;
		for (int i = 0; i < ItemInstance::MAX_ENCHANTS; ++i) if (now->out.enchantKind(i)) line += (line.empty() ? "" : ", ") + Enchant::name(now->out.enchantKind(i), now->out.enchantLevel(i));
		if (!line.empty()) plate(minecraft, line, left + 126, topY + 150);
	}
}

//
// Creative
//
enum { C_BUILDING, C_DECORATION, C_REDSTONE, C_MATERIALS, C_FOOD, C_TOOLS, C_BREWING, C_MISC, C_TABS };
static const char* TAB_NAMES[C_TABS] = { "Building Blocks", "Decoration Blocks", "Redstone & Transportation", "Materials", "Food", "Tools, Weapons & Armor", "Brewing", "Miscellaneous" };
static const short TAB_ICONS[C_TABS] = { 5, 321, 331, 280, 260, 257, 373, 327 };

static bool among(int id, const short* list, int n) { for (int i = 0; i < n; ++i) if (list[i] == id) return true; return false; }
#define AMONG(...) { static const short L[] = { __VA_ARGS__ }; if (among(id, L, sizeof(L) / sizeof(L[0]))) return tab; }

static int tabOf(const ItemInstance& it) {
	const int id = it.id;
	int tab = C_REDSTONE;
	AMONG(23, 25, 27, 28, 29, 33, 46, 55, 64, 66, 69, 70, 71, 72, 76, 77, 93, 96, 107, 123, 131, 137, 143, 146, 147, 148, 149, 151, 152, 154, 157, 158, 167, 183, 184, 185, 186, 187, 210, 211, 218,
		324, 328, 330, 331, 333, 342, 343, 356, 398, 404, 407, 408, 422, 427, 428, 429, 430, 431, 444, 445, 446, 447, 448)
	tab = C_BREWING;
	AMONG(370, 372, 373, 374, 375, 376, 377, 378, 379, 380, 382, 396, 414, 437, 438, 441)
	tab = C_FOOD;
	AMONG(260, 282, 297, 319, 320, 322, 335, 349, 350, 354, 357, 360, 363, 364, 365, 366, 367, 391, 392, 393, 394, 400, 411, 412, 413, 423, 424, 432, 434, 436)
	tab = C_TOOLS;
	if (id >= 298 && id <= 317) return tab;
	AMONG(256, 257, 258, 259, 261, 262, 267, 268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279, 283, 284, 285, 286, 290, 291, 292, 293, 294, 345, 346, 347, 358, 359, 395, 403, 443, 417, 418, 419, 420, 421, 439, 440, 442, 449)
	tab = C_MATERIALS;
	AMONG(263, 264, 265, 266, 280, 281, 287, 288, 289, 295, 296, 318, 334, 336, 337, 338, 339, 340, 348, 351, 352, 353, 361, 362, 369, 371, 388, 399, 405, 406, 409, 410, 415, 433, 435, 450, 452)
	tab = C_DECORATION;
	AMONG(6, 18, 30, 31, 32, 37, 38, 39, 40, 50, 54, 58, 61, 65, 78, 81, 84, 85, 101, 102, 106, 111, 113, 116, 117, 120, 122, 130, 139, 140, 144, 145, 160, 161, 171, 175, 188, 189, 190, 191, 192, 198, 199, 200, 208, 229, 245, 321, 323, 355, 389, 390, 397, 416, 425, 426)
	if (id >= 235 && id <= 238) return C_DECORATION;
	return id < 256 ? C_BUILDING : C_MISC;
}

void ConsoleCreativeScreen::init() { left = (width - 236) / 2; topY = 52; fillTab(); low = true; cursor = Mth::clamp(minecraft->player->inventory->selected, 0, 8); lesson = minecraft->options.showHints && !(minecraft->options.lessons & 1) ? 0 : -1; }

void ConsoleCreativeScreen::fillTab() {
	slotsInTab.clear();
	Inventory* all = Inventory::catalog();
	for (int i = Inventory::MAX_SELECTION_SIZE; i < all->getContainerSize(); ++i) {
		ItemInstance* it = all->getItem(i);
		if (it && !it->isNull() && tabOf(*it) == tab) slotsInTab.push_back(i);
	}
	cursor = row0 = 0;
}

const ItemInstance* ConsoleCreativeScreen::pointed() const {
	if (low) return minecraft->player->inventory->getItem(cursor);
	return cursor < (int)slotsInTab.size() ? Inventory::catalog()->getItem(slotsInTab[cursor]) : NULL;
}

void ConsoleCreativeScreen::render(int xm, int ym, float a) {
	Inventory *inv = minecraft->player->inventory, *all = Inventory::catalog();
	const int TW = 29;
	for (int pass = 0; pass < 2; ++pass) { // the open tab last, joined to the panel
		if (pass) panel(minecraft, left, topY, 236, 146);
		for (int i = 0; i < C_TABS; ++i) {
			if ((i == tab) != (pass == 1)) continue;
			const int x = left + 2 + i * TW, y = i == tab ? topY - 27 : topY - 23, h = i == tab ? 30 : 25;
			rect(x + 1.0f, (float)y, TW - 3.0f, 1, 0xff000000); rect((float)x, y + 1.0f, 1, h - 1.0f, 0xff000000); rect(x + TW - 2.0f, y + 1.0f, 1, h - 1.0f, 0xff000000);
			rect(x + 1.0f, y + 1.0f, TW - 3.0f, h - 1.0f, i == tab ? 0xffc6c6c6 : 0xff9a9a9a);
			rect(x + 1.0f, y + 1.0f, TW - 3.0f, 1, i == tab ? 0xffffffff : 0xffc0c0c0); rect(x + 1.0f, y + 1.0f, 1, h - 1.0f, i == tab ? 0xffffffff : 0xffc0c0c0);
			const float ix = x + 5.0f, iy = y + (i == tab ? 6.0f : 5.0f);
			ItemInstance pic(TAB_ICONS[i], 1, i == C_BREWING ? 5 : 0);
			if (i == C_REDSTONE) { ItemInstance rail(66, 1, 0); item(minecraft, &rail, ix + 2, iy - 2, false); }
			if (i == C_TOOLS) { ItemInstance sword(267, 1, 0); item(minecraft, &sword, ix, iy, false); glClear(GL_DEPTH_BUFFER_BIT); }
			item(minecraft, &pic, i == C_REDSTONE ? ix - 2 : ix, i == C_REDSTONE ? iy + 2 : iy, false);
		}
	}
	text(minecraft, TAB_NAMES[tab], left + 118 - font->width(TAB_NAMES[tab]) / 2, topY + 7);
	const int gx = left + 14, gy = topY + 19, hx = left + 14, hy = topY + 118;
	slots(minecraft, gx, gy, COLS, ROWS);
	for (int i = 0; i < COLS * ROWS && row0 * COLS + i < (int)slotsInTab.size(); ++i)
		item(minecraft, all->getItem(slotsInTab[row0 * COLS + i]), gx + 1.0f + i % COLS * 18, gy + 1.0f + i / COLS * 18, false);
	// the scroll bar
	const int rows = (slotsInTab.size() + COLS - 1) / COLS;
	const float bx = gx + COLS * 18 + 10.0f, bh = ROWS * 18.0f;
	rect(bx, (float)gy, 14, bh, 0xff373737); rect(bx + 1, gy + 1.0f, 13, bh - 1, 0xffffffff); rect(bx + 1, gy + 1.0f, 12, bh - 2, 0xff8b8b8b);
	const float ky = gy + 1 + (rows > ROWS ? (bh - 17) * row0 / (rows - ROWS) : 0);
	if (row0 > 0) triangle((int)bx + 3, gy - 6, 0);
	if (row0 < rows - ROWS) triangle((int)bx + 3, gy + (int)bh + 2, 1);
	rect(bx + 1, ky, 12, 15, 0xffffffff); rect(bx + 2, ky + 1, 11, 14, 0xff555555); rect(bx + 2, ky + 1, 10, 13, 0xffc6c6c6);
	slots(minecraft, hx, hy, 9, 1);
	for (int i = 0; i < 9; ++i) item(minecraft, inv->getItem(i), hx + 1.0f + i * 18, hy + 1.0f);
	const int cx = low ? hx + 1 + cursor * 18 : gx + 1 + cursor % COLS * 18, cy = low ? hy + 1 : gy + 1 + (cursor / COLS - row0) * 18;
	rect((float)cx, (float)cy, 16, 16, 0x60ffffff);
	const ItemInstance* it = pointed();
	if (!held.isNull()) { glClear(GL_DEPTH_BUFFER_BIT); if (out) { const int ex = out < 0 ? left - 22 : left + 242; item(minecraft, &held, ex + 5.0f, cy + 6.0f); pointer(minecraft, ex + 8, cy + 8); } else item(minecraft, &held, cx + 5.0f, cy + 6.0f); }
	else if (it && !it->isNull()) tooltip(minecraft, *it, cx, cy, width, height);
	if (!out) pointer(minecraft, cx + 8, cy + 8);
	if (telling && it && !it->isNull()) about(minecraft, *it, width, height);
	const int y = height - safeY(height) - 11;
	if (lesson >= 0) { // the first time: what all this is
		static const char* const TEXT[2] = { "This is the creative mode inventory. It shows items available for use in your hand, and all the other items that you can choose from.||Press {A} to continue.||Press {B} if you already know how to use the creative mode inventory.",
			"Use {LS} to move the pointer and {W} and {K} to change the page.||{A} takes one of the item under the pointer, {Y} a whole stack. Put it into the bar at the bottom with {A}.||Take it off the side and press {A} to throw it away.||Press {A} to continue." };
		static Page page;
		static int shown = -1;
		if (shown != lesson) { shown = lesson; page.set(minecraft, TEXT[lesson], 144); }
		const int h = 14 + page.lines.size() * 11;
		slate(width - 160 - 12, 14, 160, h);
		page.draw(minecraft, width - 172 + 8, 22, 220, 0);
		const int hx = hint(minecraft, safeX(width) + 4, y, KEY_A, "Continue");
		hint(minecraft, hx, y, KEY_B, "Skip");
		return;
	}
	if (out) {
		int hx = hint(minecraft, safeX(width) + 4, y, KEY_A, "Drop All");
		hx = hint(minecraft, hx, y, KEY_X, "Drop One");
		hint(minecraft, hx, y, KEY_B, "Let go");
		return;
	}
	int x = safeX(width) + 4;
	x = hint(minecraft, x, y, KEY_A, held.isNull() ? "Take" : "Place");
	x = hint(minecraft, x, y, KEY_B, held.isNull() ? "Exit" : "Let go");
	if (held.isNull()) {
		x = hint(minecraft, x, y, KEY_X, "Clear Quick Select");
		hint(minecraft, x, y, KEY_Y, low ? "Clear" : "Take All");
	}
	x = safeX(width) + 4;
	x = hint(minecraft, x, y - 13, KEY_RT, "What's This?");
	x = hint(minecraft, x, y - 13, KEY_WHITE, ""); x = hint(minecraft, x, y - 13, KEY_BLACK, "Page");
	hint(minecraft, x, y - 13, KEY_START, "Inventory");
}

bool ConsoleCreativeScreen::padEvent(int e) {
	Inventory* inv = minecraft->player->inventory;
	const int n = slotsInTab.size(), base = Inventory::MAX_SELECTION_SIZE;
	const ItemInstance* here = pointed();
	if (here && here->isNull()) here = NULL;
	if (lesson >= 0) {
		if (e == PAD_A) lesson = lesson == 0 ? 1 : -1;
		if (e == PAD_B) lesson = -1;
		if (lesson < 0) { minecraft->options.lessons |= 1; minecraft->options.save(); }
		click(minecraft);
		return true;
	}
	if (held.isNull()) out = 0;
	if (out) {
		if (e == PAD_A || e == PAD_X) {
			ItemInstance* gone = new ItemInstance(held);
			if (e == PAD_X) gone->count = 1;
			if ((held.count -= gone->count) <= 0) { held.setNull(); out = 0; }
			minecraft->player->drop(gone, false);
		}
		if (e == (out < 0 ? PAD_RIGHT : PAD_LEFT) || e == PAD_UP || e == PAD_DOWN) out = 0;
		if (e == PAD_B) { held.setNull(); out = 0; }
		return true;
	}
	if (!held.isNull() && ((e == PAD_LEFT && cursor % (low ? 9 : COLS) == 0) || (e == PAD_RIGHT && cursor % (low ? 9 : COLS) == (low ? 8 : COLS - 1)))) { out = e == PAD_LEFT ? -1 : 1; return true; }
	if (e == PAD_NEXT && (g_pad.now & XboxPad::RT)) { telling = !telling; return true; }
	switch (e) {
	case PAD_LEFT:  if (low) cursor = (cursor + 8) % 9; else if (cursor > 0) --cursor; break;
	case PAD_RIGHT: if (low) cursor = (cursor + 1) % 9; else if (cursor < n - 1) ++cursor; break;
	case PAD_UP:
		if (low) { low = false; cursor = Mth::Min(row0 * COLS + (ROWS - 1) * COLS + cursor, Mth::Max(0, n - 1)); }
		else if (cursor >= COLS) cursor -= COLS;
		break;
	case PAD_DOWN:
		if (low) break;
		if (cursor / COLS < (n - 1) / COLS) cursor = Mth::Min(cursor + COLS, n - 1);
		else { low = true; cursor = Mth::Min(cursor % COLS, 8); }
		break;
	case PAD_PREV: case PAD_NEXT: tab = (tab + (e == PAD_PREV ? C_TABS - 1 : 1)) % C_TABS; low = false; fillTab(); click(minecraft); break;
	case PAD_A:
		if (low) { // swaps with what is in the hand
			ItemInstance was; was.setNull();
			if (here) was = *here;
			if (held.isNull()) inv->clearSlot(base + cursor); else inv->setItem(base + cursor, &held);
			held = was;
		} else if (here && !held.isNull() && held.id == here->id && held.getAuxValue() == here->getAuxValue() && held.sameEnchants(*here)) held.count = Mth::Min(held.count + 1, held.getMaxStackSize());
		else if (!held.isNull()) held.setNull(); // back into the endless pile
		else if (here) { held = *here; held.count = 1; }
		click(minecraft);
		break;
	case PAD_Y:
		if (low) { if (here) inv->clearSlot(base + cursor); }
		else if (here) { held = *here; held.count = held.getMaxStackSize(); }
		click(minecraft);
		break;
	case PAD_X: for (int i = 0; i < 9; ++i) inv->clearSlot(base + i); click(minecraft); break;
	case PAD_BACK: telling = !telling; break;
	case PAD_START: held.setNull(); minecraft->setScreen(new ConsoleInventoryScreen()); return true;
	case PAD_B: if (!held.isNull()) { held.setNull(); break; } minecraft->gui.inventoryUpdated(); minecraft->setScreen(NULL); return true;
	}
	if (!low) {
		if (cursor / COLS < row0) row0 = cursor / COLS;
		if (cursor / COLS >= row0 + ROWS) row0 = cursor / COLS - ROWS + 1;
	}
	return true;
}

//
// Crafting
//
enum { STRUCTURES, TOOLS, FOOD, ARMOUR, MECHANISMS, TRANSPORT, DECORATION };
static const char* CRAFT_NAMES[7] = { "Structures", "Tools & Weapons", "Food", "Armor", "Mechanisms", "Transport", "Decoration" };

static bool isDyed(const ItemInstance& it) {
	switch (it.id) { case JavaId::STAINED_GLASS: case JavaId::STAINED_PANE: case 159: case JavaId::CARPET: case JavaId::CONCRETE_POWDER: return true; }
	return it.id == Item::dye_powder->id || (it.id == Tile::cloth->id && it.getAuxValue() != 0);
}

static int craftingTab(const ItemInstance& it) {
	const int id = it.id;
	if (id >= 298 && id <= 317) return ARMOUR;
	switch (id) {
	case JavaId::ENCHANTING_TABLE: case JavaId::ANVIL: case JavaId::CAULDRON_ITEM: case JavaId::BUCKET: return TOOLS;
	case JavaId::CAKE_ITEM: case JavaId::GOLDEN_APPLE: case JavaId::HAY: return FOOD;
	case JavaId::GLISTERING_MELON: case JavaId::FERMENTED_EYE: case JavaId::IRON_NUGGET: case JavaId::EMERALD: case JavaId::REDSTONE: return DECORATION;
	}
	if (Tile::tiles[id < 256 ? id : 0] && id < 256 && Tile::tiles[id]->getRenderShape() == Tile::SHAPE_FENCE_GATE) return STRUCTURES;
	if (id == Tile::trapdoor->id || id == Tile::tnt->id || id == Tile::netherReactor->id) return MECHANISMS;
	if (id == Tile::ladder->id || id == Item::eyeOfEnder->id || id == Item::blazePowder->id) return TRANSPORT;
	if (id == Tile::torch->id || id == Tile::lightGem->id || id == Tile::thinGlass->id || id == Tile::quartzBlock->id) return DECORATION;
	const int c = it.getItem()->category;
	return c & ItemCategory::Structures ? STRUCTURES : c & ItemCategory::Tools ? TOOLS : c & ItemCategory::FoodArmor ? FOOD : DECORATION;
}

/// What the variants in one column have in common: "Wooden Sword" and "Iron Sword" are both Sword
static std::string familyOf(const ItemInstance& it, const std::string& name) {
	static const char* armour[4] = { "Helmet", "Chestplate", "Leggings", "Boots" };
	if (it.id >= 298 && it.id <= 317) return armour[(it.id - 298) % 4];
	if (it.id == JavaId::ENCHANTING_TABLE || it.id == JavaId::GOLDEN_APPLE || it.id == JavaId::GLISTERING_MELON) return name;
	if (name.compare(0, 9, "Block of ") == 0 || it.id == Tile::lapisBlock->id) return "Block";
	const size_t sp = name.rfind(' ');
	return sp == std::string::npos ? name : name.substr(sp + 1);
}

/// The everyday things first
static int orderOf(int id) {
	const int first[] = { Tile::wood->id, Item::stick->id, Tile::cloth->id, Tile::sandStone->id, Tile::workBench->id, Tile::chest->id, Item::bed->id,
		Tile::fence->id, Tile::fenceGate->id, Item::door_wood->id, Tile::stairs_wood->id, Tile::stairs_stone->id, Tile::stoneSlabHalf->id, Tile::furnace->id,
		Item::bread->id, Tile::torch->id };
	const int n = sizeof(first) / sizeof(first[0]);
	for (int i = 0; i < n; ++i) if (first[i] == id) return i;
	return n;
}

/// Variants in one column: wood, stone, iron, gold, diamond for gear, otherwise by id and kind
static int rankOf(const ItemInstance& it) {
	static const short GEAR[] = { 268, 272, 267, 283, 276, 269, 273, 256, 284, 277, 270, 274, 257, 285, 278, 271, 275, 258, 286, 279, 290, 291, 292, 294, 293 };
	for (unsigned i = 0; i < sizeof(GEAR) / sizeof(GEAR[0]); ++i) if (GEAR[i] == it.id) return i;
	if (it.id >= 298 && it.id <= 317) { static const char SET[5] = { 0, 1, 2, 4, 3 }; return SET[(it.id - 298) / 4]; }
	return it.id * 64 + it.getAuxValue();
}

void ConsoleCraftingScreen::init() {
	const RecipeList& all = Recipes::getInstance()->getRecipes();
	for (int i = 0; i < TABS; ++i) tabs[i].clear();
	dyes.clear();
	for (unsigned i = 0; i < all.size(); ++i) {
		Recipe* r = all[i];
		const ItemInstance result = r->getResultItem();
		if (result.getItem()->category < 0) continue;
		if (station == HAND && r->getCraftingSize() != Recipe::SIZE_2X2) continue;
		if (station == STONECUTTER && !CraftingFilters::isStonecutterItem(result)) continue;
		Choice c = { r, result, result.getName(), false };
		const std::string key = familyOf(result, c.name);
		std::vector<Group>& list = station == STONECUTTER ? tabs[0] : isDyed(result) ? dyes : tabs[craftingTab(result)];
		unsigned g = 0;
		while (g < list.size() && list[g].key != key) ++g;
		if (g == list.size()) { Group made; made.key = key; made.selected = 0; made.order = 1 << 20; list.push_back(made); }
		list[g].order = Mth::Min(list[g].order, orderOf(result.id));
		list[g].choices.push_back(c);
	}
	for (int i = 0; i < TABS; ++i) std::stable_sort(tabs[i].begin(), tabs[i].end());
	recheck();
	for (int t = 0; t <= TABS; ++t) {
		std::vector<Group>& list = t == TABS ? dyes : tabs[t];
		for (unsigned g = 0; g < list.size(); ++g) {
			std::stable_sort(list[g].choices.begin(), list[g].choices.end(), byRank);
			// start on one you can make
			for (unsigned c = 0; c < list[g].choices.size(); ++c) if (list[g].choices[c].can) { list[g].selected = c; break; }
		}
	}
}

bool ConsoleCraftingScreen::byRank(const Choice& a, const Choice& b) { return rankOf(a.result) < rankOf(b.result); }

int ConsoleCraftingScreen::countOf(const ItemInstance& need) const {
	Inventory* inv = minecraft->player->inventory;
	const bool any = need.getAuxValue() == Recipe::ANY_AUX_VALUE || Recipe::isAnyAuxValue(&need);
	int n = 0;
	for (int i = Inventory::MAX_SELECTION_SIZE; i < inv->getContainerSize(); ++i) {
		const ItemInstance* it = inv->getItem(i);
		if (it && !it->isNull() && it->id == need.id && (any || it->getAuxValue() == need.getAuxValue())) n += it->count;
	}
	return n;
}

bool ConsoleCraftingScreen::canMake(Recipe* r) const {
	const std::vector<ItemInstance> need = r->getItemPack().getItemInstances();
	for (unsigned i = 0; i < need.size(); ++i) if (countOf(need[i]) < need[i].count) return false;
	return true;
}

void ConsoleCraftingScreen::recheck() {
	for (int t = 0; t <= TABS; ++t) {
		std::vector<Group>& list = t == TABS ? dyes : tabs[t];
		for (unsigned g = 0; g < list.size(); ++g)
			for (unsigned c = 0; c < list[g].choices.size(); ++c) list[g].choices[c].can = canMake(list[g].choices[c].recipe);
	}
}

ConsoleCraftingScreen::Group* ConsoleCraftingScreen::current() { return column < (int)groups().size() ? &groups()[column] : NULL; }

void ConsoleCraftingScreen::craft() {
	Group* g = current();
	if (!g) return;
	const Choice& c = g->choices[g->selected];
	if (!canMake(c.recipe)) return;
	Inventory* inv = minecraft->player->inventory;
	const std::vector<ItemInstance> need = c.recipe->getItemPack().getItemInstances();
	for (unsigned i = 0; i < need.size(); ++i) inv->removeResource(need[i]);
	for (unsigned i = 0; i < need.size(); ++i) if (need[i].id == JavaId::MILK) {
		ItemInstance empty(JavaId::BUCKET, need[i].count, 0);
		inv->add(&empty);
		if (empty.count > 0) minecraft->player->drop(new ItemInstance(empty), false);
	}
	ItemInstance made = c.result;
	inv->add(&made);
	if (made.count > 0) minecraft->player->drop(new ItemInstance(made), false);
	click(minecraft);
	recheck();
}

bool ConsoleCraftingScreen::padEvent(int e) {
	const int n = groups().size();
	Group* g = current();
	switch (e) {
	case PAD_LEFT:  if (n) column = (column + n - 1) % n; break;
	case PAD_RIGHT: if (n) column = (column + 1) % n; break;
	case PAD_UP: case PAD_DOWN:
		if (g) { const int k = g->choices.size(); g->selected = (g->selected + (e == PAD_UP ? k - 1 : 1)) % k; }
		break;
	case PAD_PREV: case PAD_NEXT:
		if (station == STONECUTTER || type == 1) break;
		tab = (tab + (e == PAD_PREV ? TABS - 1 : 1)) % TABS;
		column = scroll = 0;
		click(minecraft);
		break;
	case PAD_X:
		if (station == STONECUTTER) break;
		type = 1 - type;
		column = scroll = 0;
		click(minecraft);
		break;
	case PAD_A: craft(); break;
	case PAD_Y: minecraft->setScreen(new ConsoleInventoryScreen()); return true;
	case PAD_B: case PAD_START: minecraft->setScreen(NULL); return true;
	}
	if (column < scroll) scroll = column;
	if (column >= scroll + STRIP) scroll = column - STRIP + 1;
	return true;
}

static const unsigned FACE = 0xffc6c6c6, FADE = 0x908b8b8b;

/// Selected tabs run into the panel; the others sit behind it in shadow
void ConsoleCraftingScreen::drawTab(int x, int y, int w, int h, bool selected, bool side) {
	panel(minecraft, x, y, w, h);
	if (!selected) rect(x + 2.0f, y + 2.0f, w - 4.0f, h - 4.0f, 0x38000000);
	else if (side) rect(x + w - 5.0f, y + 3.0f, 6, h - 6.0f, FACE);
	else rect(x + 3.0f, y + h - 5.0f, w - 6.0f, 6, FACE);
}

void ConsoleCraftingScreen::drawTabIcon(int t, int x, int y) {
	const char* sheet = "gui/spritesheet.png"; // the source's own category pictures
	switch (t) {
	case STRUCTURES: icon(minecraft, sheet, x - 3.0f, y - 3.0f, 22, 22, 0, 0.5f, 0.25f, 0.25f); break;
	case TOOLS:      icon(minecraft, sheet, x - 3.0f, y - 3.0f, 22, 22, 0, 0.75f, 0.25f, 0.25f); break;
	case FOOD:
		icon(minecraft, "gui/icons.png", x + 1.0f, y - 1.0f, 15, 15, 52 / 256.0f, 0, 9 / 256.0f, 9 / 256.0f);
		icon(minecraft, "gui/icons.png", x - 2.0f, y + 6.0f, 11, 11, 16 / 256.0f, 27 / 256.0f, 9 / 256.0f, 9 / 256.0f);
		icon(minecraft, "gui/icons.png", x - 2.0f, y + 6.0f, 11, 11, 52 / 256.0f, 27 / 256.0f, 9 / 256.0f, 9 / 256.0f);
		break;
	case ARMOUR: { ItemInstance i(Item::chestplate_diamond); item(minecraft, &i, (float)x, (float)y, false); break; }
	case MECHANISMS: { ItemInstance i(Tile::trapdoor); item(minecraft, &i, (float)x, (float)y, false); break; }
	case TRANSPORT:  icon(minecraft, sheet, x - 3.0f, y - 3.0f, 22, 22, 0.5f, 0.5f, 0.25f, 0.25f); break;
	case DECORATION: icon(minecraft, sheet, x - 3.0f, y - 3.0f, 22, 22, 0.25f, 0.75f, 0.25f, 0.25f); break;
	}
}

static void inset(float x, float y, float w, float h) {
	rect(x, y, w, h, 0xffb0b0b0);
	rect(x, y, w, 1, 0xff373737); rect(x, y, 1, h, 0xff373737);
	rect(x, y + h - 1, w, 1, 0xffffffff); rect(x + w - 1, y, 1, h, 0xffffffff);
}

/// Red slot with the little yellow warning
static void missing(float x, float y, float size) { rect(x, y, size, size, 0xffd83a3a); }
static void warning(float x, float y) {
	rect(x, y, 7, 7, 0xff000000);
	rect(x + 0.5f, y + 0.5f, 6, 6, 0xffffc820);
	rect(x + 3, y + 1.5f, 1, 2.5f, 0xff000000);
	rect(x + 3, y + 4.5f, 1, 1, 0xff000000);
}

static void chevron(float cx, float y, bool up) {
	for (int i = 0; i < 4; ++i) rect(cx - (up ? i + 1 : 4 - i), y + i, (up ? i + 1 : 4 - i) * 2.0f, 1, 0xff6a6a6a);
}

void ConsoleCraftingScreen::render(int xm, int ym, float a) {
	static const int PX = 36, PY = 34, PW = 276, PH = 178;    // the main panel
	static const int SX = 42, SY = 64, CELL = 22;             // the strip
	const int half = (PW - 12) / 2, by = PY + 84, bh = PH - 90; // the two boxes below it
	rect(0, 0, (float)width, (float)height, 0x90000000);
	// laid out for 320 across; on a wide screen the whole of it moves to the middle
	glPushMatrix2();
	glTranslatef2((float)(width - 320) / 2, 0, 0);

	// everything behind the panel, the panel, then the tabs that join it
	const int types = station == STONECUTTER ? 1 : 2, count = station == STONECUTTER ? 1 : (int)TABS;
	const float tw = (PW - 2) / (float)TABS;
	for (int pass = 0; pass < 2; ++pass) {
		if (pass == 1) panel(minecraft, PX, PY, PW, PH);
		if (type == 0)
			for (int i = 0; i < count; ++i)
				if ((i == tab) == (pass == 1)) drawTab(PX + (int)(i * tw), i == tab ? 6 : 9, (int)tw + 1, i == tab ? 32 : 34, i == tab, false);
		for (int i = 0; i < types; ++i)
			if ((i == type) == (pass == 1)) drawTab(i == type ? 6 : 9, PY + 2 + i * 32, i == type ? 34 : 36, 32, i == type, true);
	}
	if (type == 0) for (int i = 0; i < count; ++i) drawTabIcon(i, PX + (int)(i * tw + tw / 2) - 8, i == tab ? 13 : 15);
	ItemInstance bench(station == STONECUTTER ? Tile::stonecutterBench : Tile::workBench), dye(Item::dye_powder, 1, 6);
	item(minecraft, &bench, 14, PY + 10.0f, false);
	if (types > 1) item(minecraft, &dye, type == 1 ? 14.0f : 17.0f, PY + 42.0f, false);

	const std::string heading = station == STONECUTTER ? "Stonecutter" : type == 1 ? "Dyes" : CRAFT_NAMES[tab];
	text(minecraft, heading, PX + PW / 2 - font->width(heading) / 2, PY + 13);

	std::vector<Group>& list = groups();
	slots(minecraft, SX, SY, STRIP, 1, CELL);
	for (int i = 0; i < STRIP && scroll + i < (int)list.size(); ++i) {
		const Choice& c = list[scroll + i].choices[list[scroll + i].selected];
		item(minecraft, &c.result, SX + i * CELL + 3.0f, SY + 3.0f, false);
		if (!c.can) rect(SX + i * CELL + 1.0f, SY + 1.0f, CELL - 2, CELL - 2, FADE);
	}
	if (scroll > 0) text(minecraft, "<", PX + 1, SY + 7);
	if (scroll + STRIP < (int)list.size()) text(minecraft, ">", PX + PW - 7, SY + 7);

	inset(PX + 5.0f, (float)by, (float)half, (float)bh);
	inset(PX + 7.0f + half, (float)by, (float)half, (float)bh);

	// left: what it takes and what it makes
	Group* g = current();
	const int size = station == HAND ? 2 : 3, gx = PX + 13 + (3 - size) * 9, gy = by + 24 + (3 - size) * 9, rx = PX + 97, ry = by + 37;
	slots(minecraft, gx, gy, size, size);
	rect(PX + 73.0f, ry + 12.0f, 11, 4, 0xff8b8b8b);
	for (int i = 0; i < 7; ++i) rect(PX + 84.0f + i, ry + 7.0f + i, 1, 14.0f - i * 2, 0xff8b8b8b);
	slots(minecraft, rx, ry, 1, 1, 28);
	if (g) {
		const Choice& c = g->choices[g->selected];
		text(minecraft, c.name, PX + 5 + (half - font->width(c.name)) / 2, by + 9);
		ItemInstance grid[9];
		c.recipe->getLayout(grid, size);
		std::map<int, int> used;
		for (int i = 0; i < 9; ++i) {
			ItemInstance need = grid[i];
			if (need.isNull()) continue;
			const float cx = gx + i % size * 18 + 1.0f, cy = gy + i / size * 18 + 1.0f;
			const bool have = ++used[need.id * 256 + (need.getAuxValue() & 255)] <= countOf(need);
			if (need.getAuxValue() == Recipe::ANY_AUX_VALUE) need.setAuxValue(0);
			need.count = 1;
			if (!have) missing(cx, cy, 16);
			item(minecraft, &need, cx, cy, false);
			if (!have) warning(cx, cy);
		}
		if (!c.can) missing(rx + 1.0f, ry + 1.0f, 26);
		item(minecraft, &c.result, rx + 6.0f, ry + 6.0f);
		if (!c.can) warning(rx + 2.0f, ry + 2.0f);
	}

	// right: what you have
	Inventory* inv = minecraft->player->inventory;
	const int ic = 14, ix = PX + 7 + half + (half - 9 * ic) / 2, iy = by + 22;
	text(minecraft, "Inventory", PX + 7 + half + (half - font->width("Inventory")) / 2, by + 9);
	slots(minecraft, ix, iy, 9, 3, ic);
	slots(minecraft, ix, iy + 3 * ic + 4, 9, 1, ic);
	for (int i = 0; i < 36; ++i) {
		const ItemInstance* it = inv->getItem(Inventory::MAX_SELECTION_SIZE + (i < 27 ? i + 9 : i - 27));
		if (!it || it->isNull()) continue;
		glPushMatrix2();
		glTranslatef2(ix + 1.0f + i % 9 * ic, iy + 1.0f + i / 9 * ic + (i >= 27 ? 4 : 0), 0);
		glScalef2(0.75f, 0.75f, 1);
		item(minecraft, it, 0, 0);
		glPopMatrix2();
	}

	// the chosen column, standing proud of the strip
	if (g) {
		const int x = SX + (column - scroll) * CELL, k = g->choices.size();
		if (k > 1) {
			glClear(GL_DEPTH_BUFFER_BIT);
			panel(minecraft, x - 4, SY - 34, CELL + 8, CELL + 68);
			slots(minecraft, x, SY - CELL, 1, 3, CELL);
			for (int d = -1; d <= 1; ++d) {
				const Choice& c = g->choices[(g->selected + k + d) % k];
				item(minecraft, &c.result, x + 3.0f, SY + 3.0f + d * CELL, false);
				if (!c.can) rect(x + 1.0f, SY + 1.0f + d * CELL, CELL - 2, CELL - 2, FADE);
			}
			chevron(x + CELL / 2.0f, SY - 29.0f, true);
			chevron(x + CELL / 2.0f, SY + CELL * 2 + 2.0f, false);
		}
		const float fx = x - 3.0f, fy = SY - 3.0f, n = CELL + 6;
		for (int i = 0; i < 3; ++i) {
			const unsigned c = i == 1 ? 0xff8fb08f : 0xff2f4a2f;
			const float o = (float)i, m = n - i * 2;
			rect(fx + o, fy + o, m, 1, c); rect(fx + o, fy + o + m - 1, m, 1, c);
			rect(fx + o, fy + o, 1, m, c); rect(fx + o + m - 1, fy + o, 1, m, c);
		}
	} else if (type == 0) {
		const char* none = "Needs a crafting table";
		text(minecraft, none, PX + PW / 2 - font->width(none) / 2, PY + 62, 0xff707070);
	}

	const int hy = height - safeY(height) - 11;
	int x = hint(minecraft, 16, hy, KEY_A, "Craft");
	x = hint(minecraft, x, hy, KEY_B, "Close");
	x = hint(minecraft, x, hy, KEY_Y, "Inventory");
	if (station == STONECUTTER) { glPopMatrix2(); return; }
	x = hint(minecraft, x, hy, KEY_X, type == 0 ? "Dyes" : "Items");
	if (type == 0) { x = hint(minecraft, x, hy, KEY_LT, ""); hint(minecraft, x, hy, KEY_RT, "Tab"); }
	glPopMatrix2();
}
