#include "ConsoleGui.h"
#include "../../../world/item/enchantment/Enchant.h"
#include <vector>
#include "../../../world/item/JavaItems.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"
#include "../../renderer/gles.h"
#include "../../renderer/entity/ItemRenderer.h"
#include "../../sound/SoundEngine.h"
#include "../../../platform/time.h"
#include "../../../util/Mth.h"
#include "../../../locale/I18n.h"
#include "../../model/HumanoidModel.h"

namespace ConsoleGui {

enum { INK = 0xff303030, YELLOW = 0xffffff20 };

static void quad(Tesselator& t, float x, float y, float w, float h, float sx, float sy, float sw, float sh) {
	const float k = 1 / 256.0f;
	t.vertexUV(x, y + h, 0, sx * k, (sy + sh) * k);
	t.vertexUV(x + w, y + h, 0, (sx + sw) * k, (sy + sh) * k);
	t.vertexUV(x + w, y, 0, (sx + sw) * k, sy * k);
	t.vertexUV(x, y, 0, sx * k, sy * k);
}

/// Flat pieces go on top in the order drawn; only items use the depth buffer
struct Flat {
	Flat() { glDisable2(GL_DEPTH_TEST); }
	~Flat() { glEnable2(GL_DEPTH_TEST); }
};

static void blend(bool on) {
	if (on) { glEnable2(GL_BLEND); glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
	else glDisable2(GL_BLEND);
}

void image(Minecraft* mc, const char* texture, float x, float y, int sx, int sy, int w, int h, float alpha) {
	Flat flat;
	mc->textures->loadAndBindTexture(texture);
	glColor4f2(1, 1, 1, 1);
	blend(true);
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.color(1.0f, 1.0f, 1.0f, alpha);
	quad(t, x, y, (float)w, (float)h, (float)sx, (float)sy, (float)w, (float)h);
	t.draw();
	blend(false);
}

void icon(Minecraft* mc, const char* texture, float x, float y, float w, float h, float u, float v, float uw, float vh) {
	Flat flat;
	mc->textures->loadAndBindTexture(texture);
	glColor4f2(1, 1, 1, 1);
	blend(true);
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.color(0xffffff);
	quad(t, x, y, w, h, u * 256, v * 256, uw * 256, vh * 256);
	t.draw();
	blend(false);
}

void rect(float x, float y, float w, float h, unsigned c) {
	Flat flat;
	glDisable2(GL_TEXTURE_2D);
	glDisable2(GL_ALPHA_TEST);
	blend(true);
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.colorABGR((c & 0xff00ff00) | ((c & 0xff0000) >> 16) | ((c & 0xff) << 16));
	t.vertex(x, y + h, 0); t.vertex(x + w, y + h, 0); t.vertex(x + w, y, 0); t.vertex(x, y, 0);
	t.draw();
	blend(false);
	glEnable2(GL_ALPHA_TEST);
	glEnable2(GL_TEXTURE_2D);
}

/// Any size, cut from the edges of the chest background
void panel(Minecraft* mc, int x, int y, int w, int h) {
	Flat flat;
	mc->textures->loadAndBindTexture("gui/container/generic_54.png");
	glColor4f2(1, 1, 1, 1);
	blend(true);
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.color(0xffffff);
	const int c = 4, W = 176, H = 222;
	const float xs[4] = { (float)x, (float)x + c, (float)x + w - c, (float)x + w }, ys[4] = { (float)y, (float)y + c, (float)y + h - c, (float)y + h };
	const float us[3] = { 0, 5, (float)W - c }, vs[3] = { 0, 5, (float)H - c };
	for (int j = 0; j < 3; ++j)
		for (int i = 0; i < 3; ++i)
			quad(t, xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j], us[i], vs[j], i == 1 ? 1.0f : c, j == 1 ? 1.0f : c);
	t.draw();
	blend(false);
}

void slots(Minecraft* mc, int x, int y, int columns, int rows, int cell) {
	Flat flat;
	mc->textures->loadAndBindTexture("gui/container/generic_54.png");
	glColor4f2(1, 1, 1, 1);
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.color(0xffffff);
	for (int j = 0; j < rows; ++j)
		for (int i = 0; i < columns; ++i) quad(t, (float)x + i * cell, (float)y + j * cell, (float)cell, (float)cell, 7, 17, 18, 18);
	t.draw();
}

void highlight(int x, int y, int size) {
	const float fx = (float)x, fy = (float)y, n = (float)size;
	rect(fx, fy, n, n, 0x50ffffff);
	rect(fx - 1, fy - 1, n + 2, 1, 0xffffffff); rect(fx - 1, fy + n, n + 2, 1, 0xffffffff);
	rect(fx - 1, fy, 1, n, 0xffffffff); rect(fx + n, fy, 1, n, 0xffffffff);
}

void pointer(Minecraft* mc, int cx, int cy) { icon(mc, "gui/buttons.png", cx - 6.5f, cy - 6.5f, 13, 13, 128 / 256.0f, 0, 13 / 256.0f, 13 / 16.0f); }

std::string describe(const ItemInstance& it) {
	std::string s = I18n::getDescriptionString(it);
	if (s.find("couldn't find") == std::string::npos && !s.empty()) return s;
	static const struct { short id; const char* text; } MORE[] = {
		{ 2, "Collected using a shovel. Grass spreads to dirt in the light." }, { 3, "Collected using a shovel. Can be used for construction." }, { 8, "Can be collected in a bucket. Puts out fire." }, { 18, "Falls away when the trunk is gone. Sometimes drops a sapling." }, { 161, "Falls away when the trunk is gone. Sometimes drops a sapling." },
		{ 19, "Soaks up the water around it." }, { 23, "Used to hold and shoot out items in a random order when given a Redstone charge." }, { 25, "Plays a note when triggered." }, { 28, "Sends a Redstone signal while a minecart is on it." }, { 27, "Speeds minecarts up when powered." }, { 66, "Used to guide minecarts." },
		{ 29, "Pushes blocks when powered, and pulls the one in front of it back." }, { 33, "Pushes up to twelve blocks when powered." }, { 30, "Slows everything that walks into it. Cut it with a sword or shears." }, { 31, "Sometimes produces wheat seeds when broken." }, { 32, "Sometimes produces sticks when broken." },
		{ 52, "Spawns monsters into the world." }, { 69, "Used to send a Redstone signal. Stays on or off until it is used again." }, { 84, "Plays music discs." }, { 95, "Glass in color. Will break if you try to mine it." }, { 106, "Can be climbed. Cut it with shears." }, { 110, "Collected using a shovel. Mushrooms grow well on it." }, { 111, "Floats on water and can be walked on." },
		{ 112, "Found in Nether Fortresses. Does not burn." }, { 116, "Used to put enchantments on tools, weapons, armor and books." }, { 379, "Used to brew potions." }, { 380, "Holds water. Used to wash and refill bottles." }, { 121, "Found in The End. Withstands the Ender Dragon." }, { 122, "Jumps away when touched. There is only one." },
		{ 123, "Gives light when powered." }, { 351, "Can be dried from cocoa pods and used as a brown dye." }, { 129, "Can be mined with an iron pickaxe or better to collect emeralds." }, { 130, "Shows the same things wherever it stands." }, { 131, "Holds a tripwire." }, { 137, "Runs a command when powered." }, { 138, "Gives powers to those near it when it stands on a pyramid." },
		{ 143, "Used to send a Redstone signal for a moment. Arrows press it too." }, { 77, "Used to send a Redstone signal for a moment." }, { 145, "Used to repair and name things and to join enchantments." }, { 146, "A Chest that sends a Redstone signal while it is open." }, { 147, "Its Redstone signal grows with what lies on it." }, { 148, "Its Redstone signal grows with what lies on it." },
		{ 151, "Sends a Redstone signal by the light of the sun." }, { 152, "Powers what is next to it." }, { 153, "Can be mined with a pickaxe to collect Nether Quartz." }, { 154, "Collects and moves items." }, { 155, "Used as a building material." }, { 157, "Shakes riders off when powered, and sets off minecarts with TNT." }, { 158, "Drops one item when given a Redstone charge." },
		{ 159, "Used as a building material. Comes in sixteen colors." }, { 172, "Clay that was baked in a furnace. Used as a building material." }, { 165, "Whatever falls on it bounces." }, { 168, "Found in Ocean Monuments." }, { 169, "Gives light, also under water." }, { 170, "Wheat in a bundle. Llamas and horses like it, and it breaks a fall." }, { 171, "Lies flat on the floor. Made from wool." },
		{ 174, "Ice that never melts." }, { 175, "Can be crafted into a dye." }, { 198, "Gives light. Found on End Cities." }, { 199, "Grows on the outer islands of The End. Chorus Fruit takes you somewhere close by." }, { 200, "Grows into a Chorus Plant on End Stone." }, { 201, "Used as a building material. Found in End Cities." }, { 206, "Used as a building material." },
		{ 208, "Made by using a shovel on grass." }, { 213, "Burns whoever walks on it. Sneak to be safe." }, { 214, "Used as a building material. Made from Nether Wart." }, { 215, "Used as a building material." }, { 216, "Found in deserts and swamps. Dries bones into bone meal." }, { 218, "Sends a Redstone signal when the block in front of it changes." }, { 229, "A box to carry things in. Opens away from what it stands on." },
		{ 251, "Used as a building material. Comes in sixteen colors." }, { 252, "Turns into concrete in water. Falls like sand." }, { 390, "Holds a flower, a sapling or a mushroom." }, { 397, "Can be worn, or put down as decoration." }, { 425, "Can be decorated with patterns on a crafting table." }, { 391, "Restores hunger. Pigs like them." }, { 392, "Can be baked in a furnace." }, { 372, "Grows on Soul Sand. Used in nearly every potion." }, { 404, "Compares or subtracts Redstone signals." } };
	for (unsigned i = 0; i < sizeof(MORE) / sizeof(MORE[0]); ++i) if (MORE[i].id == it.id) return MORE[i].text;
	return "";
}

void about(Minecraft* mc, const ItemInstance& it, int sw, int sh) {
	std::string s = describe(it);
	if (s.empty()) s = it.id < 256 ? "A block. Put it down with the left trigger." : "Hold it and pull the left trigger to use it.";
	const int w = 104, x = sw - safeX(sw) - w;
	int lines = 1, at = 0; std::string word;
	for (unsigned i = 0; i <= s.size(); ++i) { if (i < s.size() && s[i] != ' ') { word += s[i]; continue; } const int n = mc->font->width(word + " "); if (at + n > w - 10) { ++lines; at = 0; } at += n; word = ""; }
	const int h = 24 + lines * 10;
	slate(x, 40, w, h);
	wrapped(mc, it.getName(), x + 5, 45, w - 10, 0xffffffff);
	wrapped(mc, s, x + 5, 58, w - 10, 0xffe8f0f0);
}

void splash(Minecraft* mc, const std::string& s, int cx, int y) {
	float size = 1.8f - Mth::abs(Mth::sin(fmodf(getTimeS(), 1.0f) * Mth::PI * 2) * 0.1f);
	size = size * 100 / (mc->font->width(s) + 32);
	glPushMatrix2();
	glTranslatef2((float)cx, (float)y, 0);
	glRotatef2(-20, 0, 0, 1);
	glScalef2(size, size, 1);
	text(mc, s, -mc->font->width(s) / 2, -8, 0xffffff00, true);
	glPopMatrix2();
}

void button(Minecraft* mc, int x, int y, int w, const std::string& s, bool focused, bool active) {
	Flat flat;
	mc->textures->loadAndBindTexture("gui/widgets.png");
	glColor4f2(1, 1, 1, 1);
	Tesselator& t = Tesselator::instance;
	const float v = 46.0f + 20 * (!active ? 0 : focused ? 2 : 1);
	t.begin();
	t.color(0xffffff);
	quad(t, (float)x, (float)y, w * 0.5f, 20, 0, v, w * 0.5f, 20);
	quad(t, x + w * 0.5f, (float)y, w * 0.5f, 20, 200 - w * 0.5f, v, w * 0.5f, 20);
	t.draw();
	centered(mc, s, x + w / 2, y + 6, !active ? 0xffa0a0a0 : focused ? 0xffffff20 : 0xffe0e0e0);
}

void bar(Minecraft* mc, int x, int y, int w, int h, const std::string& s, bool focused, bool active, bool leftward) {
	rect((float)x, (float)y, (float)w, (float)h, 0xff000000);
	{
		Flat flat;
		mc->textures->loadAndBindTexture("gui/widgets.png");
		glColor4f2(1, 1, 1, 1);
		Tesselator& t = Tesselator::instance;
		// the left and the right end, the top and the bottom of Java's button
		const float v = !active ? 66.0f : focused ? 86.0f : 66.0f, hw = (w - 2) * 0.5f, th = (h - 2) * 0.5f;
		t.begin();
		t.color(0xffffff);
		for (float k = 0; k < hw; k += 98) { // it is only 200 wide
			const float n = Mth::Min(98.0f, hw - k);
			for (int j = 0; j < 2; ++j) {
				const float qy = j ? y + 1 + th : y + 1.0f, sv = j ? v + 19 - th : v + 1;
				quad(t, x + 1 + k, qy, n, th, 1 + (k ? 1 : 0), sv, n, th);
				quad(t, x + w - 1 - k - n, qy, n, th, 199 - n - (k ? 1 : 0), sv, n, th);
			}
		}
		t.draw();
	}
	if (!active) rect(x + 1.0f, y + 1.0f, w - 2.0f, h - 2.0f, 0x30ffffff);
	const unsigned c = !active ? 0xffb0b0b0 : focused ? YELLOW : 0xfff0f0f0;
	const int ty = y + (h - 8) / 2;
	if (leftward) text(mc, s, x + 6, ty, c, true); else centered(mc, s, x + w / 2, ty, c);
}

void slate(int x, int y, int w, int h) {
	const float fx = (float)x, fy = (float)y, fw = (float)w, fh = (float)h, e = 0.5f;
	rect(fx + e, fy + e, fw - 2 * e, fh - 2 * e, 0xd8324c58);
	rect(fx + 1, fy, fw - 2, e * 1.5f, 0xffe8f0f0); rect(fx + 1, fy + fh - e * 1.5f, fw - 2, e * 1.5f, 0xffe8f0f0);
	rect(fx, fy + 1, e * 1.5f, fh - 2, 0xffe8f0f0); rect(fx + fw - e * 1.5f, fy + 1, e * 1.5f, fh - 2, 0xffe8f0f0);
}

void check(Minecraft* mc, int x, int y, const std::string& s, bool on, bool focused, bool active) {
	const float fx = (float)x, fy = (float)y;
	rect(fx, fy, 9, 9, active ? 0xff373737 : 0xff8c8c8c);
	rect(fx + 1, fy + 1, 8, 8, 0xffffffff);
	rect(fx + 1, fy + 1, 7, 7, focused ? 0xff7e88bf : active ? 0xff8b8b8b : 0xffb0b0b0);
	if (on) for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < 9; ++i) // its shadow, then the tick
		rect(fx + 1 + i + (pass ? 0 : 0.5f), fy + (i < 3 ? 3.0f + i : 7.0f - i) + (pass ? 0 : 1), 1, 3, pass ? (active ? 0xffffe800 : 0xffd8cc60) : 0x90303000);
	text(mc, s, x + 13, y + 1, focused ? (active ? YELLOW : 0xffd8d890) : active ? INK : 0xff747474, focused);
}

