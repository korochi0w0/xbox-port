#include "Commands.h"
#include "levelgen/BigStructures.h"
#include "Level.h"
#include "storage/LevelStorage.h"
#include "tile/Tile.h"
#include "../effect/MobEffect.h"
#include "../entity/MobFactory.h"
#include "../entity/JavaMobs.h"
#include "../entity/item/ItemEntity.h"
#include "../entity/player/Player.h"
#include "../entity/player/Inventory.h"
#include "../item/Item.h"
#include "../item/JavaItems.h"
#include "../../util/Mth.h"
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <vector>

typedef std::vector<std::string> Words;

static std::string plain(const std::string& s) { // "Oak Wood Planks", "minecraft:oak_wood" -> oakwoodplanks
	std::string out;
	const size_t c = s.find(':');
	for (size_t i = c == std::string::npos ? 0 : c + 1; i < s.size(); ++i) if (isalnum((unsigned char)s[i])) out += (char)tolower(s[i]);
	return out;
}

static bool number(const std::string& s, int& n) { char* end; n = strtol(s.c_str(), &end, 10); return !s.empty() && *end == 0; }

/// The console's C library has no atof
static float decimal(const char* s) {
	const bool minus = *s == '-'; if (minus || *s == '+') ++s;
	float v = 0, unit = 1;
	for (; *s >= '0' && *s <= '9'; ++s) v = v * 10 + (*s - '0');
	if (*s == '.') for (++s; *s >= '0' && *s <= '9'; ++s) v += (*s - '0') * (unit *= 0.1f);
	return minus ? -v : v;
}

/// "~", "~3" and "12"
static float place(const std::string& s, float here) {
	if (s.empty()) return here;
	if (s[0] == '~') return here + (s.size() > 1 ? decimal(s.c_str() + 1) : 0);
	return decimal(s.c_str());
}

/// An item or block by number or by the name it has in the inventory
static int thing(const std::string& s, int& aux) {
	int n;
	if (number(s, n)) return n > 0 && n < Item::MAX_ITEMS && Item::items[n] ? n : 0;
	const std::string want = plain(s);
	static const struct { const char* name; short id, aux; } SHORT[] = { { "stone", 1, 0 }, { "grass", 2, 0 }, { "dirt", 3, 0 }, { "planks", 5, 0 }, { "water", 9, 0 }, { "lava", 11, 0 }, { "log", 17, 0 }, { "glass", 20, 0 }, { "wool", 35, 0 }, { "tnt", 46, 0 }, { "torch", 50, 0 }, { "fire", 51, 0 }, { "redstoneblock", 152, 0 } };
	for (unsigned i = 0; i < sizeof(SHORT) / sizeof(SHORT[0]); ++i) if (want == SHORT[i].name) { aux = SHORT[i].aux; return SHORT[i].id; }
	for (int id = 1; id < Item::MAX_ITEMS; ++id) {
		if (!Item::items[id]) continue;
		const int most = Item::items[id]->isStackedByData() ? 16 : 1;
		for (int d = 0; d < most; ++d) if (plain(ItemInstance(id, 1, d).getName()) == want) { aux = d; return id; }
	}
	return 0;
}

static int creature(const std::string& s) {
	int n;
	if (number(s, n)) return n;
	const std::string want = plain(s);
	static const struct { const char* name; int id; } OLD[] = { { "chicken", 10 }, { "cow", 11 }, { "pig", 12 }, { "sheep", 13 }, { "zombie", 32 }, { "creeper", 33 }, { "skeleton", 34 }, { "spider", 35 }, { "zombiepigman", 36 }, { "ghast", 37 }, { "blaze", 38 }, { "magmacube", 39 }, { "enderman", 40 } };
	for (unsigned i = 0; i < sizeof(OLD) / sizeof(OLD[0]); ++i) if (want == OLD[i].name) return OLD[i].id;
	for (int i = 0; i < MobKind::count(); ++i) if (plain(MobKind::LIST[i].name) == want) return MobKind::LIST[i].id;
	return 0;
}

static const char* const EFFECTS[] = { "speed", "slowness", "haste", "miningfatigue", "strength", "instanthealth", "instantdamage", "jumpboost", "nausea", "regeneration", "resistance", "fireresistance", "waterbreathing",
	"invisibility", "blindness", "nightvision", "hunger", "weakness", "poison", "wither", "healthboost", "absorption", "saturation", "glowing", "levitation", "luck", "unluck" };

