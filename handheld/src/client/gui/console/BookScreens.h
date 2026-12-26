#ifndef CONSOLE_BOOK_SCREENS_H__
#define CONSOLE_BOOK_SCREENS_H__
#include "ConsoleGui.h"
#include "MenuScreens.h"
#include "../Screen.h"

/** The book in the hand: pages of eight lines, written with the keyboard until it is signed. */
class ConsoleBookScreen: public Screen
{
public:
	ConsoleBookScreen(int page = 0): page(page) {}
	void init();
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return true; }
	bool isPauseScreen() { return false; }
private:
	enum { ROWS = 8, WIDE = 19, PAGES = 20 };
	void keep();
	std::vector<std::string> pages;
	int page;
	bool written;
};

/** A command block: the line, when it runs, and how it went. */
class ConsoleCommandScreen: public ConsoleMenu
{
public:
	ConsoleCommandScreen(int x, int y, int z): bx(x), by(y), bz(z) {}
	void init();
	bool padEvent(int e);
	bool isInGameScreen() { return true; }
protected:
	void chosen(int id);
	void adjusted(int id, int dir) { chosen(id); }
	void drawHeader();
	int top() { return 76; }
	int bx, by, bz;
	std::string said;
};

/** Saves the blocks beside a structure block under a name, and puts them back anywhere. */
class ConsoleStructureScreen: public ConsoleMenu
{
public:
	ConsoleStructureScreen(int x, int y, int z): bx(x), by(y), bz(z) {}
	void init();
	bool padEvent(int e);
	bool isInGameScreen() { return true; }
protected:
	void chosen(int id);
	void adjusted(int id, int dir);
	void drawHeader();
	int bx, by, bz;
	std::string said;
};

/** Dyes a pattern onto the banner in the hand. */
class ConsoleBannerScreen: public Screen
{
public:
	ConsoleBannerScreen(): pattern(0), color(0) {}
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return true; }
	bool isPauseScreen() { return false; }
private:
	int dyes(int color);
	int pattern, color;
};
#endif
