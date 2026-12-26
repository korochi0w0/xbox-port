// Entry point for the original Xbox (nxdk). The same file builds for a PC
// with SDL + OpenGL, which is how the port is tested without a console.
#include <SDL.h>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <cmath>
#include <cstdarg>
#include <cstdio>

#ifdef NXDK
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <hal/debug.h>
#include <hal/video.h>
#include <hal/xbox.h>
#include <nxdk/mount.h>
#include "platform/xbox/xbox_gl.h"
extern "C" void pb_show_debug_screen(void);
#include <excpt.h>
#endif

#include "NinecraftApp.h"
#include "platform/xbox/xbox_fs.h"
#include "platform/xbox/xbox_pad.h"
#include "platform/input/Mouse.h"
#include "platform/input/Multitouch.h"
#include "platform/input/Keyboard.h"
#include "client/player/LocalPlayer.h"
#include "world/entity/player/Inventory.h"
#include "client/gui/Screen.h"
#include "client/gui/console/ContainerScreens.h"
#include "client/gui/console/MenuScreens.h"
#include "world/level/tile/JavaTiles.h"
#include "world/level/Level.h"
#include "client/renderer/gles.h"

#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_SIMD
#define STB_IMAGE_IMPLEMENTATION
#include "../project/xbox/third_party/stb_image.h"

static const int WIDTH = 640, HEIGHT = 480;

static unsigned char* readWholeFile(const char* name, int* size) {
	FILE* fp = fopen(name, "rb");
	if (!fp) return NULL;
	fseek(fp, 0, SEEK_END);
	*size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	unsigned char* data = new unsigned char[*size + 1];
	const int got = fread(data, 1, *size, fp);
	fclose(fp);
	if (got != *size) { delete[] data; return NULL; }
	data[*size] = 0;
	return data;
}

class AppPlatform_xbox: public AppPlatform
{
public:
	TextureData loadTexture(const std::string& filename_, bool textureFolder) {
		TextureData out;
		const std::string name = textureFolder ? "data/images/" + filename_ : filename_;
		int size, comp;
		unsigned char* file = readWholeFile(name.c_str(), &size);
		if (!file) { LOGI("Couldn't find file: %s\n", name.c_str()); return out; }
		unsigned char* px = stbi_load_from_memory(file, size, &out.w, &out.h, &comp, 4);
		delete[] file;
		if (!px) { LOGE("Bad image: %s\n", name.c_str()); return out; }
		out.numBytes = out.w * out.h * 4;
		out.data = new unsigned char[out.numBytes];
		memcpy(out.data, px, out.numBytes);
		stbi_image_free(px);
		return out;
	}
	BinaryBlob readAssetFile(const std::string& filename) {
		int size = 0;
		unsigned char* d = readWholeFile(("data/" + filename).c_str(), &size);
		return d ? BinaryBlob(d, size) : BinaryBlob();
	}
	int getScreenWidth()  { return WIDTH; }
	int getScreenHeight() { return HEIGHT; }
	bool supportsTouchscreen() { return false; }
	bool isNetworkEnabled(bool) { return false; }
};

//
// Controller
//
// In game: sticks move/look, the buttons do what Options::padKeys says (Help & Options,
//          Controls), Start pauses, Back shows the players and the host's options.
//          The d-pad also switches slot and camera while you are not flying.
// Menus:   either stick or the d-pad moves, A selects, B goes back.
//
XboxPad g_pad, g_play;

static unsigned moved(unsigned now, unsigned from, unsigned to) { return (now & from) ? to : 0; }

/// What the player's layout makes of the controller. Menus always read it as it is.
static XboxPad laidOut(const XboxPad& p, const Options& o) {
	XboxPad q = p;
	if (o.padSouthpaw) {
		std::swap(q.lx, q.rx); std::swap(q.ly, q.ry);
		q.now = (q.now & ~(XboxPad::LSTICK | XboxPad::RSTICK)) | moved(p.now, XboxPad::LSTICK, XboxPad::RSTICK) | moved(p.now, XboxPad::RSTICK, XboxPad::LSTICK);
	}
	const unsigned was = q.now;
	q.now = 0;
	for (int i = 0; i < PadAction::COUNT; ++i) if (o.padKeys[i] >= 0 && (was >> o.padKeys[i] & 1)) q.now |= 1u << i;
	return q;
}

