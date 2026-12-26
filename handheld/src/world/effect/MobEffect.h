#ifndef NET_MINECRAFT_WORLD_EFFECT__MobEffect_H__
#define NET_MINECRAFT_WORLD_EFFECT__MobEffect_H__
class Mob;
class ItemInstance;

/** Java's status effects, by their numbers there. A Mob keeps the ones it has in its own list. */
struct MobEffect {
	enum { SPEED = 1, SLOWNESS, HASTE, FATIGUE, STRENGTH, HEAL, HARM, JUMP, NAUSEA, REGENERATION, RESISTANCE, FIRE_RESISTANCE, WATER_BREATHING,
		INVISIBLE, BLINDNESS, NIGHT_VISION, HUNGER, WEAKNESS, POISON, WITHER, HEALTH_BOOST, ABSORPTION, SATURATION, GLOWING, LEVITATION, LUCK, UNLUCK, COUNT };
	unsigned char id, level; // level counts from 1
	int ticks;

	struct Kind { const char* name; int color, icon; bool bad; };
	static const Kind& kind(int id);
};

/** The potions of 1.12.2, numbered in its own order; that number is the item's data value. */
struct Potion {
	const char* name;      // what follows "Potion of"
	struct { unsigned char id, level; int ticks; } fx[2];
	static const Potion LIST[];
	static const int COUNT;
	static const Potion& get(int n);
	static int color(int n);
	/// What a bottle turns into with this ingredient; -1 when nothing happens
	static int brew(int potion, int ingredient, int data);
	static bool isIngredient(int item);
	/// Gives the effects; scale: how much of it reached them (splash potions)
	static void apply(int n, Mob* to, Mob* from, float scale, float lasting = 1);
	enum { WATER = 0, MUNDANE, THICK, AWKWARD };
};
#endif
