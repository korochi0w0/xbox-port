#include "MenuScreens.h"
#include "../../../network/LinkPlay.h"
#include "../../../network/Wire.h"
#include "Tutorial.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../screens/ProgressScreen.h"
#include "../../../platform/time.h"
#include "../../../util/StringUtils.h"
#include "../../../world/Difficulty.h"
#include "../../../world/level/LevelSettings.h"
#include "../../../world/level/Level.h"
#include <set>
#include <cctype>
#include <cstdlib>
#include <algorithm>
#include "../../renderer/LevelRenderer.h"
#include "../../../util/Mth.h"
#include "../../renderer/Textures.h"
#include "../../player/LocalPlayer.h"
#include "../../../platform/xbox/xbox_pad.h"
#include "../../../world/level/LevelConstants.h"
#include "../../../world/level/biome/BiomeSource.h"

using namespace ConsoleGui;
/// Screens laid out for a 4:3 picture stay in the middle of a wider one
static int side(int width) { return Mth::Max(0, (width - 320) / 2); }
static const int ROWS = 6, STEP = 23, BUTTON_W = 200;

//
// Menu base
//
void ConsoleMenu::drawBackdrop() {
	if (minecraft->level) rect(0, 0, (float)width, (float)height, 0xa0000000);
	else panorama(minecraft);
}

void ConsoleMenu::drawHeader() { centered(minecraft, title, width / 2, 32); }

void ConsoleMenu::drawHints() {
	const int x = hint(minecraft, safeX(width) + 4, height - 22, KEY_A, "Select");
	hint(minecraft, x, height - 22, KEY_B, "Back");
}

void ConsoleMenu::render(int xm, int ym, float a) {
	drawBackdrop();
	drawHeader();
	for (int i = 0; i < ROWS && first + i < (int)entries.size(); ++i) {
		const Entry& e = entries[first + i];
		button(minecraft, (width - BUTTON_W) / 2, top() + i * STEP, BUTTON_W, e.label, first + i == focus, e.active);
	}
	more((width + BUTTON_W) / 2, top() + ROWS * STEP, first > 0, first + ROWS < (int)entries.size());
	drawHints();
}

bool ConsoleMenu::padEvent(int e) {
	const int n = entries.size();
	if (n == 0) return false;
	if (e == PAD_UP || e == PAD_DOWN) {
		const int step = e == PAD_UP ? n - 1 : 1;
		int next = focus;
		do next = (next + step) % n; while (!entries[next].active && next != focus);
		if (next != focus) click(minecraft);
		focus = next;
		if (focus < first) first = focus;
		if (focus >= first + ROWS) first = focus - ROWS + 1;
		return true;
	}
	if (!entries[focus].active) return false;
	const int id = entries[focus].id;
	if (e == PAD_LEFT || e == PAD_RIGHT) { adjusted(id, e == PAD_LEFT ? -1 : 1); return true; }
	if (e == PAD_A) { click(minecraft); chosen(id); return true; }
	return false;
}

//
// Title
//
void ConsoleMainMenu::init() {
	entries.clear();
	add(1, "Play Game");
	add(2, "Help & Options");
	add(4, "Exit Game");
	if (!line.empty()) return;
	line = "Now on the big black box!";
	BinaryBlob file = minecraft->platform()->readAssetFile("texts/splashes.txt");
	if (!file.data) return;
	std::vector<std::string> all(1);
	for (int i = 0; i < (int)file.size; ++i) { const char c = (char)file.data[i]; if (c == '\n') all.push_back(""); else if (c != '\r') all.back() += c; }
	delete[] file.data;
	while (!all.empty() && all.back().empty()) all.pop_back();
	if (!all.empty()) line = all[(unsigned)getEpochTimeS() % all.size()];
}

void ConsoleMainMenu::drawHeader() {
	logo(minecraft, width / 2, 24);
	splash(minecraft, line, width / 2 + 88, 72);
}

void ConsoleMainMenu::drawHints() { hint(minecraft, safeX(width) + 4, height - 22, KEY_A, "Select"); }

void ConsoleMainMenu::chosen(int id) {
	if (id == 1) minecraft->screenChooser.setScreen(SCREEN_SELECTWORLD);
	if (id == 2) minecraft->setScreen(new ConsoleHelp());
	if (id == 4) minecraft->quit();
}

bool ConsoleMainMenu::padEvent(int e) { return ConsoleMenu::padEvent(e) || true; }

//
// Worlds
//
static void askDelete(Minecraft* mc, const LevelSummary& l) {
	mc->setScreen(new ConsoleDialog("Delete Save", "Are you sure you want to delete '" + l.name + "'? It will be lost forever!", ConsoleDialog::options("Cancel", "Delete"), [mc, l](int n) {
		if (n == 1) mc->getLevelSource()->deleteLevel(l.id);
		mc->screenChooser.setScreen(SCREEN_SELECTWORLD);
	}));
}

static const char* const TABS[] = { "Load", "Create", "Join" };
static const int LIST_Y = 40, LIST_W = 240, LIST_H = 170, LIST_ROWS = 6;
static const int GRASS = 3, CRAFTING_TABLE = 43, NO_ICON = -1; // block faces in terrain.png

void ConsoleTabs::addRow(int id, int tile, const std::string& label, const std::string& value) {
	add(id, label);
	Row r = { tile, value };
	rows.push_back(r);
}

void ConsoleTabs::render(int xm, int ym, float a) {
	const int LIST_X = (width - LIST_W) / 2;
	drawBackdrop();
	tabbed(minecraft, LIST_X, LIST_Y, LIST_W, LIST_H, TABS, 3, tab);
	for (int i = 0; i < LIST_ROWS && first + i < (int)entries.size(); ++i)
		row(minecraft, LIST_X + 9, LIST_Y + 9 + i * 23, LIST_W - 18, rows[first + i].tile, entries[first + i].label, rows[first + i].value, first + i == focus);
	if (entries.empty()) drawEmpty();
	more(LIST_X + LIST_W - 8, LIST_Y + LIST_H - 12, first > 0, first + LIST_ROWS < (int)entries.size());
	hint(minecraft, LIST_X - 15, LIST_Y - 13, KEY_LT, "");
	hint(minecraft, LIST_X + LIST_W + 3, LIST_Y - 13, KEY_RT, "");
	drawHints();
}

void ConsoleTabs::drawHints() {
	const int LIST_X = (width - LIST_W) / 2;
	const int x = hint(minecraft, LIST_X, height - 24, KEY_A, "Select");
	hint(minecraft, x, height - 24, KEY_B, "Back");
}

bool ConsoleTabs::padEvent(int e) {
	if (e == PAD_PREV || e == PAD_NEXT) {
		const int next = tab + (e == PAD_NEXT ? 1 : -1);
		if (next < LOAD || next > JOIN) return true;
		click(minecraft);
		minecraft->setScreen(new ConsoleWorldList((Tab)next));
		return true;
	}
	return ConsoleMenu::padEvent(e);
}

static std::string trimmed(Minecraft* mc, std::string s, int w) {
	if (mc->font->width(s) <= w) return s;
	while (!s.empty() && mc->font->width(s + "...") > w) s.erase(s.size() - 1);
	return s + "...";
}

