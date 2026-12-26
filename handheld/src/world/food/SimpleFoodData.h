#ifndef NET_MINECRAFT_WORLD_FOOD__SimpleFoodData_H__
#define NET_MINECRAFT_WORLD_FOOD__SimpleFoodData_H__

//package net.minecraft.world.food;

class FoodItem;
class Player;
class CompoundTag;

/** Hunger: food points, the hidden saturation behind them, and what uses them up. */
class SimpleFoodData
{
public:
	SimpleFoodData();

	void reset();
	void eat(int food, float saturationModifier);
	void eat(FoodItem* item);
	void tick(Player* player);

	void addExhaustion(float amount);
	bool needsFood() const;
	int getFoodLevel() const { return foodLevel; }
	float getSaturation() const { return saturation; }
	void setFoodLevel(int level) { foodLevel = level; }

	void load(CompoundTag* tag);
	void save(CompoundTag* tag) const;
private:
	int foodLevel;
	float saturation, exhaustion, healing;
	int timer;
};

#endif /*NET_MINECRAFT_WORLD_FOOD__SimpleFoodData_H__*/
