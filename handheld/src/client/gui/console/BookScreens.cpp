#include "BookScreens.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../player/LocalPlayer.h"
#include "../../renderer/gles.h"
#include "../../renderer/entity/MoreRenderers.h"
#include "../../../platform/time.h"
#include "../../../world/entity/player/Inventory.h"
#include "../../../world/item/JavaItems.h"
#include "../../../world/level/Commands.h"
#include "../../../world/level/Level.h"
#include "../../../world/level/tile/JavaTiles.h"
#include "../../../world/level/tile/entity/JavaTileEntity.h"

using namespace ConsoleGui;

//
// books. A page ends with a form feed, a line with a newline
//
void ConsoleBookScreen::init() {
	pages.assign(1, "");
	ItemInstance* it = minecraft->player->inventory->getSelected();
	written = !it || it->id != 386;
	const std::string s = it ? it->note() : "";
	for (unsigned i = 0; i < s.size(); ++i) if (s[i] == '\f') pages.push_back(""); else pages.back() += s[i];
	if (page >= (int)pages.size()) page = pages.size() - 1;
}

void ConsoleBookScreen::keep() {
	ItemInstance* it = minecraft->player->inventory->getSelected();
	if (!it || it->id != 386) return;
	while (pages.size() > 1 && pages.back().empty()) pages.pop_back();
	std::string s;
	for (unsigned i = 0; i < pages.size(); ++i) { if (i) s += '\f'; s += pages[i]; }
	it->setNote(s);
}

static ConsoleKeyboard::Lines rowsOf(const std::string& s, int n) {
	ConsoleKeyboard::Lines l(1);
	for (unsigned i = 0; i < s.size(); ++i) if (s[i] == '\n') l.push_back(""); else l.back() += s[i];
	l.resize(n);
	return l;
}

void ConsoleBookScreen::render(int xm, int ym, float a) {
	const int x = (width - 146) / 2, y = 14;
	image(minecraft, "gui/book.png", (float)x, (float)y, 20, 1, 146, 180);
	char n[32]; sprintf(n, "Page %d of %d", page + 1, (int)pages.size());
	text(minecraft, n, x + 130 - font->width(n), y + 15, 0xff000000);
	const ConsoleKeyboard::Lines l = rowsOf(pages[page], ROWS);
	for (int i = 0; i < ROWS; ++i) text(minecraft, l[i], x + 16, y + 31 + i * 13, 0xff000000);
	ItemInstance* it = minecraft->player->inventory->getSelected();
	if (written && it && it->name) plate(minecraft, it->getName(), width / 2, y + 184);
	const int hy = height - safeY(height) - 11;
	int hx = safeX(width) + 4;
	if (!written) { hx = hint(minecraft, hx, hy, KEY_A, "Write"); hx = hint(minecraft, hx, hy, KEY_X, "Sign"); }
	hx = hint(minecraft, hx, hy, KEY_B, "Close");
	hx = hint(minecraft, hx, hy, KEY_LT, ""); hint(minecraft, hx, hy, KEY_RT, "Page");
}