void ConsoleWorldList::init() {
	clearRows();
	levels.clear();
	LevelSummaryList all;
	minecraft->getLevelSource()->getLevelList(all);
	std::sort(all.begin(), all.end());
	for (unsigned i = 0; i < all.size(); ++i) if (all[i].id != LevelStorageSource::TempLevelId) levels.push_back(all[i]);
	if (choose) { tab = levels.empty() ? CREATE : LOAD; choose = false; }
	if (tab == CREATE) {
		addRow(1, GRASS, "Create New World");
		addRow(2, CRAFTING_TABLE, "Play Tutorial");
	}
	if (tab == LOAD)
		for (unsigned i = 0; i < levels.size(); ++i)
			addRow(i, levels[i].id == Tutorial::WORLD ? CRAFTING_TABLE : GRASS, trimmed(minecraft, levels[i].name, 128),
				levels[i].gameType == GameType::Creative ? "Creative" : "Survival");
	focus = first = 0;
	if (tab == JOIN) listGames();
}

void ConsoleWorldList::listGames() {
	Link::look(minecraft);
	const std::vector<Link::Game>& g = Link::games();
	std::vector<unsigned> now;
	for (unsigned i = 0; i < g.size(); ++i) now.push_back(g[i].address * 8 + g[i].players);
	if (now == addresses && entries.size() == g.size()) return;
	addresses = now;
	clearRows();
	for (unsigned i = 0; i < g.size(); ++i) { char s[16]; sprintf(s, "%d / %d", g[i].players, Link::GUESTS + 1); addRow(i, GRASS, trimmed(minecraft, g[i].name, 160), s); }
	focus = Mth::clamp(focus, 0, Mth::Max(0, (int)entries.size() - 1));
}

void ConsoleWorldList::tick() { if (tab == JOIN) listGames(); }

void ConsoleWorldList::drawEmpty() {
	const int LIST_X = (width - LIST_W) / 2;
	const int x = LIST_X + 16, y = LIST_Y + 18, w = LIST_W - 32;
	if (tab == LOAD) wrapped(minecraft, "There are no saved worlds yet. Make one on the Create tab.", x, y, w);
	if (tab != JOIN) return;
	const Wire::State s = Wire::state();
	wrapped(minecraft, !Link::news().empty() ? Link::news() : s == Wire::NO_CABLE ? "No network was found. Check the network cable, then start the game again." : s != Wire::READY ? "Switching the network on..."
		: "Looking for games on this network... On the console that has the world, turn Online Game on with Y on the Load tab.", x, y, w);
}

void ConsoleWorldList::load(const LevelSummary& l) {
	minecraft->selectLevel(l.id, l.name, LevelSettings::None());
	minecraft->hostMultiplayer();
	minecraft->setScreen(new ProgressScreen());
}

/// Goes on with the tutorial world if there is one; deleting it on Load starts over
void ConsoleWorldList::tutorial() {
	for (unsigned i = 0; i < levels.size(); ++i) if (levels[i].id == Tutorial::WORLD) { const LevelSummary l = levels[i]; load(l); return; }
	Minecraft* mc = minecraft;
	mc->selectLevel(Tutorial::WORLD, "Tutorial", LevelSettings(Tutorial::SEED, GameType::Survival));
	mc->level->getLevelData()->setTutorialStep(1);
	mc->hostMultiplayer();
	mc->setScreen(new ProgressScreen());
}

void ConsoleWorldList::chosen(int id) {
	if (tab == JOIN) { if (id < (int)Link::games().size()) Link::join(minecraft, Link::games()[id].address); return; }
	if (tab == LOAD) { const LevelSummary l = levels[id]; load(l); return; }
	if (id == 1) minecraft->setScreen(new ConsoleCreateWorld(true));
	if (id == 2) tutorial();
}

bool ConsoleWorldList::padEvent(int e) {
	if (e == PAD_B) { minecraft->screenChooser.setScreen(SCREEN_STARTMENU); return true; }
	if (e == PAD_X && tab == LOAD && !entries.empty()) { askDelete(minecraft, levels[entries[focus].id]); return true; }
	if (e == PAD_Y && tab == LOAD) { minecraft->options.online = !minecraft->options.online; minecraft->options.save(); click(minecraft); return true; }
	return ConsoleTabs::padEvent(e);
}

void ConsoleWorldList::drawHints() {
	const int LIST_X = (width - LIST_W) / 2;
	int x = LIST_X;
	if (!entries.empty()) x = hint(minecraft, x, height - 24, KEY_A, "Select");
	x = hint(minecraft, x, height - 24, KEY_B, "Back");
	if (tab == LOAD && !entries.empty()) x = hint(minecraft, x, height - 24, KEY_X, "Delete");
	if (tab == LOAD) hint(minecraft, x, height - 24, KEY_Y, minecraft->options.online ? "Online Game: On" : "Online Game: Off");
}

//
// A list of all kinds of things
//
int ConsoleList::heightOf(Kind k) {
	static const signed char H[] = { 6, 11, 12, 19, 18, 18, 18, 18, 27 };
	return H[k];
}

ConsoleList::Item& ConsoleList::add(Kind kind, int id, const std::string& text, bool active) {
	Item it = { kind, id, text, "", false, active, 0, KEY_NONE };
	items.push_back(it);
	return items.back();
}

static bool focusable(int kind) { return kind == 2 || kind == 3 || kind == 4 || kind == 5 || kind == 7; } // CHECK, BUTTON, SLIDER, KEYS, FIELD

void ConsoleList::show() {
	int total = 0;
	for (unsigned i = 0; i < items.size(); ++i) total += heightOf(items[i].kind);
	if (focus < 0) for (focus = 0; focus < (int)items.size() - 1 && !focusable(items[focus].kind); ++focus) {}
	focus = Mth::clamp(focus, 0, Mth::Max(0, (int)items.size() - 1));
	if (total <= ph - 12) { first = 0; return; }
	const int room = ph - 21;
	if (focus < first) first = focus;
	while (first > 0 && focus - first < 2 && !focusable(items[first - 1].kind)) --first; // its heading too
	for (;;) {
		int y = 0;
		for (int i = first; i <= focus; ++i) y += heightOf(items[i].kind);
		if (y <= room || first >= focus) break;
		++first;
	}
}

void ConsoleList::drawBackdrop() {
	if (minecraft->level) rect(0, 0, (float)width, (float)height, 0xa0000000);
	else panorama(minecraft);
}

void ConsoleList::drawPanel() { panel(minecraft, px, py, pw, ph); }

void ConsoleList::drawItem(const Item& it, int x, int y, int w, bool on) {
	switch (it.kind) {
	case LABEL:  text(minecraft, it.text, x, y + 1, it.active ? 0xff303030 : 0xff747474); break;
	case CHECK:  check(minecraft, x, y, it.text, it.on, on, it.active); break;
	case BUTTON: bar(minecraft, x, y, w, 17, it.text, on, it.active); break;
	case SLIDER: slider(minecraft, x, y + 1, w, it.text, it.at, on); break;
	case FIELD:  field(minecraft, x, y, w, it.text, on); break;
	case KEYS: {
		bar(minecraft, x, y, w, 17, it.text, on, true, true);
		if (it.key >= 0 && it.key < 32) {
			const Key k = keyOf(it.key);
			hint(minecraft, x + w - 19, y + 3, k, "");
			if (k == KEY_PAD) text(minecraft, keyName(it.key), x + w - 23 - font->width(keyName(it.key)), y + 5, on ? 0xffffff20 : 0xfff0f0f0, true);
		} else { const char* s = it.key == 99 ? "..." : "NONE"; text(minecraft, s, x + w - 7 - font->width(s), y + 5, on ? 0xffffff20 : 0xfff0f0f0, true); }
		break;
	}
	case FIXED:
		rect((float)x, (float)y, (float)w, 17, 0xff505050); rect(x + 1.0f, y + 1.0f, w - 1.0f, 16, 0xffffffff); rect(x + 1.0f, y + 1.0f, w - 2.0f, 15, 0xffb4b4b4);
		text(minecraft, it.text, x + 6, y + 5, 0xff303030);
		hint(minecraft, x + w - 19, y + 3, (Key)it.key, "");
		break;
	default: break;
	}
}