static SDL_GameController* s_controller = NULL;
static float s_curX = WIDTH / 2, s_curY = HEIGHT / 2;
static float s_lookX = 0, s_lookY = 0;

static float axis(SDL_GameControllerAxis a) {
	float v = SDL_GameControllerGetAxis(s_controller, a) / 32767.0f;
	const float dead = 0.22f;
	if (v > -dead && v < dead) return 0;
	return (v > 0 ? v - dead : v + dead) / (1 - dead);
}

static void readController() {
	SDL_Event e;
	while (SDL_PollEvent(&e)) {
		if (e.type == SDL_CONTROLLERDEVICEADDED && !s_controller)
			s_controller = SDL_GameControllerOpen(e.cdevice.which);
		else if (e.type == SDL_CONTROLLERDEVICEREMOVED && s_controller
			&& e.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(s_controller))) {
			SDL_GameControllerClose(s_controller);
			s_controller = NULL;
		}
#ifndef NXDK
		else if (e.type == SDL_QUIT) exit(0);
#endif
	}
	if (!s_controller) return;
	g_pad.lx = axis(SDL_CONTROLLER_AXIS_LEFTX);
	g_pad.ly = axis(SDL_CONTROLLER_AXIS_LEFTY);
	g_pad.rx = axis(SDL_CONTROLLER_AXIS_RIGHTX);
	g_pad.ry = axis(SDL_CONTROLLER_AXIS_RIGHTY);
	g_pad.now = 0;
	for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX && b < 24; ++b)
		if (SDL_GameControllerGetButton(s_controller, (SDL_GameControllerButton)b)) g_pad.now |= 1u << b;
	if (SDL_GameControllerGetAxis(s_controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT)  > 8000) g_pad.now |= XboxPad::LT;
	if (SDL_GameControllerGetAxis(s_controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 8000) g_pad.now |= XboxPad::RT;
}

/// The open screen's events. Directions come from the d-pad or either stick and repeat.
static void feedMenu(NinecraftApp* app, unsigned pressed, float dt) {
	static int lastDir = -1;
	static float wait = 0;
	const float x = fabsf(g_pad.lx) > fabsf(g_pad.rx) ? g_pad.lx : g_pad.rx, y = fabsf(g_pad.ly) > fabsf(g_pad.ry) ? g_pad.ly : g_pad.ry;
	int dir = -1;
	if (g_pad.now & XboxPad::LEFT) dir = PAD_LEFT;
	else if (g_pad.now & XboxPad::RIGHT) dir = PAD_RIGHT;
	else if (g_pad.now & XboxPad::UP) dir = PAD_UP;
	else if (g_pad.now & XboxPad::DOWN) dir = PAD_DOWN;
	else if (fabsf(x) > 0.5f && fabsf(x) > fabsf(y)) dir = x < 0 ? PAD_LEFT : PAD_RIGHT;
	else if (fabsf(y) > 0.5f) dir = y < 0 ? PAD_UP : PAD_DOWN;
	wait -= dt < 0.1f ? dt : 0.1f; // a slow frame is not a long press
	if (dir >= 0 && (dir != lastDir || wait <= 0)) {
		wait = dir != lastDir ? 0.35f : 0.1f;
		app->padEvent(dir);
	}
	lastDir = dir;

	static const struct { unsigned button; int event; } map[] = {
		{ XboxPad::A, PAD_A }, { XboxPad::B, PAD_B }, { XboxPad::X, PAD_X }, { XboxPad::Y, PAD_Y }, { XboxPad::START, PAD_START }, { XboxPad::BACK, PAD_BACK },
		{ XboxPad::LT | XboxPad::BTN_WHITE, PAD_PREV }, { XboxPad::RT | XboxPad::BTN_BLACK, PAD_NEXT } };
	for (unsigned i = 0; i < sizeof(map) / sizeof(map[0]); ++i) {
		if (!(pressed & map[i].button)) continue;
		if (!app->padEvent(map[i].event) && map[i].event == PAD_B) { app->handleBack(true); app->handleBack(false); }
	}
}

