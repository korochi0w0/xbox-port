#include "SimpleFoodData.h"
#include "FoodConstants.h"
#include "../item/FoodItem.h"
#include "../entity/player/Player.h"
#include "../Difficulty.h"
#include "../../nbt/CompoundTag.h"

SimpleFoodData::SimpleFoodData() { reset(); }

void SimpleFoodData::reset() {
	foodLevel = FoodConstants::MAX_FOOD;
	saturation = 5;
	exhaustion = 0;
	healing = 0;
	timer = 0;
}

void SimpleFoodData::eat( int food, float saturationModifier ) {
	foodLevel = Mth::Min(foodLevel + food, FoodConstants::MAX_FOOD);
	saturation = Mth::Min(saturation + food * saturationModifier * 2, (float)foodLevel);
}

void SimpleFoodData::eat( FoodItem* item ) { eat(item->getNutrition(), item->getSaturationModifier()); }

void SimpleFoodData::addExhaustion( float amount ) { exhaustion = Mth::Min(exhaustion + amount, 40.0f); }

bool SimpleFoodData::needsFood() const { return foodLevel < FoodConstants::MAX_FOOD; }

void SimpleFoodData::tick( Player* player ) {
	const int difficulty = player->level->difficulty;
	if (!player->isAlive() || player->abilities.invulnerable) return;

	if (exhaustion > 4) {
		exhaustion -= 4;
		if (saturation > 0) saturation = Mth::Max(saturation - 1, 0.0f);
		else if (difficulty != Difficulty::PEACEFUL) foodLevel = Mth::Max(foodLevel - 1, 0);
	}
	if (difficulty == Difficulty::PEACEFUL && foodLevel < FoodConstants::MAX_FOOD && player->tickCount % 10 == 0) ++foodLevel;

	const bool heals = player->level->rule(GameRule::NATURAL_REGENERATION);
	if (heals && saturation > 0 && foodLevel >= FoodConstants::MAX_FOOD && player->isHurt()) {
		// full: heals twice a second, burning saturation. Health here is whole
		// points, so parts of one are saved up
		if (++timer < 10) return;
		timer = 0;
		const float used = Mth::Min(saturation, 6.0f);
		healing += used / 6;
		if (healing >= 1) { player->heal(1); healing -= 1; }
		addExhaustion(used);
	} else if (heals && foodLevel >= FoodConstants::HEAL_LEVEL && player->isHurt()) {
		if (++timer < FoodConstants::HEALTH_TICK_COUNT) return;
		timer = 0;
		player->heal(1);
		addExhaustion(6);
	} else if (foodLevel <= 0) {
		if (++timer < FoodConstants::HEALTH_TICK_COUNT) return;
		timer = 0;
		if (player->health > 10 || difficulty == Difficulty::HARD || (difficulty == Difficulty::NORMAL && player->health > 1)) {
			player->bypassArmor = true;
			player->hurt(NULL, 1);
			player->bypassArmor = false;
		}
	} else timer = 0;
}

void SimpleFoodData::load( CompoundTag* tag ) {
	reset(); // worlds from before hunger start out fed
	if (!tag->contains("foodLevel")) return;
	foodLevel = tag->getInt("foodLevel");
	saturation = tag->getFloat("foodSaturationLevel");
	exhaustion = tag->getFloat("foodExhaustionLevel");
	timer = tag->getInt("foodTickTimer");
}

void SimpleFoodData::save( CompoundTag* tag ) const {
	tag->putInt("foodLevel", foodLevel);
	tag->putFloat("foodSaturationLevel", saturation);
	tag->putFloat("foodExhaustionLevel", exhaustion);
	tag->putInt("foodTickTimer", timer);
}