void slider(Minecraft* mc, int x, int y, int w, const std::string& s, float at, bool focused) {
	const float fx = (float)x, fy = (float)y;
	rect(fx, fy, (float)w, 14, focused ? YELLOW : 0xff000000);
	rect(fx + 1, fy + 1, w - 2.0f, 12, focused ? 0xff38467c : 0xff1c1c1c);
	if (!focused) for (int i = 0; i < w - 4; ++i) { const int h = (i * 73 + x * 31 + y * 17) % 29; if (h < 10) rect(fx + 2 + i, fy + 2 + h, 1, 1, 0xff262626); }
	const float k = fx + 1 + (w - 7) * Mth::clamp(at, 0.0f, 1.0f);
	rect(k, fy + 1, 5, 12, 0xff101010); rect(k + 1, fy + 1, 3, 12, 0xff8a8a8a); rect(k + 1, fy + 1, 1, 12, 0xffb8b8b8);
	centered(mc, s, x + w / 2, y + 3, focused ? YELLOW : 0xffffffff);
}

void field(Minecraft* mc, int x, int y, int w, const std::string& s, bool focused) {
	rect((float)x, (float)y, (float)w, 14, focused ? YELLOW : 0xff202020);
	rect(x + 1.0f, y + 1.0f, w - 2.0f, 12, 0xff6c6c6c);
	std::string shown = s;
	while (mc->font->width(shown) > w - 10) shown.erase(0, 1);
	text(mc, shown + (focused && (int)(getTimeS() * 2) % 2 ? "_" : ""), x + 4, y + 3, 0xffffffff, true);
}