/// Puts the block you look at in your hand: out of nothing in Creative, else if you have one
static void pickBlock(NinecraftApp* app) {
	const HitResult& hit = app->hitResult;
	if (hit.type != TILE) return;
	const int tile = app->level->getTile(hit.x, hit.y, hit.z);
	if (tile <= 0) return;
	const ItemInstance want = JavaTiles::itemOf(tile, app->level->getData(hit.x, hit.y, hit.z));
	if (want.isNull()) return;
	Inventory* inv = app->player->inventory;
	const int base = Inventory::MAX_SELECTION_SIZE;
	for (int i = 0; i < 36; ++i) {
		ItemInstance* it = inv->getItem(base + i);
		if (!it || it->isNull() || it->id != want.id || it->getAuxValue() != want.getAuxValue()) continue;
		if (i < 9) { inv->selectSlot(i); return; }
		if (app->isCreativeMode()) continue;
		ItemInstance from = *it, there;
		there.setNull();
		if (ItemInstance* h = inv->getItem(base + inv->selected)) there = *h;
		inv->setItem(base + inv->selected, &from);
		if (there.isNull()) inv->clearSlot(base + i); else inv->setItem(base + i, &there);
		return;
	}
	if (app->isCreativeMode()) { ItemInstance one(want); inv->setItem(base + inv->selected, &one); }
}

static void feedInput(NinecraftApp* app, float dt) {
	static bool wasMenu = true;
	static unsigned held = 0;
	static bool sneak = false;
	const bool menu = app->screen != NULL || !app->player;
	g_play = laidOut(g_pad, app->options);
	const unsigned now = menu ? g_pad.now : g_play.now | (g_pad.now & XboxPad::START ? 1u << 30 : 0) | (g_pad.now & XboxPad::BACK ? 1u << 29 : 0)
		| (g_pad.now & (XboxPad::UP | XboxPad::LEFT | XboxPad::RIGHT)) << 8; // the cross, above the actions
	#define DOES(a) (1u << PadAction::a)
	if (menu != wasMenu) held = now; // the button that opened or closed the menu is done
	const unsigned pressed  = now & ~held;
	const unsigned released = held & ~now;
	held = now;

	if (menu != wasMenu) {
		// don't carry a held trigger or button across the switch
		Mouse::feed(1, 0, (int)s_curX, (int)s_curY);
		Mouse::feed(2, 0, (int)s_curX, (int)s_curY);
		Multitouch::feed(1, 0, (int)s_curX, (int)s_curY, 0);
		Keyboard::feed(Keyboard::KEY_SPACE, 0);
		Keyboard::feed(Keyboard::KEY_LSHIFT, 0);
		s_curX = WIDTH / 2; s_curY = HEIGHT / 2;
		wasMenu = menu;
	}

	if (menu) { sneak = false; feedMenu(app, pressed, dt); return; }

	// Look: squared response, scaled by time, remainder kept between frames
	const float speed = 620 * dt;
	s_lookX += g_play.rx * fabsf(g_play.rx) * speed;
	s_lookY += g_play.ry * fabsf(g_play.ry) * speed * 0.75f;
	const int ix = (int)s_lookX, iy = (int)s_lookY;
	s_lookX -= ix; s_lookY -= iy;
	const int cx = WIDTH / 2, cy = HEIGHT / 2;
	Mouse::feed(0, 0, cx, cy, ix, iy);

	if (pressed  & DOES(ACTION)) Mouse::feed(1, 1, cx, cy);
	if (released & DOES(ACTION)) Mouse::feed(1, 0, cx, cy);
	if (pressed  & DOES(USE)) Mouse::feed(2, 1, cx, cy);
	if (released & DOES(USE)) Mouse::feed(2, 0, cx, cy);

	if (pressed  & DOES(JUMP)) Keyboard::feed(Keyboard::KEY_SPACE, 1);
	if (released & DOES(JUMP)) Keyboard::feed(Keyboard::KEY_SPACE, 0);
	// right stick click: hold to sink while flying, otherwise toggles sneaking
	const bool wasSneaking = sneak;
	if (app->player->abilities.flying) sneak = (now & DOES(SNEAK)) != 0;
	else if (pressed & DOES(SNEAK)) { if (app->player->vehicleId) app->player->stopRiding(); else sneak = !sneak; }
	if (app->player->vehicleId) sneak = false;
	if (sneak != wasSneaking) Keyboard::feed(Keyboard::KEY_LSHIFT, sneak);

	Inventory* inventory = app->player->inventory;
	// a tap drops one, holding on for half a second lets go of the rest
	static float dropWait = -1;
	int drop = 0;
	if (pressed & DOES(DROP)) { drop = 1; dropWait = 0.5f; }
	else if (!(now & DOES(DROP))) dropWait = -1;
	else if (dropWait > 0 && (dropWait -= dt) <= 0) drop = 64;
	ItemInstance* item = drop ? inventory->getSelected() : NULL;
	if (item && !item->isNull() && item->count > 0) {
		ItemInstance* gone = new ItemInstance(*item);
		gone->count = drop < item->count ? drop : item->count;
		if ((item->count -= gone->count) <= 0) inventory->clearSlot(inventory->selected);
		app->player->drop(gone, false);
		app->player->swing();
		if (inventory->getSelected() == NULL || inventory->getSelected()->isNull()) dropWait = -1;
	}
	if (pressed & DOES(CRAFTING)) {
		if (app->isCreativeMode()) app->setScreen(new ConsoleCreativeScreen()); else app->setScreen(new ConsoleCraftingScreen(ConsoleCraftingScreen::HAND));
		return;
	}
	if (pressed & DOES(INVENTORY)) { app->setScreen(new ConsoleInventoryScreen()); return; }
	if (pressed & 1u << 29) { app->setScreen(new ConsolePlayers()); return; }
	const bool flying = app->player->abilities.flying;
	if (pressed & (DOES(CAMERA) | (flying ? 0 : XboxPad::UP << 8))) app->options.thirdPersonView = (app->options.thirdPersonView + 1) % 3;
	if (pressed & DOES(PICK_BLOCK)) pickBlock(app);
	if (pressed & 1u << 30) app->pauseGame(false);

	int slide = 0;
	if (pressed & (DOES(ITEM_RIGHT) | (flying ? 0 : XboxPad::RIGHT << 8))) slide = 1;
	if (pressed & (DOES(ITEM_LEFT) | (flying ? 0 : XboxPad::LEFT << 8)))  slide = -1;
	if (slide) {
		const int n = app->gui.getNumSlots() - 1;
		app->player->inventory->selectSlot((app->player->inventory->selected + slide + n) % n);
	}
}