void ConsoleList::render(int xm, int ym, float a) {
	drawBackdrop();
	drawAround();
	drawPanel();
	show();
	int y = py + 7, i = first, total = 0;
	for (unsigned k = 0; k < items.size(); ++k) total += heightOf(items[k].kind);
	const int bottom = py + ph - (total <= ph - 12 ? 5 : 14);
	for (; i < (int)items.size() && y + heightOf(items[i].kind) <= bottom + 1; ++i) {
		drawItem(items[i], px + 8, y, pw - 16, i == focus);
		y += heightOf(items[i].kind);
	}
	more(px + pw - 7, py + ph - 11, first > 0, i < (int)items.size());
	drawHints();
}

void ConsoleList::drawHints() {
	const int x = hint(minecraft, safeX(width) + 4, height - 22, KEY_A, "Select");
	hint(minecraft, x, height - 22, KEY_B, "Back");
}

bool ConsoleList::padEvent(int e) {
	const int n = items.size();
	if (e == PAD_B) { click(minecraft); back(); return true; }
	if (n == 0) return true;
	show();
	if (e == PAD_UP || e == PAD_DOWN) {
		int next = focus;
		do next = (next + (e == PAD_UP ? n - 1 : 1)) % n; while (!focusable(items[next].kind) && next != focus);
		if (next != focus) click(minecraft);
		focus = next;
		if (e == PAD_DOWN && focus < first) first = 0;
		show();
		return true;
	}
	const Item it = items[focus];
	if (!it.active) return true;
	if ((e == PAD_LEFT || e == PAD_RIGHT) && it.kind == SLIDER) { click(minecraft); adjusted(it.id, e == PAD_LEFT ? -1 : 1); return true; }
	if (e == PAD_A) { click(minecraft); chosen(it.id); return true; }
	return true;
}

//
// Questions
//
std::vector<std::string> ConsoleDialog::options(const char* a, const char* b, const char* c) {
	std::vector<std::string> v(1, a);
	if (b) v.push_back(b);
	if (c) v.push_back(c);
	return v;
}

void ConsoleDialog::init() { page.set(minecraft, words, 172); }

void ConsoleDialog::render(int xm, int ym, float a) {
	if (!minecraft->level) panorama(minecraft);
	logo(minecraft, width / 2, 24);
	rect(0, 0, (float)width, (float)height, 0xd0000000);
	const int w = 192, h = 26 + page.lines.size() * 11 + 6 + buttons.size() * 21, x = (width - w) / 2, y = Mth::Max(40, (height - h) / 2 + 6);
	panel(minecraft, x, y, w, h);
	text(minecraft, title, x + 10, y + 9, 0xff303030);
	page.draw(minecraft, x + 10, y + 25, 200, 0, 0xff303030);
	for (unsigned i = 0; i < buttons.size(); ++i) bar(minecraft, x + 10, y + h - 6 - (buttons.size() - i) * 21, w - 20, 19, buttons[i], (int)i == focus);
	const int hx = hint(minecraft, safeX(width) + 4, height - 22, KEY_A, "Select");
	hint(minecraft, hx, height - 22, KEY_B, "Cancel");
}

bool ConsoleDialog::padEvent(int e) {
	const int n = buttons.size();
	if (e == PAD_UP || e == PAD_DOWN) { focus = (focus + (e == PAD_UP ? n - 1 : 1)) % n; click(minecraft); }
	if (e == PAD_A || e == PAD_B) {
		click(minecraft);
		const Answer f = answer; // it changes the screen, which deletes this one
		f(e == PAD_B ? -1 : focus);
	}
	return true;
}

//
// New world
//
static struct { std::string name, seed; bool creative, balanced; int rules; } s_new;
static const char* const DIFFICULTIES[] = { "Peaceful", "Easy", "Normal", "Hard" };
static const char* const SCALES[] = { "Small", "Medium", "Large" };
static const int FIRE_RULE = GameRule::DEFAULTS;

ConsoleCreateWorld::ConsoleCreateWorld(bool fresh) {
	if (!fresh) return;
	s_new.name = "New World";
	s_new.seed = "";
	s_new.creative = false;
	s_new.balanced = true;
	s_new.rules = FIRE_RULE;
}

void ConsoleCreateWorld::init() { place(side(width) + 16, 22, 176, 180); rebuild(); }

void ConsoleCreateWorld::build() {
	add(LABEL, 0, "World Name");
	add(FIELD, 1, s_new.name);
	Item& mode = add(SLIDER, 2, s_new.creative ? "Game Mode: Creative" : "Game Mode: Survival");
	mode.at = s_new.creative ? 1 : 0;
	const int d = minecraft->options.difficulty & 3;
	Item& hard = add(SLIDER, 3, std::string("Difficulty: ") + DIFFICULTIES[d]);
	hard.at = d / 3.0f;
	add(LABEL, 0, "Texture Packs");
	add(STRIP, 0, "");
	add(CHECK, 6, "Online Game").on = minecraft->options.online;
	add(GAP, 0, "");
	add(BUTTON, 4, "More Options");
	add(BUTTON, 5, "Create New World");
}

void ConsoleCreateWorld::drawItem(const Item& it, int x, int y, int w, bool on) {
	if (it.kind != STRIP) { ConsoleList::drawItem(it, x, y, w, on); return; }
	rect((float)x, (float)y, (float)w, 24, 0xff373737); rect(x + 1.0f, y + 1.0f, w - 1.0f, 23, 0xffffffff); rect(x + 1.0f, y + 1.0f, w - 2.0f, 22, 0xff8b8b8b);
	rect(x + 7.0f, y + 2.0f, 20, 20, 0xffffff20);
	icon(minecraft, "terrain.png", x + 8.0f, y + 3.0f, 18, 18, 3 / 16.0f, 0, 1 / 16.0f, 1 / 64.0f);
}

void ConsoleCreateWorld::drawAround() {
	const int o = side(width);
	slate(o + 190, 28, 114, 170);
	icon(minecraft, "terrain.png", o + 197.0f, 34, 20, 20, 3 / 16.0f, 0, 1 / 16.0f, 1 / 64.0f);
	text(minecraft, "Minecraft", o + 221, 35, 0xffffffff);
	wrapped(minecraft, "The classic Minecraft textures, icons and user interface!", o + 197, 60, 102, 0xffffffff);
	rect(o + 196.0f, 131, 102, 60, 0xffe8f0f0);
	icon(minecraft, "gui/preview.png", o + 197.0f, 132, 100, 58, 0, 0, 1, 1);
}

void ConsoleCreateWorld::adjusted(int id, int dir) {
	if (id == 2) s_new.creative = dir > 0;
	if (id == 3) { minecraft->options.difficulty = Mth::clamp((minecraft->options.difficulty & 3) + dir, 0, 3); minecraft->options.save(); }
	rebuild();
}