int Commands::run(Level* level, float x, float y, float z, const std::string& line, std::string& said) {
	Words w; std::string word;
	for (size_t i = 0; i <= line.size(); ++i) { if (i < line.size() && line[i] != ' ') word += line[i]; else if (!word.empty()) { w.push_back(word); word = ""; } }
	if (w.empty()) return 0;
	std::string cmd = plain(w[0]);
	// "@p" and the like: there is one player here
	for (size_t i = 1; i < w.size();) if (w[i][0] == '@') { if (cmd == "kill" && w[i] != "@p" && w[i] != "@s") { ++i; continue; } w.erase(w.begin() + i); } else ++i;
	const size_t n = w.size();
	#define ARG(i) (n > (size_t)(i) ? w[i] : std::string())
	Player* p = level->players.empty() ? NULL : level->players[0];
	int a = 0, b = 0;
	if (cmd == "say" || cmd == "tellraw" || cmd == "title") { const size_t at = line.find(' '); if (p && at != std::string::npos) p->displayClientMessage(line.substr(at + 1)); return p != NULL; }
	if (cmd == "time") {
		if (ARG(1) == "add" && number(ARG(2), a)) level->getLevelData()->setDayTime(level->getLevelData()->getDayTime() + a);
		else {
			const std::string t = ARG(2);
			if (t == "day") a = 1000; else if (t == "noon") a = 6000; else if (t == "night") a = 13000; else if (t == "midnight") a = 18000; else if (!number(t, a)) { said = "time set day, night or a number"; return 0; }
			const long now = level->getLevelData()->getDayTime(); level->getLevelData()->setDayTime(now - now % Level::TICKS_PER_DAY + a * 4 / 5); // a day here has 19200 ticks
		}
		said = "Time changed"; return 1;
	}
	if (cmd == "gamerule") {
		static const struct { const char* name; int rule; } RULES[] = { { "doFireTick", GameRule::FIRE_SPREADS }, { "tntexplodes", GameRule::TNT_EXPLODES }, { "doDaylightCycle", GameRule::DAYLIGHT_CYCLE }, { "doWeatherCycle", GameRule::WEATHER_CYCLE }, { "doMobSpawning", GameRule::MOB_SPAWNING },
			{ "mobGriefing", GameRule::MOB_GRIEFING }, { "doMobLoot", GameRule::MOB_LOOT }, { "doTileDrops", GameRule::TILE_DROPS }, { "naturalRegeneration", GameRule::NATURAL_REGENERATION }, { "keepInventory", GameRule::KEEP_INVENTORY } };
		for (unsigned i = 0; i < sizeof(RULES) / sizeof(RULES[0]); ++i) {
			if (ARG(1) != RULES[i].name) continue;
			if (ARG(2) == "true" || ARG(2) == "false") level->getLevelData()->setRule(RULES[i].rule, ARG(2) == "true");
			said = ARG(1) + (level->rule(RULES[i].rule) ? " = true" : " = false");
			return 1;
		}
		said = "No such game rule: " + ARG(1);
		return 0;
	}
	if (cmd == "weather") {
		WeatherData& d = level->getLevelData()->weather;
		const std::string t = ARG(1);
		if (t != "clear" && t != "rain" && t != "thunder") { said = "weather clear, rain or thunder"; return 0; }
		d.raining = t != "clear"; d.thundering = t == "thunder"; d.rainTime = d.thunderTime = 12000;
		said = "Weather changed"; return 1;
	}
	if (cmd == "difficulty") {
		const std::string t = plain(ARG(1));
		static const char* const N[] = { "peaceful", "easy", "normal", "hard" };
		if (!number(t, a)) { a = -1; for (int i = 0; i < 4; ++i) if (t == N[i] || (t.size() == 1 && t[0] == N[i][0])) a = i; }
		if (a < 0 || a > 3) return 0;
		level->difficulty = a; if (p) p->setDifficulty(a);
		said = std::string("Difficulty: ") + N[a]; return 1;
	}
	if (cmd == "setblock" || cmd == "fill" || cmd == "testforblock") {
		const bool fill = cmd == "fill";
		if (n < (fill ? 8u : 5u)) { said = "Not enough numbers"; return 0; }
		int x0 = Mth::floor(place(w[1], x)), y0 = Mth::floor(place(w[2], y)), z0 = Mth::floor(place(w[3], z)), x1 = x0, y1 = y0, z1 = z0, k = 4;
		if (fill) { x1 = Mth::floor(place(w[4], x)); y1 = Mth::floor(place(w[5], y)); z1 = Mth::floor(place(w[6], z)); k = 7; }
		if (x0 > x1) std::swap(x0, x1); if (y0 > y1) std::swap(y0, y1); if (z0 > z1) std::swap(z0, z1);
		int aux = 0, id = plain(w[k]) == "air" ? 0 : thing(w[k], aux);
		if (id >= 256 || (!id && plain(w[k]) != "air")) { said = "No such block: " + w[k]; return 0; }
		number(ARG(k + 1), aux);
		if (cmd == "testforblock") return level->getTile(x0, y0, z0) == id;
		if ((x1 - x0 + 1) * (y1 - y0 + 1) * (z1 - z0 + 1) > 32768) { said = "Too many blocks"; return 0; }
		int done = 0;
		for (int j = Mth::Max(y0, 0); j <= Mth::Min(y1, 127); ++j) for (int i = x0; i <= x1; ++i) for (int m = z0; m <= z1; ++m) done += level->setTileAndData(i, j, m, id, aux);
		return done;
	}
	if (cmd == "summon") {
		const int id = creature(ARG(1));
		const float px = place(ARG(2), x), py = place(ARG(3), y), pz = place(ARG(4), z);
		if (plain(ARG(1)) == "lightningbolt") { level->weather.strike(level, px, py, pz); return 1; }
		if (!id || !JavaItems::hatch(level, id, px, py, pz)) { said = "No such creature: " + ARG(1); return 0; }
		return 1;
	}
	if (cmd == "kill" && n > 1) { // every creature near by, or all of one kind: @e[type=cow]
		int kind = 0, done = 0;
		const size_t t = w[1].find("type=");
		if (t != std::string::npos) { std::string s = w[1].substr(t + 5); const size_t e = s.find_first_of(",]"); if (e != std::string::npos) s = s.substr(0, e); kind = plain(s) == "item" ? -1 : creature(s); }
		const EntityList& all = level->getAllEntities();
		for (size_t i = 0; i < all.size(); ++i) {
			Entity* e = all[i];
			if (e->isPlayer() || (kind > 0 && e->getEntityTypeId() != kind) || (kind < 0 && !e->isItemEntity()) || (!kind && !e->isMob())) continue;
			if (e->isMob()) e->hurt(NULL, 1000); else e->remove();
			++done;
		}
		return done;
	}
	if (!p) return 0;
	if (cmd == "kill") { p->hurt(NULL, 1000); return 1; }
	if (cmd == "tp" || cmd == "teleport") { if (n < 4) return 0; p->stopRiding(); p->moveTo(place(w[1], x), place(w[2], y) + p->heightOffset + 0.1f, place(w[3], z), p->yRot, p->xRot); return 1; }
	if (cmd == "gamemode") { const std::string t = plain(ARG(1)); if (t != "0" && t != "1" && t != "s" && t != "c" && t != "survival" && t != "creative") return 0; p->setCreative(t[0] == '1' || t[0] == 'c'); return 1; }
	if (cmd == "xp") { std::string t = ARG(1); const bool levels = !t.empty() && (t[t.size() - 1] == 'L' || t[t.size() - 1] == 'l'); a = atoi(t.c_str()); if (levels) p->giveLevels(a); else p->giveExperience(a); return a != 0; }
	if (cmd == "give") {
		int aux = 0; const int id = thing(ARG(1), aux);
		if (!id) { said = "No such item: " + ARG(1); return 0; }
		int count = 1; number(ARG(2), count); number(ARG(3), aux);
		count = Mth::clamp(count, 1, 640);
		while (count > 0) { ItemInstance it(id, 1, aux); it.count = Mth::Min(count, it.getMaxStackSize()); count -= it.count; ItemInstance copy(it); if (!p->inventory->add(&copy) && copy.count > 0) p->drop(new ItemInstance(copy), false); }
		said = "Given: " + ItemInstance(id, 1, aux).getName(); return 1;
	}
	if (cmd == "clear") { for (int i = Inventory::MAX_SELECTION_SIZE; i < p->inventory->getContainerSize(); ++i) p->inventory->clearSlot(i); return 1; }
	if (cmd == "effect") {
		if (ARG(1) == "clear") { p->effectList.clear(); return 1; }
		a = 0;
		if (!number(ARG(1), a)) for (int i = 0; i < 27; ++i) if (plain(ARG(1)) == EFFECTS[i]) a = i + 1;
		if (a < 1 || a >= MobEffect::COUNT) { said = "No such effect: " + ARG(1); return 0; }
		int sec = 30; b = 0; number(ARG(2), sec); number(ARG(3), b);
		p->addEffect(a, sec * 20, b + 1); return 1;
	}
	if (cmd == "locate") {
		const std::string what = plain(ARG(1)); int lx, lz; char s[64];
		const int kind = what == "monument" ? 0 : what == "mansion" ? 1 : what == "fortress" ? 2 : what == "endcity" ? 3 : -1;
		const bool here = level->dimension->id == (kind == 2 ? Dimension::NETHER : kind == 3 ? Dimension::END : Dimension::NORMAL) || (kind < 2 && level->dimension->mayRespawn());
		float best = 1e9f; int bx = 0, bz = 0;
		for (int i = 0; here && kind >= 0 && LEVEL_WIDTH > 256 && (kind == 2 ? BigStructures::findFortress(level, i, lx, lz) : kind == 3 ? i < 4 && (lx = BigStructures::isles(level->getSeed())[i].x, lz = BigStructures::isles(level->getSeed())[i].z, true) : BigStructures::find(level, kind, i, lx, lz)); ++i) { const float d = (lx - x) * (lx - x) + (lz - z) * (lz - z); if (d < best) { best = d; bx = lx; bz = lz; } }
		if (best == 1e9f) { said = "Unable to locate any " + ARG(1) + " feature"; return 0; }
		sprintf(s, "Located %s at %d ~ %d", ARG(1).c_str(), bx, bz); said = s;
		return 1;
	}
	if (cmd == "playsound") { level->playSound(p, ARG(1), 1, 1); return 1; }
	if (cmd == "spawnpoint") { p->setRespawnPosition(Pos(Mth::floor(place(ARG(1), x)), Mth::floor(place(ARG(2), y)), Mth::floor(place(ARG(3), z)))); return 1; }
	said = "Unknown command: " + w[0];
	return 0;
	#undef ARG
}