#ifndef NXDK
#include "main_xbox_test.h"
#endif

static SDL_Window* s_window = NULL;

void xboxSwapBuffers() {
#ifdef NXDK
	xboxGlSwap();
#else
	testBeforeSwap();
	SDL_GL_SwapWindow(s_window);
#endif
}

#ifdef NXDK
/// Appends to the log on the hard disk, with free memory. First 200 lines only.
extern "C" void xboxLog(const char* fmt, ...) {
	static int lines = 0;
	if (++lines > 200) return;
	char text[512];
	va_list args;
	va_start(args, fmt);
	vsnprintf(text, sizeof(text), fmt, args);
	va_end(args);
	MM_STATISTICS mem;
	mem.Length = sizeof(mem);
	MmQueryStatistics(&mem);
	HANDLE f = CreateFileA("E:\\UDATA\\mcpe0061\\log.txt", GENERIC_WRITE, FILE_SHARE_READ, NULL, lines == 1 ? CREATE_ALWAYS : OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (f == INVALID_HANDLE_VALUE) return;
	SetFilePointer(f, 0, NULL, FILE_END);
	char line[600];
	DWORD wrote, n = snprintf(line, sizeof(line), "[%u s, %u KB free] %s\r\n", (unsigned)(GetTickCount() / 1000), (unsigned)(mem.AvailablePages * 4), text);
	WriteFile(f, line, n < sizeof(line) ? n : sizeof(line) - 1, &wrote, NULL);
	CloseHandle(f);
}
#define STAGE(s) xboxLog("%s", s)

/// Last words: what went wrong, where, and the calls that led there, in the log
/// and on screen. Look addresses up in main.map.
extern "C" int xboxCrashed(struct _EXCEPTION_POINTERS* e, const char* thread) {
	const EXCEPTION_RECORD* r = e->ExceptionRecord;
	const CONTEXT* c = e->ContextRecord;
	xboxLog("CRASH in %s: code %08x at %08x, access %x %08x", thread, (unsigned)r->ExceptionCode, (unsigned)r->ExceptionAddress,
		(unsigned)r->ExceptionInformation[0], (unsigned)r->ExceptionInformation[1]);
	xboxLog("eax %08x ebx %08x ecx %08x edx %08x esi %08x edi %08x ebp %08x esp %08x", (unsigned)c->Eax, (unsigned)c->Ebx, (unsigned)c->Ecx, (unsigned)c->Edx, (unsigned)c->Esi, (unsigned)c->Edi, (unsigned)c->Ebp, (unsigned)c->Esp);
	const unsigned* sp = (const unsigned*)c->Esp;
	const unsigned lo = 0x11000, hi = 0x2c0000;
	char line[400]; int n = 0;
	line[0] = 0;
	for (int i = 0; i < 600 && n < 340 && MmIsAddressValid((void*)(sp + i)); ++i)
		if (sp[i] >= lo && sp[i] < hi) n += snprintf(line + n, sizeof(line) - n, "%x ", sp[i]);
	xboxLog("stack: %s", line);
	pb_show_debug_screen();
	debugPrint("\n\n\n   The game crashed (%s).\n   %08x at %08x\n   See E:\\UDATA\\mcpe0061\\log.txt\n", thread, (unsigned)r->ExceptionCode, (unsigned)r->ExceptionAddress);
	for (;;) Sleep(1000);
	return 1;
}
#else
#define STAGE(s)
#endif

static int runGame(void*) {
	if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_TIMER) != 0)
		LOGE("SDL: %s\n", SDL_GetError());

	std::string saves;