/// The seeds that have the most kinds of land in them, out of a few
static int balanced(int seed) {
	setWorldChunks(BIG_WORLD_CHUNKS);
	int best = seed, most = 0;
	for (int i = 0; i < (most >= 40 ? 4 : 8); ++i) { // a few more tries for a world without a mansion or a monument
		int worth;
		const int s = seed + i * 7919, n = BiomeSource::variety(s, s_new.rules >> GameRule::BIOME_SCALE & 3, &worth);
		const int score = n + (worth / 10 ? 20 + worth / 10 : 0) + (worth % 10 ? 20 + worth % 10 : 0);
		if (score > most) { most = score; best = s; }
	}
	return best;
}

static void createWorld(Minecraft* mc) {
	std::string name = Util::stringTrim(s_new.name), file;
	if (name.empty()) name = "New World";
	// folder name: only what every Xbox filesystem accepts
	for (unsigned i = 0; i < name.size(); ++i) if (isalnum((unsigned char)name[i]) || name[i] == ' ' || name[i] == '-') file += name[i];
	file = Util::stringTrim(file);
	if (file.empty()) file = "World";
	std::set<std::string> used;
	LevelSummaryList all;
	mc->getLevelSource()->getLevelList(all);
	for (unsigned i = 0; i < all.size(); ++i) used.insert(all[i].id);
	while (used.count(file)) file += "-";

	int seed = getEpochTimeS();
	const std::string typed = Util::stringTrim(s_new.seed);
	if (!typed.empty()) {
		char* end;
		const long n = strtol(typed.c_str(), &end, 10);
		seed = *end == 0 ? (int)n : Util::hashCode(typed);
	} else if (s_new.balanced && !(s_new.rules >> GameRule::SUPERFLAT & 1)) seed = balanced(seed);
	mc->selectLevel(file, name, LevelSettings(seed, s_new.creative ? GameType::Creative : GameType::Survival, s_new.rules));
	mc->hostMultiplayer();
	mc->setScreen(new ProgressScreen());
}

void ConsoleCreateWorld::chosen(int id) {
	Minecraft* mc = minecraft;
	if (id == 1) mc->setScreen(new ConsoleKeyboard("World Name", ConsoleKeyboard::Lines(1, s_new.name), 20,
		[mc](const ConsoleKeyboard::Lines& l) { s_new.name = l[0]; mc->setScreen(new ConsoleCreateWorld(false)); }));
	if (id == 2) { s_new.creative = !s_new.creative; rebuild(); }
	if (id == 3) { minecraft->options.difficulty = (minecraft->options.difficulty + 1) & 3; minecraft->options.save(); rebuild(); }
	if (id == 4) mc->setScreen(new ConsoleMoreOptions(0));
	if (id == 6) { minecraft->options.online = !minecraft->options.online; minecraft->options.save(); rebuild(); }
	if (id != 5) return;
	const bool host = s_new.rules >> GameRule::HOST_PRIVILEGES & 1;
	if (!s_new.creative && !host) { createWorld(mc); return; }
	mc->setScreen(new ConsoleDialog("Start Game", s_new.creative ? "This world is made in Creative Mode: everything is free, nothing hurts you and monsters leave you alone. Do you want to go on?"
		: "Host Privileges are on: the rules of this world can be changed while you play. Do you want to go on?", ConsoleDialog::options("OK", "Cancel"),
		[mc](int n) { if (n == 0) createWorld(mc); else mc->setScreen(new ConsoleCreateWorld(false)); }));
}

void ConsoleCreateWorld::back() { minecraft->setScreen(new ConsoleWorldList(ConsoleTabs::CREATE)); }

//
// More Options
//
struct RuleText { int rule; const char *name, *help; };
static const RuleText GAME_RULES[] = {
	{ GameRule::DAYLIGHT_CYCLE, "Daylight Cycle", "When disabled, the time of day will not change." },
	{ GameRule::WEATHER_CYCLE, "Weather Cycle", "When disabled, the weather will stay as it is." },
	{ GameRule::KEEP_INVENTORY, "Keep Inventory", "When enabled, players keep what they carry when they die." },
	{ GameRule::MOB_SPAWNING, "Mob Spawning", "When disabled, animals and monsters will not appear by themselves." },
	{ GameRule::MOB_GRIEFING, "Mob Griefing", "When disabled, mobs can't change blocks: Creepers leave no holes and Sheep leave the grass." },
	{ GameRule::MOB_LOOT, "Mob Loot", "When disabled, monsters and animals will not drop anything." },
	{ GameRule::TILE_DROPS, "Tile Drops", "When disabled, blocks will not drop anything when they are destroyed." },
	{ GameRule::NATURAL_REGENERATION, "Natural Regeneration", "When disabled, players will not regenerate health naturally." } };

void ConsoleMoreOptions::init() { place(side(width) + 16, 40, 172, 166); rebuild(); }

void ConsoleMoreOptions::build() {
	const int r = s_new.rules;
	#define TICK(id_, name_, on_, active_, help_) { Item& it = add(CHECK, id_, name_, active_); it.on = on_; it.help = help_; }
	if (page == 0) {
		add(LABEL, 0, "Seed for the World Generator");
		add(FIELD, 100, s_new.seed).help = "Enter a seed to generate the same terrain again. Leave blank for a random world.";
		add(LABEL, 0, "Leave blank for a random seed", false);
		TICK(101, "Find Balanced Seed", s_new.balanced, true, "When enabled, a few random seeds are tried and the one with the most kinds of land, an ocean monument and a mansion is taken.");
		add(GAP, 0, "");
		add(LABEL, 0, "Biome Scale");
		const int s = r >> GameRule::BIOME_SCALE & 3;
		Item& scale = add(SLIDER, 102, SCALES[s]);
		scale.at = s / 2.0f;
		scale.help = "How large the areas of one kind of land are.";
		TICK(GameRule::STRUCTURES, "Generate Structures", r >> GameRule::STRUCTURES & 1, true, "When enabled, structures such as Villages, Mineshafts and the Stronghold will generate in the world. Without the Stronghold there is no way to The End.");
		TICK(GameRule::BONUS_CHEST, "Bonus Chest", r >> GameRule::BONUS_CHEST & 1, true, "When enabled, a chest containing some useful items will be created near the player spawn point.");
		TICK(GameRule::SUPERFLAT, "Superflat World", r >> GameRule::SUPERFLAT & 1, true, "When enabled, a completely flat world will be generated in the Overworld.");
		Item& flat = add(BUTTON, 103, "Customize Superflat", false);
		flat.help = "Not in this version: a flat world has grass, two layers of dirt and bedrock.";
		add(GAP, 0, "");
		TICK(104, "Trust Players", false, false, "Not in this version: everybody who joins can build and dig.");
		TICK(GameRule::FIRE_SPREADS, "Fire Spreads", r >> GameRule::FIRE_SPREADS & 1, true, "When enabled, fire may spread to nearby flammable blocks.");
		TICK(GameRule::TNT_EXPLODES, "TNT Explodes", r >> GameRule::TNT_EXPLODES & 1, true, "When enabled, TNT will explode when activated.");
	} else {
		const bool host = r >> GameRule::HOST_PRIVILEGES & 1;
		TICK(110, "Online Game", minecraft->options.online, true, "When enabled, up to three other Xbox consoles on the same local network can join this world (System Link).");
		TICK(111, "Invite Only", false, false, "Not in this version: anybody on the local network can join.");
		TICK(112, "Allow friends of friends", false, false, "Not in this version: there are no friends lists.");
		TICK(113, "Player vs Player", true, false, "Players can always hurt each other in this version.");
		TICK(GameRule::HOST_PRIVILEGES, "Host Privileges", host, true, "When enabled, the five options under this one can be changed, here and from Host Options while you play.");
		for (unsigned i = 0; i < sizeof(GAME_RULES) / sizeof(GAME_RULES[0]); ++i) TICK(GAME_RULES[i].rule, GAME_RULES[i].name, r >> GAME_RULES[i].rule & 1, host || i > 4, GAME_RULES[i].help);
	}
	#undef TICK
}