static std::string structureFile(Level* level, const std::string& name) {
	std::string s;
	for (size_t i = 0; i < name.size(); ++i) if (isalnum((unsigned char)name[i])) s += (char)tolower(name[i]);
	return level->getLevelStorage()->folder() + "/structure_" + (s.empty() ? "a" : s) + ".dat";
}

bool Commands::saveStructure(Level* level, const std::string& name, int x, int y, int z, int w, int h, int d) {
	if (!level->getLevelStorage()) return false;
	FILE* f = fopen(structureFile(level, name).c_str(), "wb");
	if (!f) return false;
	const unsigned char head[8] = { 'S', 'T', 'R', '1', (unsigned char)w, (unsigned char)h, (unsigned char)d, 0 };
	fwrite(head, 1, 8, f);
	for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) for (int k = 0; k < d; ++k) {
		const unsigned char v[2] = { (unsigned char)level->getTile(x + i, y + j, z + k), (unsigned char)level->getData(x + i, y + j, z + k) };
		fwrite(v, 1, 2, f);
	}
	fclose(f);
	return true;
}

bool Commands::loadStructure(Level* level, const std::string& name, int x, int y, int z) {
	if (!level->getLevelStorage()) return false;
	FILE* f = fopen(structureFile(level, name).c_str(), "rb");
	if (!f) return false;
	unsigned char h[8], v[2];
	bool ok = fread(h, 1, 8, f) == 8 && h[0] == 'S' && h[3] == '1';
	const bool quiet = level->noNeighborUpdate;
	level->noNeighborUpdate = true;
	for (int j = 0; j < h[5] && ok; ++j) for (int i = 0; i < h[4] && ok; ++i) for (int k = 0; k < h[6] && ok; ++k) {
		ok = fread(v, 1, 2, f) == 2;
		if (ok && y + j < 128 && v[0] != 217 && (!v[0] || Tile::tiles[v[0]])) level->setTileAndData(x + i, y + j, z + k, v[0], v[1]); // 217: a structure void leaves what is there
	}
	level->noNeighborUpdate = quiet;
	fclose(f);
	return ok;
}