void triangle(int x, int y, int way) {
	for (int pass = 0; pass < 2; ++pass)
		for (int i = 0; i < 4; ++i) {
			const float o = pass ? 0 : 0.5f;
			const unsigned c = pass ? 0xffffd800 : 0xb0000000;
			if (way < 2) rect(x + i + o, y + (way ? i : 3 - i) + o, 7.0f - 2 * i, 1, c);
			else rect(x + (way == 2 ? i : 3 - i) + o, y + i + o, 1, 7.0f - 2 * i, c);
		}
}

void more(int x, int y, bool up, bool down) {
	if (up) triangle(x - 18, y, 0);
	if (down) triangle(x - 8, y, 1);
}

Key keyOf(int bit) {
	static const signed char K[15] = { KEY_A, KEY_B, KEY_X, KEY_Y, KEY_BACK, KEY_NONE, KEY_START, KEY_LS_CLICK, KEY_RS_CLICK, KEY_WHITE, KEY_BLACK, KEY_PAD, KEY_PAD, KEY_PAD, KEY_PAD };
	return bit == 24 ? KEY_LT : bit == 25 ? KEY_RT : bit < 0 || bit > 14 ? KEY_NONE : (Key)K[bit];
}

const char* keyName(int bit) {
	static const char* const N[15] = { "A", "B", "X", "Y", "Back", "", "Start", "Left Stick", "Right Stick", "White", "Black", "Up", "Down", "Left", "Right" };
	return bit == 24 ? "Left Trigger" : bit == 25 ? "Right Trigger" : bit < 0 || bit > 14 ? "NONE" : N[bit];
}

