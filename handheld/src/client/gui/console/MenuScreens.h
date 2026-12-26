#ifndef CONSOLE_MENU_SCREENS_H__
#define CONSOLE_MENU_SCREENS_H__
#include "ConsoleGui.h"
#include "../Screen.h"
#include "../../../world/level/storage/LevelStorageSource.h"
#include <functional>

/** A titled column of buttons worked with the d-pad. */
class ConsoleMenu: public Screen
{
public:
	ConsoleMenu(): focus(0), first(0) {}
	virtual void render(int xm, int ym, float a);
	virtual bool padEvent(int e);
	virtual bool isInGameScreen() { return false; }
protected:
	struct Entry { std::string label; int id; bool active; };
	void add(int id, const std::string& label, bool active = true) { Entry e = { label, id, active }; entries.push_back(e); }
	virtual void chosen(int id) {}
	virtual void adjusted(int id, int dir) {}
	virtual void refresh() {}
	virtual void drawHeader();
	virtual void drawHints();
	virtual int top() { return 60; }
	void drawBackdrop();

	std::vector<Entry> entries;
	std::string title;
	int focus, first;
};

class ConsoleMainMenu: public ConsoleMenu
{
public:
	void init();
	bool padEvent(int e);
protected:
	void chosen(int id);
	void drawHeader();
	void drawHints();
	int top() { return 92; }
private:
	std::string line; // the yellow one
};

/** The world menu: Load, Create and Join along the top of one panel. */
class ConsoleTabs: public ConsoleMenu
{
public:
	enum Tab { LOAD, CREATE, JOIN };
	ConsoleTabs(Tab tab): tab(tab) {}
	void render(int xm, int ym, float a);
	bool padEvent(int e);
protected:
	void addRow(int id, int tile, const std::string& label, const std::string& value = "");
	void clearRows() { entries.clear(); rows.clear(); }
	void drawHints();
	virtual void drawEmpty() {}
	struct Row { int tile; std::string value; };
	std::vector<Row> rows;
	Tab tab;
};

class ConsoleWorldList: public ConsoleTabs
{
public:
	/// Opens on Load when there is something to load
	ConsoleWorldList(): ConsoleTabs(LOAD), choose(true) {}
	ConsoleWorldList(Tab t): ConsoleTabs(t), choose(false) {}
	void init();
	bool padEvent(int e);
	void tick();
protected:
	void chosen(int id);
	void drawHints();
	void drawEmpty();
private:
	void listGames();
	std::vector<unsigned> addresses;
	void load(const LevelSummary& l);
	void tutorial();
	LevelSummaryList levels;
	bool choose;
};

/** A panel with all kinds of things in it, one under the other, that moves along when there are more than fit. */
class ConsoleList: public Screen
{
public:
	ConsoleList(): focus(-1), first(0), px(0), py(0), pw(0), ph(0) {}
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
protected:
	enum Kind { GAP, LABEL, CHECK, BUTTON, SLIDER, KEYS, FIXED, FIELD, STRIP };
	struct Item { Kind kind; int id; std::string text, help; bool on, active; float at; int key; };
	Item& add(Kind kind, int id, const std::string& text, bool active = true);
	static int heightOf(Kind k);
	virtual void build() = 0;
	void rebuild() { items.clear(); build(); }
	virtual void chosen(int id) {}
	virtual void adjusted(int id, int dir) {}
	virtual void back() = 0;
	virtual void drawPanel();
	virtual void drawAround() {}
	virtual void drawHints();
	virtual void drawItem(const Item& it, int x, int y, int w, bool focused);
	void place(int x, int y, int w, int h) { px = x; py = y; pw = w; ph = h; }
	void show(); // moves the list to where the focus is
	virtual void drawBackdrop();
	std::vector<Item> items;
	int focus, first, px, py, pw, ph;
};

