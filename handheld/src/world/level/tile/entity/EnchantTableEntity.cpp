#include "EnchantTableEntity.h"
#include "../../Level.h"
#include "../../../entity/player/Player.h"
#include "../../../../util/Mth.h"

EnchantTableEntity::EnchantTableEntity(): TileEntity(TileEntityType::EnchantTable), time(0), open(0), oOpen(0), rot(0), oRot(0) { rendererId = TR_ENCHANT_RENDERER; }

void EnchantTableEntity::tick() {
	oOpen = open;
	oRot = rot;
	float aim = rot + 0.02f;
	open -= 0.1f;
	if (level && !level->players.empty()) {
		const Player* p = level->players[0];
		const float dx = p->x - (x + 0.5f), dy = p->y - (y + 0.5f), dz = p->z - (z + 0.5f);
		if (dx * dx + dy * dy + dz * dz < 9) { aim = Mth::atan2(dz, dx); open += 0.2f; }
	}
	open = Mth::clamp(open, 0.0f, 1.0f);
	float d = aim - rot;
	while (d >= Mth::PI) d -= Mth::PI * 2;
	while (d < -Mth::PI) d += Mth::PI * 2;
	rot += d * 0.4f;
	time += 1;
}