static int keyWidth(int key) { return key == KEY_PAD ? 12 : key >= KEY_LT ? 13 : 11; }

static void drawKey(Minecraft* mc, int key, int x, int y) {
	if (key >= KEY_NONE) return;
	Flat flat;
	const int w = keyWidth(key), sx = key >= KEY_LS ? 144 + (key - KEY_LS) * 14 : key >= KEY_LT ? 72 + (key - KEY_LT) * 14 : key * 12;
	mc->textures->loadAndBindTexture("gui/buttons.png");
	glColor4f2(1, 1, 1, 1);
	blend(true);
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.color(0xffffff);
	quad(t, (float)x, (float)y, (float)w, 11, (float)sx, 0, (float)w, 11 * 16.0f); // a 256x16 sheet
	t.draw();
	blend(false);
}

void Page::set(Minecraft* mc, const std::string& s, int w) {
	static const struct { const char* name; int key; } NAMES[] = { { "A", KEY_A }, { "B", KEY_B }, { "X", KEY_X }, { "Y", KEY_Y }, { "W", KEY_WHITE }, { "K", KEY_BLACK }, { "LT", KEY_LT }, { "RT", KEY_RT }, { "BACK", KEY_BACK }, { "START", KEY_START },
		{ "LS", KEY_LS }, { "RS", KEY_RS }, { "LSC", KEY_LS_CLICK }, { "RSC", KEY_RS_CLICK }, { "PAD", KEY_PAD } };
	lines.assign(1, std::vector<Bit>());
	int x = 0;
	std::string word;
	for (unsigned i = 0; i <= s.size(); ++i) {
		const char c = i < s.size() ? s[i] : ' ';
		if (c != ' ' && c != '|' && c != '{') { word += c; continue; }
		if (!word.empty()) {
			const int n = mc->font->width(word);
			if (x && x + n > w) { lines.push_back(std::vector<Bit>()); x = 0; }
			if (!lines.back().empty() && lines.back().back().key < 0 && x) lines.back().back().text += word; // goes on where the last one stopped
			else { Bit b = { word, -1, x }; lines.back().push_back(b); }
			x += n;
			word = "";
		}
		if (c == ' ' && x) { if (lines.back().back().key < 0) lines.back().back().text += ' '; x += 4; if (!lines.back().empty() && lines.back().back().key >= 0) { Bit b = { "", -1, x }; lines.back().push_back(b); } }
		if (c == '|') { lines.push_back(std::vector<Bit>()); x = 0; }
		if (c == '{') {
			const size_t e = s.find('}', i);
			if (e == std::string::npos) return;
			const std::string name = s.substr(i + 1, e - i - 1);
			i = e;
			for (unsigned k = 0; k < sizeof(NAMES) / sizeof(NAMES[0]); ++k) if (name == NAMES[k].name) {
				const int n = keyWidth(NAMES[k].key) + 1;
				if (x + n > w) { lines.push_back(std::vector<Bit>()); x = 0; }
				Bit b = { "", NAMES[k].key, x };
				lines.back().push_back(b);
				x += n;
			}
		}
	}
	while (lines.size() > 1 && lines.back().empty()) lines.pop_back();
}

