#ifndef XBOX_PAD_H__
#define XBOX_PAD_H__
/** What a button can be told to do. Options::padKeys holds the button (its bit's number) for each, or -1. */
namespace PadAction {
	enum { USE, ACTION, JUMP, DROP, INVENTORY, CRAFTING, ITEM_LEFT, ITEM_RIGHT, SNEAK, SPRINT, PICK_BLOCK, CAMERA, FLY_LEFT, FLY_RIGHT, FLY_UP, FLY_DOWN, COUNT };
}
/** Controller state for this frame. Bits 0-14 follow SDL_GameControllerButton. */
struct XboxPad {
	enum {
		A = 1<<0, B = 1<<1, X = 1<<2, Y = 1<<3, BACK = 1<<4, START = 1<<6,
		LSTICK = 1<<7, RSTICK = 1<<8, BTN_WHITE = 1<<9, BTN_BLACK = 1<<10,
		UP = 1<<11, DOWN = 1<<12, LEFT = 1<<13, RIGHT = 1<<14,
		LT = 1<<24, RT = 1<<25
	};
	XboxPad() : lx(0), ly(0), rx(0), ry(0), now(0) {}
	float lx, ly, rx, ry;
	unsigned now;
	bool does(int action) const { return (now >> action & 1) != 0; }
};
extern XboxPad g_pad;  // the controller as it is
extern XboxPad g_play; // the same in terms of PadAction: what the game acts on
#endif
