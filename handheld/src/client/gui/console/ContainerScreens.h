#ifndef CONSOLE_CONTAINER_SCREENS_H__
#define CONSOLE_CONTAINER_SCREENS_H__
#include "ConsoleGui.h"
#include "../Screen.h"
#include "../../../world/item/crafting/Recipe.h"

class Container;
class BaseContainerMenu;
class FurnaceTileEntity;
class ChestTileEntity;
class JavaTileEntity;
class BookModel;

/**
 * Slots with a cursor that jumps between them and a stack held in hand:
 * A picks up or puts down, X does half or one, Y sends across, B closes.
 */
class SlotScreen: public Screen
{
public:
	SlotScreen(): cursor(0), out(0), menu(NULL), telling(false) { held.setNull(); }
	~SlotScreen();
	void render(int xm, int ym, float a);
	void tick();
	void removed();
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
	bool closeOnPlayerHurt() { return true; }
protected:
	enum Kind { MAIN, HOTBAR, OTHER, ARMOR, FUEL, RESULT, BUTTON };
	struct Slot { Container* box; int index, x, y; Kind kind; };
	void addSlot(Container* box, int index, int x, int y, Kind kind) { Slot s = { box, index, x, y, kind }; list.push_back(s); }
	void addInventory(int x, int y);
	virtual void drawPanel() = 0;
	virtual void drawExtra(float a) {}

	ItemInstance get(const Slot& s) const;
	void put(const Slot& s, const ItemInstance& item);
	virtual bool accepts(const Slot& s, const ItemInstance& item) const;
	virtual int limit(const Slot& s, const ItemInstance& item) const;
	virtual bool mayTake(const Slot& s) const { return true; }
	/// So many were taken out of a RESULT slot
	virtual void taken(const Slot& s, const ItemInstance& item, int count) {}
	virtual void pressed(const Slot& s) {}
	virtual const char* buttonName() const { return "Enchant"; }
	virtual void changed(const Slot& s) {}
	/// Adds what fits, leaves the rest in item
	void merge(const Slot& s, ItemInstance& item);
	void sendAcross(const Slot& from);
	virtual bool furnaceRules() const { return false; }
	void move(int dx, int dy);
	void close();
	void throwOut(int count);

	std::vector<Slot> list;
	int cursor, left, topY;
	int out; // the pointer has gone off the panel with a stack: -1 left, 1 right
	ItemInstance held;
	BaseContainerMenu* menu;
	bool telling; // "What's This?" is on
	/// Round the thing the cursor is on when that is a button
	virtual void drawFocus(const Slot& s);
	virtual const char* takeName() const { return "Take"; }
};

class ConsoleInventoryScreen: public SlotScreen
{
public:
	void init();
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
protected:
	void drawPanel();
	void drawExtra(float a);
};

class ConsoleChestScreen: public SlotScreen
{
public:
	ConsoleChestScreen(ChestTileEntity* chest);
	void render(int xm, int ym, float a);
	void tick();
	void init();
	void removed();
protected:
	void drawPanel();
	ChestTileEntity* chest;
	ChestTileEntity* half; // of a joined one, the second
	bool opened;
};

class ConsoleFurnaceScreen: public SlotScreen
{
public:
	ConsoleFurnaceScreen(FurnaceTileEntity* furnace);
	void init();
protected:
	void drawPanel();
	void drawExtra(float a);
	void taken(const Slot& s, const ItemInstance& item, int count);
	bool furnaceRules() const { return true; }
	FurnaceTileEntity* furnace;
};

/** Holds what lies on an enchanting table or anvil while its screen is open. */
class BenchContainer;

class ConsoleEnchantScreen: public SlotScreen
{
public:
	ConsoleEnchantScreen(int x, int y, int z);
	~ConsoleEnchantScreen();
	void init();
	void removed();
	void tick();
protected:
	void drawPanel();
	void drawExtra(float a);
	bool accepts(const Slot& s, const ItemInstance& item) const;
	int limit(const Slot& s, const ItemInstance& item) const;
	void pressed(const Slot& s);
	void changed(const Slot& s) { offer(); }
	void offer();
	bool can(int i) const;
	BenchContainer* bench;
	int bx, by, bz, cost[3];
	int clueKind[3], clueLevel[3];
	float time, open, oOpen, flip, oFlip, flipTo;
	BookModel* book;
};