class ConsoleCreateWorld: public ConsoleList
{
public:
	/// fresh: forget what was typed last time
	ConsoleCreateWorld(bool fresh);
	void init();
protected:
	void build();
	void chosen(int id);
	void adjusted(int id, int dir);
	void back();
	void drawAround();
	void drawItem(const Item& it, int x, int y, int w, bool focused);
};

/** Behind More Options: how the world is made, and the rules it goes by. */
class ConsoleMoreOptions: public ConsoleList
{
public:
	ConsoleMoreOptions(int page): page(page) {}
	void init();
	bool padEvent(int e);
protected:
	void build();
	void chosen(int id);
	void adjusted(int id, int dir);
	void back();
	void drawPanel();
	void drawAround();
	void drawHints();
	int page;
};

/** Help & Options: opened from the title and from the pause menu. */
class ConsoleHelp: public ConsoleMenu
{
public:
	void init();
	bool padEvent(int e);
protected:
	void chosen(int id);
	void drawHeader();
	int top() { return 88; }
};

class ConsoleSkins: public Screen
{
public:
	ConsoleSkins();
	void init();
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
private:
	void fill();
	std::vector<int> shown;
	int pack, at;
	float slide, last;
};

class ConsoleHowToList: public ConsoleList
{
public:
	ConsoleHowToList(int at = 0): start(at) {}
	void init();
protected:
	void build();
	void chosen(int id);
	void back();
	void drawAround();
	int start;
};

class ConsoleHowTo: public Screen
{
public:
	ConsoleHowTo(int page): page(page), line(0) {}
	void init();
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
private:
	void picture(int x, int y, int w, int h);
	int page, line, fits;
	ConsoleGui::Page words;
};

class ConsoleOptions: public ConsoleList
{
public:
	void init();
protected:
	void build();
	void chosen(int id) { adjusted(id, 1); }
	void adjusted(int id, int dir);
	void back();
};

/** What every button does; A on a line and the next button pressed is put there. */
class ConsoleControls: public ConsoleList
{
public:
	ConsoleControls(): waiting(-1), armed(false), justSet(false) {}
	void init();
	void render(int xm, int ym, float a);
	bool padEvent(int e);
protected:
	void build();
	void chosen(int id);
	void back();
	void drawHints();
	int waiting;
	bool armed, justSet;
};

/** The same as a picture of the original Xbox's controller. */
class ConsoleController: public Screen
{
public:
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
};

class ConsoleCredits: public Screen
{
public:
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
};

class ConsolePause: public ConsoleMenu
{
public:
	void init();
	bool padEvent(int e);
protected:
	void chosen(int id);
	void drawHeader();
	int top() { return 92; }
};

/** Back in the game: who is playing, and the way to the host's options. */
class ConsolePlayers: public Screen
{
public:
	ConsolePlayers(): focus(1) {}
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
private:
	int focus;
};

class ConsoleHostOptions: public ConsoleList
{
public:
	void init();
protected:
	void drawBackdrop() {}
	void build();
	void chosen(int id);
	void back();
};

/** A question with a few answers; the last thing drawn is what lies behind it, darkened. */
class ConsoleDialog: public Screen
{
public:
	typedef std::function<void(int)> Answer; // the button's number, -1 for B
	ConsoleDialog(const std::string& title, const std::string& text, const std::vector<std::string>& buttons, const Answer& answer): title(title), words(text), buttons(buttons), answer(answer), focus(0) {}
	static std::vector<std::string> options(const char* a, const char* b = NULL, const char* c = NULL);
	void init();
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
private:
	std::string title, words;
	std::vector<std::string> buttons;
	Answer answer;
	ConsoleGui::Page page;
	int focus;
};

/** Types into one or more lines, then calls back. */
class ConsoleKeyboard: public Screen
{
public:
	typedef std::vector<std::string> Lines;
	ConsoleKeyboard(const std::string& title, const Lines& lines, int maxLength, const std::function<void(const Lines&)>& done);
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
private:
	void finish();
	std::string title;
	Lines lines, original;
	int maxLength, line, row, col;
	bool shift;
	std::function<void(const Lines&)> done;
};
#endif