#ifdef NXDK
	if (!nxIsDriveMounted('E')) nxMountDrive('E', "\\Device\\Harddisk0\\Partition1\\");
	xbox_mkdir("E:/UDATA");
	xbox_mkdir("E:/UDATA/mcpe0061");
	STAGE("starting");
	if (!xboxGlInit(WIDTH, HEIGHT)) {
		XVideoSetMode(640, 480, 32, REFRESH_DEFAULT);
		STAGE("graphics init failed");
		debugPrint("Graphics init failed\n");
		Sleep(10000);
		XReboot();
	}
	STAGE("graphics ready");
	saves = "E:/UDATA/mcpe0061";
#else
	SDL_InitSubSystem(SDL_INIT_VIDEO);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
	s_window = SDL_CreateWindow("Xbox port - PC test build", 0, 0, WIDTH, HEIGHT, SDL_WINDOW_OPENGL);
	if (!s_window || !SDL_GL_CreateContext(s_window)) { printf("GL: %s\n", SDL_GetError()); return 1; }
	SDL_GL_SetSwapInterval(0);
	saves = getenv("MC_SAVES") ? getenv("MC_SAVES") : "./saves";
#endif

	NinecraftApp* app = new NinecraftApp();
	app->externalStoragePath = saves;
	app->externalCacheStoragePath = saves;

	AppPlatform_xbox platform;
	AppContext context;
	context.platform = &platform;
	context.doRender = true;
	((App*)app)->init(context);
	app->setSize(WIDTH, HEIGHT);
	STAGE("game ready");

	Uint32 last = SDL_GetTicks();
	while (!app->wantToQuit()) {
		const Uint32 now = SDL_GetTicks();
		float dt = (now - last) * 0.001f;
		last = now;
		if (dt > 0.1f) dt = 0.1f;
		readController();
#ifndef NXDK
		testBeforeInput(app);
#endif
		feedInput(app, dt);
		app->update();
	}
	delete app;
#ifdef NXDK
	XReboot();
#endif
	return 0;
}

#ifdef NXDK
static DWORD WINAPI gameThread(LPVOID) {
	__try { return runGame(NULL); }
	__except (xboxCrashed(GetExceptionInformation(), "game")) {}
	return 0;
}

int main() {
	// The xbe's own thread only has a 64 KB stack; world generation and the
	// block renderer want more than that.
	HANDLE h = CreateThread(NULL, 512 * 1024, gameThread, NULL, 0, NULL);
	WaitForSingleObject(h, INFINITE);
	return 0;
}
#else
int main(int, char**) { return runGame(NULL); }
#endif