void ConsoleMoreOptions::drawPanel() {
	static const char* const NAMES[2] = { "World Options", "Game Options" };
	tabbed(minecraft, px, py, pw, ph, NAMES, 2, page, false);
}

void ConsoleMoreOptions::drawAround() {
	slate(side(width) + 186, 44, 118, 156);
	if (focus >= 0 && focus < (int)items.size()) wrapped(minecraft, items[focus].help, side(width) + 193, 52, 106, 0xffffffff);
}

void ConsoleMoreOptions::drawHints() {
	int x = hint(minecraft, safeX(width) + 4, height - 22, KEY_A, "Select");
	x = hint(minecraft, x, height - 22, KEY_B, "Back");
	x = hint(minecraft, x, height - 22, KEY_WHITE, "");
	hint(minecraft, x, height - 22, KEY_BLACK, page ? "World Options" : "Game Options");
}

bool ConsoleMoreOptions::padEvent(int e) {
	if (e == PAD_PREV || e == PAD_NEXT) { page = !page; focus = -1; first = 0; click(minecraft); rebuild(); return true; }
	return ConsoleList::padEvent(e);
}

void ConsoleMoreOptions::adjusted(int id, int dir) {
	const int s = Mth::clamp((s_new.rules >> GameRule::BIOME_SCALE & 3) + dir, 0, 2);
	s_new.rules = (s_new.rules & ~(3 << GameRule::BIOME_SCALE)) | s << GameRule::BIOME_SCALE;
	rebuild();
}

void ConsoleMoreOptions::chosen(int id) {
	Minecraft* mc = minecraft;
	if (id == 100) {
		mc->setScreen(new ConsoleKeyboard("Seed for the World Generator", ConsoleKeyboard::Lines(1, s_new.seed), 20,
			[mc](const ConsoleKeyboard::Lines& l) { s_new.seed = l[0]; mc->setScreen(new ConsoleMoreOptions(0)); }));
		return;
	}
	if (id == 101) s_new.balanced = !s_new.balanced;
	else if (id == 110) { minecraft->options.online = !minecraft->options.online; minecraft->options.save(); }
	else if (id == 102) { const int s = (s_new.rules >> GameRule::BIOME_SCALE & 3) + 1; s_new.rules = (s_new.rules & ~(3 << GameRule::BIOME_SCALE)) | s % 3 << GameRule::BIOME_SCALE; }
	else if (id < 32) s_new.rules ^= 1 << id;
	rebuild();
}

void ConsoleMoreOptions::back() { minecraft->setScreen(new ConsoleCreateWorld(false)); }

//
// Settings
//
static std::string percent(float v) { char s[16]; sprintf(s, "%d%%", (int)(v * 100 + 0.5f)); return s; }

void ConsoleOptions::init() { place((width - 212) / 2, 34, 212, 160); rebuild(); }

void ConsoleOptions::build() {
	const Options& o = minecraft->options;
	add(SLIDER, 7, "Music: " + percent(o.music)).at = o.music;
	add(SLIDER, 1, "Sound: " + percent(o.sound)).at = o.sound;
	add(SLIDER, 2, "Look Sensitivity: " + percent(o.sensitivity * 2)).at = (o.sensitivity - 0.1f) / 0.9f;
	add(SLIDER, 4, std::string("Difficulty: ") + DIFFICULTIES[o.difficulty & 3]).at = (o.difficulty & 3) / 3.0f;
	add(GAP, 0, "");
	add(CHECK, 5, "View Bobbing").on = o.bobView;
	add(CHECK, 9, "In-Game Hints").on = o.showHints;
	add(CHECK, 8, "Show Frames per Second").on = o.showFps;
	add(CHECK, 6, "Fancy Graphics").on = o.fancyGraphics;
}

void ConsoleOptions::adjusted(int id, int dir) {
	Options& o = minecraft->options;
	if (id == 1) o.sound = Mth::clamp(o.sound + dir * 0.1f, 0.0f, 1.0f);
	if (id == 7) o.music = Mth::clamp(o.music + dir * 0.1f, 0.0f, 1.0f);
	if (id == 2) o.sensitivity = Mth::clamp(o.sensitivity + dir * 0.05f, 0.1f, 1.0f);
	if (id == 4) o.difficulty = Mth::clamp((o.difficulty & 3) + dir, 0, 3);
	if (id == 5) o.bobView = !o.bobView;
	if (id == 8) o.showFps = !o.showFps;
	if (id == 9) o.showHints = !o.showHints;
	if (id == 6) { o.fancyGraphics = !o.fancyGraphics; if (minecraft->level) minecraft->levelRenderer->allChanged(); }
	rebuild();
}

void ConsoleOptions::back() { minecraft->options.save(); minecraft->setScreen(new ConsoleHelp()); }

//
// Help & Options
//
void ConsoleHelp::init() {
	entries.clear();
	add(5, "Change Skin");
	add(1, "How To Play");
	add(2, "Controls");
	add(3, "Settings");
	add(4, "Credits");
}

void ConsoleHelp::drawHeader() { logo(minecraft, width / 2, 24); }

void ConsoleHelp::chosen(int id) {
	if (id == 1) minecraft->setScreen(new ConsoleHowToList());
	if (id == 2) minecraft->setScreen(new ConsoleControls());
	if (id == 3) minecraft->setScreen(new ConsoleOptions());
	if (id == 4) minecraft->setScreen(new ConsoleCredits());
	if (id == 5) minecraft->setScreen(new ConsoleSkins());
}

bool ConsoleHelp::padEvent(int e) {
	if (e == PAD_B) { minecraft->screenChooser.setScreen(minecraft->level ? SCREEN_PAUSE : SCREEN_STARTMENU); return true; }
	return ConsoleMenu::padEvent(e);
}

//
// Change Skin
//
static const char* const PACKS[2] = { "Default Skins", "Favorite Skins" };

ConsoleSkins::ConsoleSkins(): pack(0), at(0), slide(0), last(getTimeS()) {}

void ConsoleSkins::fill() {
	shown.clear();
	for (int i = 0; i < Options::SKIN_COUNT; ++i) if (pack == 0 || (minecraft->options.favoriteSkins >> i & 1)) shown.push_back(i);
	at = 0;
	for (unsigned i = 0; i < shown.size(); ++i) if (shown[i] == minecraft->options.skin) at = i;
	slide = 0;
}

void ConsoleSkins::init() { fill(); }

