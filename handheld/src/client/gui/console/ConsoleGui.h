#ifndef CONSOLE_GUI_H__
#define CONSOLE_GUI_H__
#include <string>
#include <vector>
#include "../../../world/item/ItemInstance.h"
class Minecraft;

/** What a screen hears from the pad; directions repeat while held. */
enum PadEvent { PAD_LEFT, PAD_RIGHT, PAD_UP, PAD_DOWN, PAD_A, PAD_B, PAD_X, PAD_Y, PAD_PREV, PAD_NEXT, PAD_START, PAD_BACK };

/** Drawing shared by the console-style screens and the HUD. Units are GUI pixels (320x240). */
namespace ConsoleGui
{
	/// Old televisions cut off the picture's edge: nothing that has to be read goes nearer than this (5%)
	inline int safeX(int screenWidth) { return (screenWidth * 5 + 99) / 100; }
	inline int safeY(int screenHeight) { return (screenHeight * 5 + 99) / 100; }

	enum Key { KEY_A, KEY_B, KEY_X, KEY_Y, KEY_WHITE, KEY_BLACK, KEY_LT, KEY_RT, KEY_BACK, KEY_START,
		KEY_LS, KEY_RS, KEY_LS_CLICK, KEY_RS_CLICK, KEY_PAD, KEY_NONE };
	/// The picture for a button by its bit in XboxPad; KEY_NONE for -1
	Key keyOf(int bit);
	const char* keyName(int bit);

	void image(Minecraft* mc, const char* texture, float x, float y, int sx, int sy, int w, int h, float alpha = 1);
	/// Part of a sheet stretched to w x h; u, v, uw, vh are fractions of the sheet
	void icon(Minecraft* mc, const char* texture, float x, float y, float w, float h, float u, float v, float uw, float vh);
	void rect(float x, float y, float w, float h, unsigned argb);
	void panel(Minecraft* mc, int x, int y, int w, int h);
	void slots(Minecraft* mc, int x, int y, int columns, int rows, int cell = 18);
	void highlight(int x, int y, int size = 16);
	/// The console editions' pointer: a white star with four points
	void pointer(Minecraft* mc, int cx, int cy);
	/// One sentence about it, or nothing
	std::string describe(const ItemInstance& item);
	/// What a thing is for, on a dark plate at the right ("What's This?")
	void about(Minecraft* mc, const ItemInstance& item, int screenW, int screenH);
	/// A yellow line of the title screen, tilted and breathing
	void splash(Minecraft* mc, const std::string& s, int cx, int y);
	void button(Minecraft* mc, int x, int y, int w, const std::string& text, bool focused, bool active = true);
	/// The same at any height, with the words at the left when there is a value or a picture for the right
	void bar(Minecraft* mc, int x, int y, int w, int h, const std::string& text, bool focused, bool active = true, bool leftward = false);
	/// Slate-blue glass with a thin white edge: explanations, hints and item names are written on it
	void slate(int x, int y, int w, int h);
	/// A box to tick with its words after it
	void check(Minecraft* mc, int x, int y, const std::string& name, bool on, bool focused, bool active = true);
	/// A black bar with a knob; at is 0 to 1
	void slider(Minecraft* mc, int x, int y, int w, const std::string& text, float at, bool focused);
	/// A box of typed words
	void field(Minecraft* mc, int x, int y, int w, const std::string& text, bool focused);
	/// Yellow arrows: more above, more below. x is the right end of the pair
	void more(int x, int y, bool up, bool down);
	void triangle(int x, int y, int way); // 0 up, 1 down, 2 right, 3 left
	/// Words with pictures of buttons among them ("Press {A} to jump"); | starts a new line
	struct Page {
		struct Bit { std::string text; int key, x; };
		std::vector<std::vector<Bit> > lines;
		void set(Minecraft* mc, const std::string& words, int w);
		/// Draws lines first.. that fit into h; how many did
		int draw(Minecraft* mc, int x, int y, int h, int first, unsigned color = 0xffffffff, bool middle = false, int w = 0) const;
	};
	/// The player as a doll, h high, with its feet at (cx, y)
	void doll(Minecraft* mc, const std::string& texture, float cx, float y, float h, float turn, float step);
	/// A wide list row: a block face at the left, then the name; the value goes to the right
	void row(Minecraft* mc, int x, int y, int w, int tile, const std::string& name, const std::string& value, bool focused);
	/// A panel with the tabs of the world menu along its top; y is where the panel starts
	void tabbed(Minecraft* mc, int x, int y, int w, int h, const char* const* names, int count, int selected, bool list = true);
	void item(Minecraft* mc, const ItemInstance* item, float x, float y, bool count = true);
	void text(Minecraft* mc, const std::string& s, int x, int y, unsigned color = 0xff404040, bool shadow = false);
	void wrapped(Minecraft* mc, const std::string& s, int x, int y, int w, unsigned color = 0xff404040);
	void centered(Minecraft* mc, const std::string& s, int cx, int y, unsigned color = 0xffffffff);
	/// A name on a dark plate, as for item names
	void plate(Minecraft* mc, const std::string& s, int cx, int y);
	/// The name, and what it is enchanted with under it, beside a slot at (x, y)
	void tooltip(Minecraft* mc, const ItemInstance& item, int x, int y, int screenW, int screenH);
	/// Draws a button prompt, returns the x after it
	int hint(Minecraft* mc, int x, int y, Key key, const std::string& what);
	/// One letter of the enchanting table's alphabet, 8 x 8
	void rune(Minecraft* mc, int letter, float x, float y, unsigned argb);
	void panorama(Minecraft* mc);
	void logo(Minecraft* mc, int cx, int y, bool edition = true);
	/// The panorama is 1.5 MB; drop it once a world is loading
	void freeMenuTextures(Minecraft* mc);
	void click(Minecraft* mc);
}
#endif
