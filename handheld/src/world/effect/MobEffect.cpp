#include "MobEffect.h"
#include "../entity/Mob.h"
#include "../../util/Mth.h"

typedef MobEffect E;

const MobEffect::Kind& MobEffect::kind(int id) {
	static const Kind K[COUNT] = {
		{ "", 0, 0, false }, { "Speed", 0x7CAFC6, 0, false }, { "Slowness", 0x5A6C81, 1, true }, { "Haste", 0xD9C043, 2, false }, { "Mining Fatigue", 0x4A4217, 3, true },
		{ "Strength", 0x932423, 4, false }, { "Instant Health", 0xF82423, 0, false }, { "Instant Damage", 0x430A09, 0, true }, { "Jump Boost", 0x22FF4C, 10, false },
		{ "Nausea", 0x551D4A, 11, true }, { "Regeneration", 0xCD5CAB, 7, false }, { "Resistance", 0x99453A, 14, false }, { "Fire Resistance", 0xE49A3A, 15, false },
		{ "Water Breathing", 0x2E5299, 16, false }, { "Invisibility", 0x7F8392, 8, false }, { "Blindness", 0x1F1F23, 13, true }, { "Night Vision", 0x1F1FA1, 12, false },
		{ "Hunger", 0x587653, 9, true }, { "Weakness", 0x484D48, 5, true }, { "Poison", 0x4E9331, 6, true }, { "Wither", 0x352A27, 17, true },
		{ "Health Boost", 0xF87D23, 18, false }, { "Absorption", 0x2552A5, 18, false }, { "Saturation", 0xF82423, 0, false }, { "Glowing", 0x94A061, 20, false },
		{ "Levitation", 0xCEFFFF, 19, true }, { "Luck", 0x339900, 21, false }, { "Bad Luck", 0xC0A44D, 22, true } };
	return K[id > 0 && id < COUNT ? id : 0];
}

const Potion Potion::LIST[] = {
	{ "Water Bottle" }, { "Mundane Potion" }, { "Thick Potion" }, { "Awkward Potion" },
	{ "Night Vision", {{ E::NIGHT_VISION, 1, 3600 }} }, { "Night Vision", {{ E::NIGHT_VISION, 1, 9600 }} },
	{ "Invisibility", {{ E::INVISIBLE, 1, 3600 }} }, { "Invisibility", {{ E::INVISIBLE, 1, 9600 }} },
	{ "Leaping", {{ E::JUMP, 1, 3600 }} }, { "Leaping", {{ E::JUMP, 1, 9600 }} }, { "Leaping", {{ E::JUMP, 2, 1800 }} },
	{ "Fire Resistance", {{ E::FIRE_RESISTANCE, 1, 3600 }} }, { "Fire Resistance", {{ E::FIRE_RESISTANCE, 1, 9600 }} },
	{ "Swiftness", {{ E::SPEED, 1, 3600 }} }, { "Swiftness", {{ E::SPEED, 1, 9600 }} }, { "Swiftness", {{ E::SPEED, 2, 1800 }} },
	{ "Slowness", {{ E::SLOWNESS, 1, 1800 }} }, { "Slowness", {{ E::SLOWNESS, 1, 4800 }} },
	{ "Water Breathing", {{ E::WATER_BREATHING, 1, 3600 }} }, { "Water Breathing", {{ E::WATER_BREATHING, 1, 9600 }} },
	{ "Healing", {{ E::HEAL, 1, 1 }} }, { "Healing", {{ E::HEAL, 2, 1 }} },
	{ "Harming", {{ E::HARM, 1, 1 }} }, { "Harming", {{ E::HARM, 2, 1 }} },
	{ "Poison", {{ E::POISON, 1, 900 }} }, { "Poison", {{ E::POISON, 1, 1800 }} }, { "Poison", {{ E::POISON, 2, 432 }} },
	{ "Regeneration", {{ E::REGENERATION, 1, 900 }} }, { "Regeneration", {{ E::REGENERATION, 1, 1800 }} }, { "Regeneration", {{ E::REGENERATION, 2, 450 }} },
	{ "Strength", {{ E::STRENGTH, 1, 3600 }} }, { "Strength", {{ E::STRENGTH, 1, 9600 }} }, { "Strength", {{ E::STRENGTH, 2, 1800 }} },
	{ "Weakness", {{ E::WEAKNESS, 1, 1800 }} }, { "Weakness", {{ E::WEAKNESS, 1, 4800 }} },
	{ "Luck", {{ E::LUCK, 1, 6000 }} } };