void ConsoleSkins::render(int xm, int ym, float a) {
	if (minecraft->level) rect(0, 0, (float)width, (float)height, 0xa0000000); else panorama(minecraft);
	const float now = getTimeS();
	slide *= Mth::Max(0.0f, 1 - (now - last) * 9);
	last = now;
	// the right side first: the left one lies over its edge
	const int o = side(width), x = o + 108, y = 18, w = 200, h = 184, stage = 136;
	rect(x + 1.0f, (float)y, w - 2.0f, (float)h, 0xff000000); rect((float)x, y + 1.0f, (float)w, h - 2.0f, 0xff000000);
	rect(x + 1.0f, y + 1.0f, w - 2.0f, h - 2.0f, 0xffc6c6c6); rect(x + 1.0f, y + 1.0f, w - 2.0f, 2, 0xffffffff); rect(x + 1.0f, y + h - 3.0f, w - 2.0f, 2, 0xff555555);
	rect(x + 4.0f, y + 4.0f, w - 8.0f, (float)stage, 0xff303844);
	rect(x + 4.0f, y + 4.0f, w - 8.0f, 22, 0xff1c212a);
	centered(minecraft, std::string("No Pack: ") + PACKS[pack], x + w / 2, y + 11);
	const int n = shown.size(), mid = x + w / 2, feet = y + stage - 8;
	if (n == 0) wrapped(minecraft, "No favorites yet. Pick a skin and press Y to add it.", x + 22, y + 66, w - 44, 0xffffffff);
	static const float OFF[4] = { 0, 46, 80, 112 }, SIZE[4] = { 78, 60, 46, 30 };
	for (int pass = 2; pass >= 0; --pass) for (int side = -1; side <= 1; side += 2) {
		const int d = pass * side;
		if (pass == 0 && side > 0) continue;
		if (n == 0 || (n <= pass * 2 - (side < 0 ? 0 : 1) && pass)) continue;
		const float place = d + slide, k = Mth::abs(place);
		const int lo = Mth::Min(2, (int)k);
		const float f = Mth::Min(1.0f, k - lo), off = OFF[lo] + (OFF[lo + 1] - OFF[lo]) * f, size = SIZE[lo] + (SIZE[lo + 1] - SIZE[lo]) * f;
		if (k > 2.4f) continue;
		doll(minecraft, std::string("mob/skins/") + Options::SKINS[shown[((at + d) % n + n) % n]].file + ".png", mid + (place < 0 ? -off : off), feet - (78 - size) * 0.45f, size,
			pass ? (place < 0 ? 24.0f : -24.0f) : Mth::sin(now * 0.9f) * 34, pass ? 0.35f : now * 5);
	}
	// what it is called, and whether it is worn and liked
	rect(x + 4.0f, y + stage + 8.0f, w - 28.0f, 34, 0xff555555); rect(x + 5.0f, y + stage + 9.0f, w - 29.0f, 33, 0xffffffff); rect(x + 5.0f, y + stage + 9.0f, w - 30.0f, 32, 0xffa8a8a8);
	if (n) centered(minecraft, Options::SKINS[shown[at]].name, x + 4 + (w - 28) / 2, y + stage + 21);
	for (int i = 0; i < 2; ++i) {
		const float bx = x + w - 20.0f, by = y + stage + 8.0f + i * 18;
		rect(bx, by, 16, 16, 0xff373737); rect(bx + 1, by + 1, 15, 15, 0xffffffff); rect(bx + 1, by + 1, 14, 14, 0xff8b8b8b);
		if (!n) continue;
		if (i == 0 && shown[at] == minecraft->options.skin) for (int q = 0; q < 10; ++q) rect(bx + 3 + q, by + (q < 3 ? 6.0f + q : 11.0f - q), 1, 3, 0xff60d030);
		if (i == 1 && (minecraft->options.favoriteSkins >> shown[at] & 1)) image(minecraft, "gui/icons.png", bx + 3.5f, by + 3.5f, 52, 0, 9, 9);
	}
	panel(minecraft, o + 12, 12, 100, 194);
	rect(o + 25.0f, 21, 74, 74, 0xff373737);
	icon(minecraft, "gui/pack.png", o + 26.0f, 22, 72, 72, 0, 0, 1, 1);
	rect(o + 18.0f, 102, 88, 98, 0xff555555); rect(o + 19.0f, 103, 87, 97, 0xffffffff); rect(o + 19.0f, 103, 86, 96, 0xffaeaeae);
	for (int i = 0; i < 2; ++i) bar(minecraft, o + 20, 104 + i * 17, 84, 16, PACKS[i], i == pack);
	int hx = hint(minecraft, safeX(width), height - 22, KEY_A, "Select Skin");
	hx = hint(minecraft, hx, height - 22, KEY_B, "Cancel");
	if (n) hx = hint(minecraft, hx, height - 22, KEY_Y, minecraft->options.favoriteSkins >> shown[at] & 1 ? "Remove Favorite" : "Add Favorite");
	hint(minecraft, hx, height - 22, KEY_PAD, "");
}

bool ConsoleSkins::padEvent(int e) {
	Options& o = minecraft->options;
	const int n = shown.size();
	if (e == PAD_UP || e == PAD_DOWN) { pack = !pack; fill(); click(minecraft); }
	if ((e == PAD_LEFT || e == PAD_RIGHT) && n > 1) { const int d = e == PAD_LEFT ? -1 : 1; at = (at + d + n) % n; slide += d; click(minecraft); }
	if (e == PAD_A && n) { o.skin = shown[at]; o.save(); click(minecraft); }
	if (e == PAD_Y && n) { const int k = shown[at]; o.favoriteSkins ^= 1 << k; o.save(); click(minecraft); if (pack) { const int was = at; fill(); at = Mth::clamp(was, 0, Mth::Max(0, (int)shown.size() - 1)); } }
	if (e == PAD_B) { click(minecraft); minecraft->setScreen(new ConsoleHelp()); }
	return true;
}

//
// Controls
//
static const char* const ACTIONS[PadAction::COUNT] = { "Use", "Action", "Jump", "Drop", "Inventory", "Crafting", "Cycle Held Item Left", "Cycle Held Item Right", "Sneak/Dismount", "Sprint", "Pick Block", "Change Camera Mode",
	"Fly Left", "Fly Right", "Fly Up", "Fly Down" };

void ConsoleControls::init() { place((width - 224) / 2, 14, 224, 196); rebuild(); }

void ConsoleControls::build() {
	const Options& o = minecraft->options;
	add(BUTTON, 100, "Reset to Defaults");
	add(GAP, 0, "");
	add(LABEL, 0, "Movement");
	add(CHECK, 101, "Invert Look").on = o.invertYMouse;
	add(CHECK, 102, "Southpaw").on = o.padSouthpaw;
	add(FIXED, 0, "Look").key = o.padSouthpaw ? KEY_LS : KEY_RS;
	add(FIXED, 0, "Move/Sprint").key = o.padSouthpaw ? KEY_RS : KEY_LS;
	add(GAP, 0, "");
	add(LABEL, 0, "Standard");
	for (int i = 0; i < PadAction::COUNT; ++i) {
		if (i == PadAction::FLY_LEFT) { add(GAP, 0, ""); add(LABEL, 0, "Creative"); }
		int k = o.padKeys[i];
		if (o.padSouthpaw && (k == 7 || k == 8)) k = 15 - k; // the sticks have changed places
		add(KEYS, i, ACTIONS[i]).key = waiting == i ? 99 : k;
	}
}

void ConsoleControls::render(int xm, int ym, float a) {
	if (!g_pad.now) justSet = false;
	if (waiting >= 0) {
		// the raw controller: here both triggers and both small buttons are different things
		const unsigned now = g_pad.now & ~(unsigned)(XboxPad::START | XboxPad::BACK);
		if (!g_pad.now) armed = true;
		else if (armed) {
			Options& o = minecraft->options;
			if (now) {
				int bit = 0;
				while (!(now >> bit & 1)) ++bit;
				if (o.padSouthpaw && (bit == 7 || bit == 8)) bit = 15 - bit;
				const bool fly = waiting >= PadAction::FLY_LEFT;
				for (int i = 0; i < PadAction::COUNT; ++i) if (o.padKeys[i] == bit && (i >= PadAction::FLY_LEFT) == fly) o.padKeys[i] = -1; // one thing to a button
				o.padKeys[waiting] = bit;
			}
			waiting = -1;
			justSet = true; // it is still down
			click(minecraft);
			rebuild();
		}
	}
	ConsoleList::render(xm, ym, a);
}