class ConsoleAnvilScreen: public SlotScreen
{
public:
	ConsoleAnvilScreen(int x, int y, int z);
	~ConsoleAnvilScreen();
	void init();
	void removed();
	void tick();
protected:
	void drawPanel();
	void drawExtra(float a) {}
	bool mayTake(const Slot& s) const;
	void pressed(const Slot& s);
	void drawFocus(const Slot& s);
	const char* buttonName() const { return "Rename"; }
	std::string wanted;
	int namedFor;
	void taken(const Slot& s, const ItemInstance& item, int count);
	void changed(const Slot& s) { if (s.kind == OTHER) work(); }
	void work();
	BenchContainer* bench;
	int ax, ay, az, price, used;
};

class ConsoleBrewingScreen: public SlotScreen
{
public:
	ConsoleBrewingScreen(JavaTileEntity* stand);
	void init();
protected:
	void drawPanel();
	bool accepts(const Slot& s, const ItemInstance& item) const;
	int limit(const Slot& s, const ItemInstance& item) const { return s.kind == OTHER && s.index < 3 ? 1 : SlotScreen::limit(s, item); }
	JavaTileEntity* stand;
};

/** What a villager offers: a row for each trade, A makes it. */
class ConsoleTradeScreen: public SlotScreen
{
public:
	ConsoleTradeScreen(int villager): villager(villager) {}
	void init();
	void tick();
protected:
	void drawPanel();
	void pressed(const Slot& s);
	const char* buttonName() const { return list[cursor].index == 99 ? "Close" : "Trade"; }
	int have(int id) const;
	void drawFocus(const Slot& s);
	struct Offer { ItemInstance a, b, out; };
	std::vector<Offer> offers;
	int villager;
};

/** Every block and item, by category; A puts one in the held hotbar slot. */
class ConsoleCreativeScreen: public Screen
{
public:
	ConsoleCreativeScreen(): tab(0), cursor(0), row0(0), out(0), lesson(-1), low(false), telling(false) { held.setNull(); }
	void init();
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
private:
	void fillTab();
	const ItemInstance* pointed() const;
	static const int COLS = 10, ROWS = 5;
	ItemInstance held;
	bool low, telling; // the cursor is on the quick select row
	int left, topY;
	std::vector<int> slotsInTab;
	int tab, cursor, row0, out, lesson;
};

/**
 * Category tabs along the top, recipe types down the side, a strip of recipes
 * with variants above and below, then the grid and the inventory.
 */
class ConsoleCraftingScreen: public Screen
{
public:
	enum Station { HAND, WORKBENCH, STONECUTTER };
	ConsoleCraftingScreen(Station station): station(station), type(0), tab(0), column(0), scroll(0) {}
	void init();
	void render(int xm, int ym, float a);
	bool padEvent(int e);
	bool isInGameScreen() { return false; }
	bool closeOnPlayerHurt() { return true; }
private:
	enum { TABS = 7, STRIP = 12 };
	struct Choice { Recipe* recipe; ItemInstance result; std::string name; bool can; };
	struct Group { std::string key; std::vector<Choice> choices; int selected, order; bool operator<(const Group& g) const { return order < g.order; } };
	static bool byRank(const Choice& a, const Choice& b);
	void recheck();
	bool canMake(Recipe* recipe) const;
	int countOf(const ItemInstance& need) const;
	void craft();
	Group* current();
	std::vector<Group>& groups() { return type == 1 ? dyes : tabs[tab]; }

	void drawTab(int x, int y, int w, int h, bool selected, bool side);
	void drawTabIcon(int tab, int x, int y);

	Station station;
	std::vector<Group> tabs[TABS], dyes;
	int type, tab, column, scroll;
};
#endif