int Page::draw(Minecraft* mc, int x, int y, int h, int first, unsigned color, bool middle, int w) const {
	int n = 0;
	for (unsigned i = first; i < lines.size() && (n + 1) * 11 <= h + 2; ++i, ++n) {
		int at = x;
		if (middle && !lines[i].empty()) { const Bit& last = lines[i].back(); at += (w - last.x - (last.key < 0 ? mc->font->width(last.text) : 12)) / 2; }
		for (unsigned k = 0; k < lines[i].size(); ++k) {
			const Bit& b = lines[i][k];
			if (b.key < 0) { if (!b.text.empty()) text(mc, b.text, at + b.x, y + n * 11, color); }
			else drawKey(mc, b.key, at + b.x, y + n * 11 - 2);
		}
	}
	return n;
}

void doll(Minecraft* mc, const std::string& texture, float cx, float y, float h, float turn, float step) {
	static HumanoidModel* model = NULL;
	if (!model) model = new HumanoidModel();
	const float s = h / 32; // the figure is 32 pixels high
	const float swing = Mth::sin(step) * 0.5f;
	glPushMatrix2();
	glTranslatef2(cx, y - 24 * s, 0);
	glScalef2(s, s, -s);
	glRotatef2(turn + 180, 0, 1, 0);
	glClear(GL_DEPTH_BUFFER_BIT);
	mc->textures->loadAndBindTexture(texture);
	glColor4f2(1, 1, 1, 1);
	glDisable2(GL_CULL_FACE);
	ModelPart* parts[6] = { &model->head, &model->body, &model->arm0, &model->arm1, &model->leg0, &model->leg1 };
	const float rot[6] = { 0, 0, swing, -swing, -swing, swing };
	for (int i = 0; i < 6; ++i) { parts[i]->xRot = rot[i]; parts[i]->yRot = parts[i]->zRot = 0; parts[i]->render(1); }
	glEnable2(GL_CULL_FACE);
	glPopMatrix2();
	glClear(GL_DEPTH_BUFFER_BIT);
}

