#ifndef CONSOLE_TUTORIAL_H__
#define CONSOLE_TUTORIAL_H__
class Minecraft;

/** Hints for the first day, shown one at a time in the tutorial world. The step is saved with it. */
class Tutorial
{
public:
	static const char* const WORLD;
	static const int SEED;
	static bool off;
	static void tick(Minecraft* mc);
	static void render(Minecraft* mc, int screenWidth);
private:
	/// Every kind of block once: its name and what it is for
	static void lookTick(Minecraft* mc);
	static bool lookRender(Minecraft* mc, int screenWidth);
};
#endif