bool ConsoleBookScreen::padEvent(int e) {
	Minecraft* mc = minecraft;
	const int at = page;
	if (e == PAD_B) { keep(); mc->setScreen(NULL); return true; }
	if ((e == PAD_LEFT || e == PAD_PREV) && page > 0) { --page; click(mc); }
	if (e == PAD_RIGHT || e == PAD_NEXT) {
		if (page + 1 < (int)pages.size()) { ++page; click(mc); }
		else if (!written && page + 1 < PAGES && !pages[page].empty()) { pages.push_back(""); ++page; click(mc); }
	}
	if (written) return true;
	if (e == PAD_A) {
		keep();
		std::vector<std::string> all = pages;
		all.resize(at + 1);
		const std::vector<std::string> whole = pages;
		mc->setScreen(new ConsoleKeyboard("Write", rowsOf(pages[at], 4), 38, [mc, at, whole](const ConsoleKeyboard::Lines& typed) {
			// four typed lines of up to 38 become the page's rows
			std::vector<std::string> now = whole;
			std::string s; int rows = 0;
			for (unsigned i = 0; i < typed.size(); ++i) {
				std::string left = typed[i];
				do {
					size_t cut = left.size();
					if (cut > WIDE) { cut = left.rfind(' ', WIDE); if (cut == std::string::npos || !cut) cut = WIDE; }
					if (rows++) s += '\n';
					s += left.substr(0, cut);
					left = cut < left.size() ? left.substr(cut + (left[cut] == ' ')) : "";
				} while (!left.empty() && rows < ROWS);
			}
			while (!s.empty() && s[s.size() - 1] == '\n') s.erase(s.size() - 1);
			if (at < (int)now.size()) now[at] = s;
			ItemInstance* it = mc->player->inventory->getSelected();
			if (it && it->id == 386) { std::string whole_; for (unsigned i = 0; i < now.size(); ++i) { if (i) whole_ += '\f'; whole_ += now[i]; } it->setNote(whole_); }
			mc->setScreen(new ConsoleBookScreen(at));
		}));
		return true;
	}
	if (e == PAD_X) {
		keep();
		mc->setScreen(new ConsoleKeyboard("Title (it can't be changed once signed)", ConsoleKeyboard::Lines(1), 16, [mc](const ConsoleKeyboard::Lines& typed) {
			ItemInstance* it = mc->player->inventory->getSelected();
			if (it && it->id == 386 && !typed[0].empty()) { const std::string s = it->note(); *it = ItemInstance(387, 1, 0); it->setNote(s); it->setGiven(typed[0]); mc->setScreen(NULL); return; }
			mc->setScreen(new ConsoleBookScreen());
		}));
	}
	return true;
}

//
// command blocks
//
void ConsoleCommandScreen::init() {
	entries.clear();
	JavaTileEntity* e = JavaBoxes::java(minecraft->level, bx, by, bz);
	if (!e) { minecraft->setScreen(NULL); return; }
	const int t = minecraft->level->getTile(bx, by, bz);
	title = t == JavaId::COMMAND ? "Impulse Command Block" : t == JavaId::COMMAND_REPEAT ? "Repeating Command Block" : "Chain Command Block";
	add(1, "Set Command");
	if (t != JavaId::COMMAND) add(2, e->v[2] ? "Always Active" : "Needs Redstone");
	add(3, minecraft->level->getData(bx, by, bz) & 8 ? "Conditional" : "Unconditional");
	add(4, "Try It");
	add(5, "Done");
}

void ConsoleCommandScreen::drawHeader() {
	centered(minecraft, title, width / 2, 24);
	JavaTileEntity* e = JavaBoxes::java(minecraft->level, bx, by, bz);
	rect(width / 2 - 130.0f, 40, 260, 14, 0xc0000000);
	std::string s = e ? ItemInstance::words(e->words) : "";
	while (font->width(s) > 250) s.erase(0, 1);
	text(minecraft, s.empty() ? "no command" : s, width / 2 - 126, 43, s.empty() ? 0xff808080 : 0xffffffff, true);
	if (!said.empty()) centered(minecraft, said, width / 2, 60, 0xffffff80);
}