const int Potion::COUNT = sizeof(LIST) / sizeof(LIST[0]);

const Potion& Potion::get(int n) { return LIST[n >= 0 && n < COUNT ? n : 0]; }

int Potion::color(int n) {
	const Potion& p = get(n);
	return p.fx[0].id ? E::kind(p.fx[0].id).color : 0x385DC6;
}

enum { REDSTONE = 331, GLOWSTONE = 348, WART = 372, FERMENTED = 376 };

static int find(int effect, int level, bool lasting) {
	int best = -1;
	for (int i = 4; i < Potion::COUNT; ++i) {
		const Potion& p = Potion::LIST[i];
		if (p.fx[0].id != effect || p.fx[0].level != level) continue;
		if (best < 0 || (lasting && p.fx[0].ticks > Potion::LIST[best].fx[0].ticks)) best = i;
	}
	return best;
}

bool Potion::isIngredient(int item) {
	static const int A[] = { REDSTONE, GLOWSTONE, WART, FERMENTED, 289, 437, 396, 414, 378, 353, 382, 375, 370, 377, 349 };
	for (unsigned i = 0; i < sizeof(A) / sizeof(A[0]); ++i) if (A[i] == item) return true;
	return false;
}

int Potion::brew(int potion, int item, int data) {
	// golden carrot, rabbit's foot, magma cream, sugar, glistering melon, spider eye, ghast tear, blaze powder, pufferfish
	static const int BASE[][2] = { { 396, E::NIGHT_VISION }, { 414, E::JUMP }, { 378, E::FIRE_RESISTANCE }, { 353, E::SPEED }, { 382, E::HEAL },
		{ 375, E::POISON }, { 370, E::REGENERATION }, { 377, E::STRENGTH }, { 349, E::WATER_BREATHING } };
	if (item == 349 && data != 3) return -1;
	if (potion == WATER) {
		if (item == WART) return AWKWARD;
		if (item == GLOWSTONE) return THICK;
		if (item == FERMENTED) return find(E::WEAKNESS, 1, false);
		if (item == REDSTONE) return MUNDANE;
		for (unsigned i = 0; i < 8; ++i) if (BASE[i][0] == item && item != 396) return MUNDANE;
		return -1;
	}
	if (potion == AWKWARD) {
		for (unsigned i = 0; i < sizeof(BASE) / sizeof(BASE[0]); ++i) if (BASE[i][0] == item) return find(BASE[i][1], 1, false);
		return -1;
	}
	const Potion& p = get(potion);
	const int id = p.fx[0].id, level = p.fx[0].level;
	if (!id) return -1;
	if (item == REDSTONE) { const int n = level == 1 ? find(id, 1, true) : -1; return n == potion ? -1 : n; }
	if (item == GLOWSTONE) { const int n = level == 1 && potion == find(id, 1, false) ? find(id, 2, false) : -1; return n; }
	if (item == FERMENTED) {
		const bool lasting = level == 1 && potion == find(id, 1, true) && potion != find(id, 1, false);
		switch (id) {
			case E::NIGHT_VISION: return find(E::INVISIBLE, 1, lasting);
			case E::JUMP: case E::SPEED: return level == 1 ? find(E::SLOWNESS, 1, lasting) : -1;
			case E::HEAL: return find(E::HARM, level, false);
			case E::POISON: return find(E::HARM, level, false);
		}
	}
	return -1;
}

void Potion::apply(int n, Mob* to, Mob* from, float scale, float lasting) {
	const Potion& p = get(n);
	for (int i = 0; i < 2 && p.fx[i].id; ++i) {
		const int id = p.fx[i].id, level = p.fx[i].level;
		const bool undead = to->isUndead();
		if (id == E::HEAL || id == E::HARM) {
			const int amount = (int)(scale * (id == E::HEAL ? 4 << (level - 1) : 6 << (level - 1)) + 0.5f);
			if ((id == E::HEAL) != undead) to->heal(id == E::HEAL ? amount : amount * 2 / 3);
			else { to->bypassArmor = true; to->hurt(from, amount); to->bypassArmor = false; }
		} else {
			const int t = (int)(p.fx[i].ticks * scale * lasting + 0.5f);
			if (t > 20) to->addEffect(id, t, level);
		}
	}
}