void row(Minecraft* mc, int x, int y, int w, int tile, const std::string& name, const std::string& value, bool focused) {
	rect((float)x, (float)y, (float)w, 22, 0xff101010);
	{
		Flat flat;
		mc->textures->loadAndBindTexture("gui/widgets.png");
		glColor4f2(1, 1, 1, 1);
		Tesselator& t = Tesselator::instance;
		const float v = focused ? 86.0f : 66.0f, half = (w - 2) * 0.5f;
		t.begin();
		t.color(0xffffff);
		quad(t, x + 1.0f, y + 1.0f, half, 20, 1, v, half, 20);
		quad(t, x + 1 + half, y + 1.0f, half, 20, 199 - half, v, half, 20);
		t.draw();
	}
	int tx = x + 8;
	if (tile >= 0) {
		icon(mc, "terrain.png", x + 4.0f, y + 3.0f, 16, 16, (tile & 15) / 16.0f, (tile >> 4) / 64.0f, 1 / 16.0f, 1 / 64.0f);
		tx = x + 26;
	}
	const unsigned c = focused ? YELLOW : 0xffffffff;
	text(mc, name, tx, y + 7, c, true);
	if (!value.empty()) text(mc, value, x + w - 7 - mc->font->width(value), y + 7, c, true);
}

static void tab(Minecraft* mc, int x, int y, int w, int bottom, const char* name, bool on) {
	const float fx = (float)x, fy = (float)y, fw = (float)w, h = (float)bottom - y;
	rect(fx + 1, fy, fw - 2, 1, 0xff000000);
	rect(fx, fy + 1, 1, h - 1, 0xff000000);
	rect(fx + fw - 1, fy + 1, 1, h - 1, 0xff000000);
	rect(fx + 1, fy + 1, fw - 2, h - 1, on ? 0xffc6c6c6 : 0xff8b8b8b);
	rect(fx + 1, fy + 1, fw - 3, 2, on ? 0xffffffff : 0xffb4b4b4);
	rect(fx + 1, fy + 1, 2, h - 1, on ? 0xffffffff : 0xffb4b4b4);
	rect(fx + fw - 3, fy + 3, 2, h - 3, on ? 0xff8b8b8b : 0xff555555);
	text(mc, name, x + (w - mc->font->width(name)) / 2, y + (on ? 8 : 6), on ? 0xff404040 : 0xff2c2c2c);
}

void tabbed(Minecraft* mc, int x, int y, int w, int h, const char* const* names, int count, int selected, bool list) {
	const int tw = w / count;
	for (int i = 0; i < count; ++i) if (i != selected) tab(mc, x + i * tw + 1, y - 16, tw - 2, y + 1, names[i], false);
	panel(mc, x, y, w, h);
	// the open tab covers the panel's border, so that they are one piece
	tab(mc, x + selected * tw, y - 21, tw, y + 3, names[selected], true);
	if (!list) return;
	// the sunken list
	const float ix = x + 6.0f, iy = y + 6.0f, iw = w - 12.0f, ih = h - 12.0f;
	rect(ix, iy, iw, ih, 0xffffffff);
	rect(ix, iy, iw - 1, ih - 1, 0xff373737);
	rect(ix + 1, iy + 1, iw - 2, ih - 2, 0xffaeaeae);
}