void ConsoleControls::drawHints() {
	int x = safeX(width) + 4;
	const int y = height - 22;
	if (waiting >= 0) { text(minecraft, std::string("Press the button for ") + ACTIONS[waiting] + ". Start cancels.", x, y + 2, 0xffffffff, true); return; }
	x = hint(minecraft, x, y, KEY_A, "Select");
	x = hint(minecraft, x, y, KEY_B, "Back");
	x = hint(minecraft, x, y, KEY_X, "Controller");
	hint(minecraft, x, y, KEY_Y, "Clear");
}

bool ConsoleControls::padEvent(int e) {
	if (waiting >= 0 || justSet) return true;
	if (e == PAD_X) { click(minecraft); minecraft->options.save(); minecraft->setScreen(new ConsoleController()); return true; }
	if (e == PAD_Y && focus >= 0 && items[focus].kind == KEYS && items[focus].id != PadAction::JUMP) { minecraft->options.padKeys[items[focus].id] = -1; click(minecraft); rebuild(); return true; }
	return ConsoleList::padEvent(e);
}

void ConsoleControls::chosen(int id) {
	Options& o = minecraft->options;
	if (id == 100) { Options::padDefaults(o.padKeys, 0); o.invertYMouse = o.padSouthpaw = false; }
	else if (id == 101) o.invertYMouse = !o.invertYMouse;
	else if (id == 102) o.padSouthpaw = !o.padSouthpaw;
	else { waiting = id; armed = false; }
	rebuild();
}

void ConsoleControls::back() { minecraft->options.save(); minecraft->setScreen(new ConsoleHelp()); }

static const unsigned LINE = 0xffffd800;

/// One label with its line: along from the words, then up or down to the button
static void pointed(Minecraft* mc, int px, int py, int bx, int by, int rowY, const std::string& s, bool left) {
	const float y = (float)py + rowY, x = (float)px + bx;
	const int edge = left ? px - 6 : px + 130;
	if (left) rect((float)edge, y, x - edge + 1, 1.5f, LINE); else rect(x, y, edge - x, 1.5f, LINE);
	if (rowY != by) rect(x, Mth::Min(y, (float)py + by), 1.5f, Mth::abs((float)(rowY - by)), LINE);
	text(mc, s, left ? edge - 2 - mc->font->width(s) : edge + 3, py + rowY - 3, 0xffffffff, true);
}

void ConsoleController::render(int xm, int ym, float a) {
	if (minecraft->level) rect(0, 0, (float)width, (float)height, 0xa0000000); else panorama(minecraft);
	logo(minecraft, width / 2, 14);
	const Options& o = minecraft->options;
	// short names, there isn't much room at the sides
	static const char* const SHORT[PadAction::COUNT] = { "Use", "Action", "Jump", "Drop", "Inventory", "Crafting", "Item Left", "Item Right", "Sneak", "Sprint", "Pick Block", "Camera", "Fly", "Fly", "Fly", "Fly" };
	std::string does[26];
	for (int b = 0; b < 26; ++b) {
		does[b] = "-";
		for (int i = PadAction::COUNT - 1; i >= 0; --i) if (o.padKeys[i] == b) does[b] = SHORT[i];
	}
	std::string l1 = "Move", r1 = "Look", l2 = does[7], r2 = does[8];
	if (o.padSouthpaw) { std::swap(l1, r1); std::swap(l2, r2); }
	const int px = (width - 124) / 2, py = 96;
	icon(minecraft, "gui/controller.png", (float)px, (float)py, 128, 128, 0, 0, 1, 1);
	pointed(minecraft, px, py, 30, 8, 5, does[24], true);
	pointed(minecraft, px, py, 28, 29, 17, l1, true);
	pointed(minecraft, px, py, 28, 29, 29, l2, true);
	pointed(minecraft, px, py, 14, 46, 43, "Players", true);
	pointed(minecraft, px, py, 22, 53, 55, "Pause", true);
	pointed(minecraft, px, py, 44, 57, 69, does[11] == "Fly" ? "Fly / Item" : does[11], true);
	pointed(minecraft, px, py, 94, 8, 5, does[25], false);
	pointed(minecraft, px, py, 97, 19, 16, does[3], false);
	pointed(minecraft, px, py, 107, 29, 27, does[1], false);
	pointed(minecraft, px, py, 97, 39, 38, does[0], false);
	pointed(minecraft, px, py, 87, 29, 49, does[2], false);
	pointed(minecraft, px, py, 103, 55, 60, does[9] == "Item Left" && does[10] == "Item Right" ? std::string("Held Item") : does[9] + "/" + does[10], false);
	pointed(minecraft, px, py, 80, 57, 71, r1, false);
	pointed(minecraft, px, py, 80, 57, 82, r2, false);
	hint(minecraft, safeX(width) + 4, height - 22, KEY_B, "Back");
}

bool ConsoleController::padEvent(int e) {
	if (e == PAD_B || e == PAD_X || e == PAD_A) { click(minecraft); minecraft->setScreen(new ConsoleControls()); }
	return true;
}

//
// Credits
//
void ConsoleCredits::render(int xm, int ym, float a) {
	icon(minecraft, "gui/credits.png", 0, 0, (float)width, (float)height, 0, 0, 1, 0.75f);
	logo(minecraft, width / 2, 24);
	slate(side(width) + 34, 150, 252, 54);
	centered(minecraft, "Minecraft and its art, music and sounds: Mojang", width / 2, 157);
	centered(minecraft, "Menus after the Xbox 360 Edition by 4J Studios", width / 2, 168);
	centered(minecraft, "Xbox toolkit: nxdk and pbgl. Pictures: stb_image", width / 2, 179);
	centered(minecraft, "A private port for the original Xbox", width / 2, 190);
	hint(minecraft, safeX(width) + 4, height - 22, KEY_B, "Back");
}

bool ConsoleCredits::padEvent(int e) {
	if (e == PAD_B) { click(minecraft); minecraft->textures->unload("gui/credits.png"); minecraft->setScreen(new ConsoleHelp()); }
	return true;
}

//
// Pause
//
void ConsolePause::init() {
	entries.clear();
	add(1, "Resume Game");
	add(2, "Help & Options");
	add(3, "Save Game");
	add(4, "Exit Game");
}

void ConsolePause::drawHeader() { logo(minecraft, width / 2, 24); }

static void askExit(Minecraft* mc) {
	mc->setScreen(new ConsoleDialog("Exit Game", "Are you sure you want to exit to the main menu? Any unsaved progress will be lost.", ConsoleDialog::options("Cancel", "Exit and save", "Exit without saving"), [mc](int n) {
		if (n == 1) { mc->leaveGame(); return; }
		if (n != 2) { mc->setScreen(new ConsolePause()); return; }
		mc->setScreen(new ConsoleDialog("Exit Without Saving", "Are you sure you want to exit without saving? The game saves by itself every half minute; what you did since then is lost.", ConsoleDialog::options("Cancel", "OK"),
			[mc](int k) { if (k == 1) mc->leaveGame(false, true); else askExit(mc); }));
	}));
}