void ConsoleCommandScreen::chosen(int id) {
	Minecraft* mc = minecraft;
	JavaTileEntity* e = JavaBoxes::java(mc->level, bx, by, bz);
	if (!e) { mc->setScreen(NULL); return; }
	const int x = bx, y = by, z = bz;
	if (id == 1) {
		mc->setScreen(new ConsoleKeyboard("Command", ConsoleKeyboard::Lines(1, ItemInstance::words(e->words)), 80, [mc, x, y, z](const ConsoleKeyboard::Lines& l) {
			if (JavaTileEntity* e = JavaBoxes::java(mc->level, x, y, z)) { std::string s = l[0]; if (!s.empty() && s[0] == '/') s.erase(0, 1); e->words = ItemInstance::wordsId(s); e->setChanged(); }
			mc->setScreen(new ConsoleCommandScreen(x, y, z));
		}));
		return;
	}
	if (id == 2) { e->v[2] = !e->v[2]; e->setChanged(); }
	if (id == 3) { mc->level->setData(x, y, z, mc->level->getData(x, y, z) ^ 8); mc->level->setTilesDirty(x, y, z, x, y, z); }
	if (id == 4) {
		said = "";
		const int n = Commands::run(mc->level, x + 0.5f, (float)y, z + 0.5f, ItemInstance::words(e->words), said);
		if (mc->screen != this) return; // the command opened something else
		if (said.empty()) said = n ? "It worked" : "Nothing happened";
	}
	if (id == 5) { mc->setScreen(NULL); return; }
	const int f = focus; init(); focus = f;
}

bool ConsoleCommandScreen::padEvent(int e) { if (e == PAD_B) { minecraft->setScreen(NULL); return true; } return ConsoleMenu::padEvent(e); }

//
// structure blocks
//
void ConsoleStructureScreen::init() {
	entries.clear();
	JavaTileEntity* e = JavaBoxes::java(minecraft->level, bx, by, bz);
	if (!e) { minecraft->setScreen(NULL); return; }
	title = "Structure Block";
	char s[40];
	const std::string name = ItemInstance::words(e->words);
	add(1, "Name: " + (name.empty() ? std::string("a") : name));
	static const char* const N[] = { "Width", "Height", "Depth" };
	for (int i = 0; i < 3; ++i) { sprintf(s, "%s: %d", N[i], e->v[i]); add(2 + i, s); }
	add(5, "Save");
	add(6, "Load");
}

void ConsoleStructureScreen::drawHeader() {
	centered(minecraft, title, width / 2, 24);
	centered(minecraft, said.empty() ? "The box starts one block east and south" : said, width / 2, 40, 0xffffff80);
}

void ConsoleStructureScreen::adjusted(int id, int dir) {
	JavaTileEntity* e = JavaBoxes::java(minecraft->level, bx, by, bz);
	if (!e || id < 2 || id > 4) return;
	e->v[id - 2] = (e->v[id - 2] + dir + 31) % 32 + (0);
	if (e->v[id - 2] == 0) e->v[id - 2] = dir > 0 ? 1 : 31;
	e->setChanged();
	click(minecraft);
	const int f = focus; init(); focus = f;
}

void ConsoleStructureScreen::chosen(int id) {
	Minecraft* mc = minecraft;
	JavaTileEntity* e = JavaBoxes::java(mc->level, bx, by, bz);
	if (!e) { mc->setScreen(NULL); return; }
	const int x = bx, y = by, z = bz;
	const std::string name = ItemInstance::words(e->words);
	if (id == 1) mc->setScreen(new ConsoleKeyboard("Structure Name", ConsoleKeyboard::Lines(1, name), 16, [mc, x, y, z](const ConsoleKeyboard::Lines& l) {
			if (JavaTileEntity* e = JavaBoxes::java(mc->level, x, y, z)) { e->words = ItemInstance::wordsId(l[0]); e->setChanged(); }
			mc->setScreen(new ConsoleStructureScreen(x, y, z));
		}));
	else if (id < 5) adjusted(id, 1);
	else if (id == 5) said = Commands::saveStructure(mc->level, name, x + 1, y, z + 1, e->v[0], e->v[1], e->v[2]) ? "Saved" : "It could not be saved";
	else said = Commands::loadStructure(mc->level, name, x + 1, y, z + 1) ? "Loaded" : "There is no structure with that name";
}

bool ConsoleStructureScreen::padEvent(int e) { if (e == PAD_B) { minecraft->setScreen(NULL); return true; } return ConsoleMenu::padEvent(e); }

