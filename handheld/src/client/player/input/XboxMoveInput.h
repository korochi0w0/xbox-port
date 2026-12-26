#ifndef NET_MINECRAFT_CLIENT_PLAYER_INPUT_XboxMoveInput_H__
#define NET_MINECRAFT_CLIENT_PLAYER_INPUT_XboxMoveInput_H__

#include "KeyboardInput.h"
#include "../../../platform/xbox/xbox_pad.h"

/** Buttons through KeyboardInput, movement from the analog left stick. */
class XboxMoveInput: public KeyboardInput
{
public:
	XboxMoveInput(Options* options) : KeyboardInput(options), pushTimer(0), wasPushed(false) {}

	void tick(Player* player) {
		KeyboardInput::tick(player);
		const float slow = sneaking ? 0.3f : 1.0f;
		if (g_play.lx != 0) xa = -g_play.lx * slow;
		if (g_play.ly != 0) ya = -g_play.ly * slow;

		// sprint: push forward twice, or click the left stick
		const bool pushed = g_play.ly < -0.8f;
		if (pushTimer > 0) --pushTimer;
		bool start = g_play.does(PadAction::SPRINT);
		if (pushed && !wasPushed) { if (pushTimer > 0) start = true; else if (player->onGround || player->abilities.flying) pushTimer = 7; }
		wasPushed = pushed;
		const bool able = pushed && !sneaking && !player->isUsingItem() && !player->horizontalCollision
			&& (player->foodData.getFoodLevel() > 6 || player->abilities.mayfly);
		player->sprinting = able && (player->sprinting || start);

		wantUp = jumping;
		wantDown = sneaking;
		if (player->abilities.flying) {
			if (g_play.does(PadAction::FLY_LEFT)) xa = slow;
			if (g_play.does(PadAction::FLY_RIGHT)) xa = -slow;
			wantUp = wantUp || g_play.does(PadAction::FLY_UP);
			wantDown = wantDown || g_play.does(PadAction::FLY_DOWN);
		}
	}
private:
	int pushTimer;
	bool wasPushed;
};

#endif