void item(Minecraft* mc, const ItemInstance* it, float x, float y, bool count) {
	if (!it || it->isNull() || it->count <= 0) return;
	glColor4f2(1, 1, 1, 1);
	glPushMatrix2();
	glTranslatef2(0, 0, -20); // blocks are solid and must not poke through the near plane
	const bool clear = it->id == 95 || it->id == 160; // stained glass
	if (clear) blend(true);
	ItemRenderer::renderGuiItem(mc->font, mc->textures, it, x, y, true);
	if (clear) blend(false);
	glPopMatrix2();
	glDisable2(GL_DEPTH_TEST);
	if (it->shines()) {
		// shimmer: the icon once more on itself, in a purple that comes and goes
		const float pulse = 0.35f + 0.25f * Mth::sin(getTimeS() * 2.5f + x * 0.05f);
		glEnable2(GL_BLEND);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE);
		mc->textures->loadAndBindTexture("gui/items.png");
		const int n = it->getIcon();
		Tesselator& t = Tesselator::instance;
		t.begin();
		t.color(0.6f * pulse, 0.3f * pulse, 1.0f * pulse, 1.0f);
		quad(t, x, y, 16, 16, (float)(n % 16 * 16), n / 16 * 4.0f, 16, 4);
		t.draw();
		blend(false);
	}
	glDisable2(GL_TEXTURE_2D);
	ItemRenderer::renderGuiItemDecorations(it, x, y);
	glEnable2(GL_TEXTURE_2D);
	if (count && it->count > 1) {
		char s[12];
		sprintf(s, "%d", it->count);
		text(mc, s, (int)x + 17 - mc->font->width(s), (int)y + 9, 0xffffffff, true);
	}
	glEnable2(GL_DEPTH_TEST);
}

void text(Minecraft* mc, const std::string& s, int x, int y, unsigned color, bool shadow) {
	Flat flat;
	blend(true);
	if (shadow) mc->font->drawShadow(s, (float)x, (float)y, color);
	else mc->font->draw(s, (float)x, (float)y, color);
	blend(false);
}

void wrapped(Minecraft* mc, const std::string& s, int x, int y, int w, unsigned color) {
	std::string line, word;
	for (unsigned i = 0; i <= s.size(); ++i) {
		if (i < s.size() && s[i] != ' ') { word += s[i]; continue; }
		if (!line.empty() && mc->font->width(line + " " + word) > w) { text(mc, line, x, y, color); y += 10; line = word; }
		else line += (line.empty() ? "" : " ") + word;
		word = "";
	}
	text(mc, line, x, y, color);
}

void centered(Minecraft* mc, const std::string& s, int cx, int y, unsigned color) {
	text(mc, s, cx - mc->font->width(s) / 2, y, color, true);
}

void plate(Minecraft* mc, const std::string& s, int cx, int y) {
	const int w = mc->font->width(s) + 8;
	slate(cx - w / 2, y - 3, w, 14);
	centered(mc, s, cx, y);
}

void tooltip(Minecraft* mc, const ItemInstance& it, int x, int y, int sw, int sh) {
	std::vector<std::string> lines(1, it.getName());
	for (int i = 0; i < ItemInstance::MAX_ENCHANTS; ++i) if (it.enchantKind(i)) lines.push_back(Enchant::name(it.enchantKind(i), it.enchantLevel(i)));
	if (it.id == 373 || it.id == 438 || it.id == 440 || it.id == 441) { const std::vector<std::string> more = JavaItems::potionLines(it.id, it.getAuxValue()); lines.insert(lines.end(), more.begin(), more.end()); }
	{ const std::vector<std::string> more = JavaItems::moreLines(it); lines.insert(lines.end(), more.begin(), more.end()); }
	int w = 0;
	for (unsigned i = 0; i < lines.size(); ++i) w = Mth::Max(w, mc->font->width(!lines[i].empty() && lines[i][0] < 4 ? lines[i].substr(1) : lines[i]));
	w += 8;
	const int h = 14 + ((int)lines.size() - 1) * 10;
	// beside the pointer, a little above it
	const int lx = Mth::clamp(x + 15, 4, sw - w - 4), ty = Mth::clamp(y + 6 - h, 6, sh - h - 4);
	slate(lx, ty, w, h);
	for (unsigned i = 0; i < lines.size(); ++i)
	{
		static const unsigned INKS[4] = { 0xffb8c0c0, 0xffff5555, 0xffd070f0, 0xff7078ff };
		const int c = !lines[i].empty() && lines[i][0] < 4 && lines[i][0] > 0 ? lines[i][0] : 0;
		text(mc, c ? lines[i].substr(1) : lines[i], lx + 4, ty + 3 + i * 10, i ? INKS[c] : it.isEnchanted() ? 0xff55ffff : 0xffffffff, true);
	}
}