//
// banners
//
int ConsoleBannerScreen::dyes(int c) {
	Inventory* inv = minecraft->player->inventory;
	int n = 0;
	for (int i = Inventory::MAX_SELECTION_SIZE; i < inv->getContainerSize(); ++i) { ItemInstance* it = inv->getItem(i); if (it && !it->isNull() && it->id == 351 && it->getAuxValue() == 15 - c) n += it->count; }
	return n;
}

static char colorChar(int c) { return (char)(c < 10 ? '0' + c : 'a' + c - 10); }

void ConsoleBannerScreen::render(int xm, int ym, float a) {
	ItemInstance* it = minecraft->player->inventory->getSelected();
	if (!it || it->id != 425) { minecraft->setScreen(NULL); return; }
	const int w = 220, x = (width - w) / 2, y = 36;
	panel(minecraft, x, y, w, 150);
	text(minecraft, "Banner", x + w / 2 - font->width("Banner") / 2, y + 7);
	const std::string now = it->note(), next = now + (char)('A' + pattern) + colorChar(color);
	rect(x + 14.0f, y + 22.0f, 66, 118, 0xff373737); rect(x + 15.0f, y + 23.0f, 64, 116, 0xff101010);
	MoreRenderers::guiBanner(x + 47.0f, y + 30.0f, 2.5f, it->getAuxValue() & 15, now.size() >= 12 ? now : next);
	text(minecraft, "Pattern", x + 92, y + 26);
	wrapped(minecraft, JavaItems::patternName((char)('A' + pattern), colorChar(color)), x + 92, y + 38, 118, 0xff202080);
	text(minecraft, "Dye", x + 92, y + 66);
	for (int c = 0; c < 16; ++c) {
		const float cx = x + 92.0f + c % 8 * 14, cy = y + 78.0f + c / 8 * 14;
		if (c == color) rect(cx - 1, cy - 1, 14, 14, 0xffffffff);
		rect(cx, cy, 12, 12, 0xff000000 | JavaItems::dye(c));
	}
	char s[40];
	if (minecraft->player->abilities.instabuild) sprintf(s, "No dye needed"); else sprintf(s, "You have %d", dyes(color));
	text(minecraft, s, x + 92, y + 110);
	sprintf(s, "%d of 6 layers", (int)now.size() / 2);
	text(minecraft, s, x + 92, y + 124);
	const int hy = height - safeY(height) - 11;
	int hx = safeX(width) + 4;
	hx = hint(minecraft, hx, hy, KEY_A, "Dye");
	hx = hint(minecraft, hx, hy, KEY_X, "Wash");
	hx = hint(minecraft, hx, hy, KEY_LT, ""); hx = hint(minecraft, hx, hy, KEY_RT, "Colour");
	hint(minecraft, hx, hy, KEY_B, "Exit");
}

bool ConsoleBannerScreen::padEvent(int e) {
	const int n = JavaItems::patternCount();
	Player* p = minecraft->player;
	ItemInstance* it = p->inventory->getSelected();
	if (e == PAD_B || !it || it->id != 425) { minecraft->setScreen(NULL); return true; }
	switch (e) {
	case PAD_LEFT: case PAD_UP: pattern = (pattern + n - 1) % n; break;
	case PAD_RIGHT: case PAD_DOWN: pattern = (pattern + 1) % n; break;
	case PAD_PREV: color = (color + 15) & 15; break;
	case PAD_NEXT: color = (color + 1) & 15; break;
	case PAD_X: if (!it->text) return true; it->text = 0; break;
	case PAD_A: {
		std::string now = it->note();
		if (now.size() >= 12 || (!p->abilities.instabuild && dyes(color) < 1)) return true;
		if (!p->abilities.instabuild) p->inventory->removeResource(ItemInstance(351, 1, 15 - color));
		now += (char)('A' + pattern); now += colorChar(color);
		it->setNote(now);
		break;
	}
	default: return true;
	}
	click(minecraft);
	return true;
}