void ConsolePause::chosen(int id) {
	Minecraft* mc = minecraft;
	if (id == 1) mc->setScreen(NULL);
	if (id == 2) mc->setScreen(new ConsoleHelp());
	if (id == 3) {
		mc->saveNow();
		mc->setScreen(new ConsoleDialog("Save Game", "Your world has been saved.", ConsoleDialog::options("OK"), [mc](int) { mc->setScreen(new ConsolePause()); }));
	}
	if (id == 4) askExit(mc);
}

bool ConsolePause::padEvent(int e) {
	if (e == PAD_B || e == PAD_START) { minecraft->setScreen(NULL); return true; }
	return ConsoleMenu::padEvent(e);
}

//
// Players and Host Options
//
void ConsolePlayers::render(int xm, int ym, float a) {
	const int w = 176, x = (width - w) / 2;
	if (minecraft->level->guest) focus = 1; // the host sets the rules
	else bar(minecraft, x, 40, w, 18, "Host Options", focus == 0);
	panel(minecraft, x, 64, w, 130);
	text(minecraft, "Players/Invite", x + 8, 72, 0xff303030);
	const PlayerList& all = minecraft->level->players;
	for (unsigned i = 0; i < all.size() && i < 4; ++i) {
		const int y = 83 + i * 24;
		bar(minecraft, x + 7, y, w - 14, 22, "", focus == 1 && all[i] == minecraft->player);
		icon(minecraft, all[i]->getTexture().c_str(), x + 12.0f, y + 3.0f, 16, 16, 8 / 64.0f, 8 / 32.0f, 8 / 64.0f, 8 / 32.0f);
		centered(minecraft, all[i]->name.empty() ? minecraft->options.username : all[i]->name, x + w / 2, y + 7, focus == 1 && all[i] == minecraft->player ? 0xffffff20 : 0xffffffff);
	}
	int hx = safeX(width) + 4;
	if (focus == 0) hx = hint(minecraft, hx, height - 22, KEY_A, "Select");
	hint(minecraft, hx, height - 22, KEY_B, "Back");
}

bool ConsolePlayers::padEvent(int e) {
	if ((e == PAD_UP || e == PAD_DOWN) && !minecraft->level->guest) { focus = !focus; click(minecraft); }
	if (e == PAD_A && focus == 0) { click(minecraft); minecraft->setScreen(new ConsoleHostOptions()); }
	else if (e == PAD_B || e == PAD_BACK) minecraft->setScreen(NULL);
	return true;
}

static const RuleText HOST_RULES[] = { { GameRule::FIRE_SPREADS, "Fire Spreads", "" }, { GameRule::TNT_EXPLODES, "TNT Explodes", "" } };

void ConsoleHostOptions::init() {
	rebuild();
	int h = 12;
	for (unsigned i = 0; i < items.size(); ++i) h += heightOf(items[i].kind);
	place((width - 184) / 2, (height - h) / 2 - 8, 184, h + 2);
}

void ConsoleHostOptions::build() {
	const LevelData* d = minecraft->level->getLevelData();
	for (int i = 0; i < 2; ++i) add(CHECK, HOST_RULES[i].rule, HOST_RULES[i].name).on = d->rule(HOST_RULES[i].rule);
	const bool host = d->rule(GameRule::HOST_PRIVILEGES);
	for (unsigned i = host ? 0 : 5; i < sizeof(GAME_RULES) / sizeof(GAME_RULES[0]); ++i) add(CHECK, GAME_RULES[i].rule, GAME_RULES[i].name).on = d->rule(GAME_RULES[i].rule);
}

void ConsoleHostOptions::chosen(int id) {
	LevelData* d = minecraft->level->getLevelData();
	d->setRule(id, !d->rule(id));
	rebuild();
}

void ConsoleHostOptions::back() { minecraft->setScreen(new ConsolePlayers()); }

//
// Keyboard
//
static const char* KEYS[5] = { "1234567890", "qwertyuiop", "asdfghjkl'", "zxcvbnm-.!", "/~@:,?_=()" };

ConsoleKeyboard::ConsoleKeyboard(const std::string& title, const Lines& lines, int maxLength, const std::function<void(const Lines&)>& done)
:	title(title), lines(lines), original(lines), maxLength(maxLength), line(0), row(1), col(0), shift(false), done(done) {}

void ConsoleKeyboard::render(int xm, int ym, float a) {
	if (minecraft->level) rect(0, 0, (float)width, (float)height, 0xc0000000);
	else panorama(minecraft);
	centered(minecraft, title, width / 2, 24);
	const int n = lines.size(), ly = n > 1 ? 38 : 50;
	for (int i = 0; i < n; ++i) {
		rect(width / 2 - 100.0f, (float)ly + i * 14, 200, 13, i == line ? 0xff000000 : 0x90000000);
		const bool caret = i == line && (int)(getTimeS() * 2) % 2 == 0;
		std::string shown = lines[i];
		while (font->width(shown) > 186) shown.erase(0, 1); // the end of a long line
		text(minecraft, shown + (caret ? "_" : ""), width / 2 - 96, ly + 3 + i * 14, 0xffffffff, true);
	}
	for (int r = 0; r < 5; ++r)
		for (int c = 0; c < 10; ++c) {
			const char ch = shift ? toupper(KEYS[r][c]) : KEYS[r][c];
			const bool on = r == row && c == col;
			rect(width / 2 - 109 + c * 22.0f, 96 + r * 21.0f, 20, 19, on ? 0xffe0e0e0 : 0xb0303030);
			centered(minecraft, std::string(1, ch), width / 2 - 99 + c * 22, 102 + r * 21, on ? 0xffffffa0 : 0xffffffff);
		}
	int x = hint(minecraft, safeX(width) + 4, height - 38, KEY_A, "Type");
	x = hint(minecraft, x, height - 38, KEY_X, "Delete");
	x = hint(minecraft, x, height - 38, KEY_Y, "Space");
	hint(minecraft, x, height - 38, KEY_LT, "Capitals");
	x = hint(minecraft, safeX(width) + 4, height - 24, KEY_B, "Cancel");
	if (n > 1) x = hint(minecraft, x, height - 24, KEY_RT, "Next line");
	text(minecraft, "Start: Done", x, height - 22, 0xffffffff, true);
}

bool ConsoleKeyboard::padEvent(int e) {
	std::string& s = lines[line];
	switch (e) {
	case PAD_LEFT:  col = (col + 9) % 10; break;
	case PAD_RIGHT: col = (col + 1) % 10; break;
	case PAD_UP:    row = (row + 4) % 5; break;
	case PAD_DOWN:  row = (row + 1) % 5; break;
	case PAD_A: if ((int)s.size() < maxLength) s += shift ? toupper(KEYS[row][col]) : KEYS[row][col]; shift = false; click(minecraft); break;
	case PAD_Y: if ((int)s.size() < maxLength) s += ' '; break;
	case PAD_X: if (!s.empty()) s.erase(s.size() - 1); break;
	case PAD_PREV: shift = !shift; break;
	case PAD_NEXT: line = (line + 1) % lines.size(); break;
	case PAD_B: lines = original; finish(); return true;
	case PAD_START: finish(); return true;
	}
	return true;
}

void ConsoleKeyboard::finish() {
	// the callback changes screen, which deletes this one
	const std::function<void(const Lines&)> f = done;
	const Lines l = lines;
	f(l);
}