int hint(Minecraft* mc, int x, int y, Key key, const std::string& what) {
	const int w = keyWidth(key);
	drawKey(mc, key, x, y);
	if (what.empty()) return x + w + 1;
	text(mc, what, x + w + 2, y + 2, 0xffffffff, true);
	return x + w + 2 + mc->font->width(what) + 7;
}

void rune(Minecraft* mc, int ch, float x, float y, unsigned c) {
	Flat flat;
	mc->textures->loadAndBindTexture("font/ascii_sga.png");
	blend(true);
	Tesselator& t = Tesselator::instance;
	t.begin();
	t.colorABGR((c & 0xff00ff00) | ((c & 0xff0000) >> 16) | ((c & 0xff) << 16));
	quad(t, x, y, 8, 8, ch % 16 * 16.0f, ch / 16 * 16.0f, 16, 16); // a 128x128 sheet
	t.draw();
	blend(false);
}

void panorama(Minecraft* mc) {
	const float time = getTimeS() * 20;
	glDisable2(GL_FOG);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix2();
	glLoadIdentity2();
	gluPerspective(80, mc->aspectRatio(), 0.05f, 10);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix2();
	glLoadIdentity2();
	glRotatef2(180, 1, 0, 0);
	glRotatef2(Mth::sin(time / 400) * 12 + 8, 1, 0, 0);
	glRotatef2(-time * 0.1f, 0, 1, 0);
	glDisable2(GL_CULL_FACE);
	glDisable2(GL_DEPTH_TEST);
	glDisable2(GL_ALPHA_TEST);
	glColor4f2(1, 1, 1, 1);
	Tesselator& t = Tesselator::instance;
	for (int i = 0; i < 6; ++i) {
		char name[32];
		sprintf(name, "gui/panorama_%d.png", i);
		glPushMatrix2();
		if (i < 4) glRotatef2(i == 3 ? -90.0f : i * 90.0f, 0, 1, 0);
		else glRotatef2(i == 4 ? 90.0f : -90.0f, 1, 0, 0);
		mc->textures->loadAndBindTexture(name);
		glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		t.begin();
		t.color(0xffffff);
		t.vertexUV(-1, -1, 1, 0, 0);
		t.vertexUV( 1, -1, 1, 1, 0);
		t.vertexUV( 1,  1, 1, 1, 1);
		t.vertexUV(-1,  1, 1, 0, 1);
		t.draw();
		glPopMatrix2();
	}
	glEnable2(GL_ALPHA_TEST);
	glEnable2(GL_DEPTH_TEST);
	glEnable2(GL_CULL_FACE);
	glMatrixMode(GL_PROJECTION);
	glPopMatrix2();
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix2();
	rect(0, 0, (float)mc->guiWidth(), (float)mc->guiHeight(), 0x28000000);
}

void logo(Minecraft* mc, int cx, int y, bool edition) {
	image(mc, "gui/logo_java.png", (float)cx - 137, (float)y, 0, 0, 155, 44);
	image(mc, "gui/logo_java.png", (float)cx + 18, (float)y, 0, 45, 119, 44);
	if (!edition) return;
	// the plate under it
	const std::string s = "XBOX EDITION";
	const int n = mc->font->width(s), t = y + 43;
	glPushMatrix2();
	glTranslatef2(cx - n * 0.7f, (float)t, 0);
	glScalef2(1.4f, 1.25f, 1);
	for (int k = 0; k < 9; ++k) if (k != 4) text(mc, s, k % 3 - 1, k / 3 - 1, 0xff141414);
	text(mc, s, 0, 0, 0xffd6d6d6);
	glPopMatrix2();
}

void freeMenuTextures(Minecraft* mc) {
	char name[32];
	for (int i = 0; i < 6; ++i) { sprintf(name, "gui/panorama_%d.png", i); mc->textures->unload(name); }
}

void click(Minecraft* mc) { mc->soundEngine->playUI("random.click", 1, 1); }

}
