#ifndef NET_MINECRAFT_WORLD_LEVEL__LevelSettings_H__
#define NET_MINECRAFT_WORLD_LEVEL__LevelSettings_H__

//package net.minecraft.world.level;

namespace GameType {
	const int Undefined = -1;
	const int Survival = 0;
	const int Creative = 1;

	const int Default = Creative;
}

/** What More Options and Host Options switch: one bit each, kept in level.dat. */
namespace GameRule {
	enum {
		FIRE_SPREADS, TNT_EXPLODES, DAYLIGHT_CYCLE, WEATHER_CYCLE, MOB_SPAWNING, MOB_GRIEFING, MOB_LOOT, TILE_DROPS, NATURAL_REGENERATION, KEEP_INVENTORY,
		STRUCTURES, BONUS_CHEST, SUPERFLAT, BIOME_SCALE /* two bits */, HOST_PRIVILEGES = 15
	};
	const int DEFAULTS = 0x1ff | 1 << STRUCTURES;
}

class LevelSettings
{
public:
    LevelSettings(long seed, int gameType, int rules = GameRule::DEFAULTS)
    :   seed(seed),
        gameType(gameType),
        rules(rules)
    {
    }
	static LevelSettings None() {
		return LevelSettings(-1,-1);
	}

    long getSeed() const {
        return seed;
    }

    int getGameType() const {
        return gameType;
    }

    int getRules() const { return rules; }

	//
	// Those two should actually not be here
	// @todo: Move out when we add LevelSettings.cpp :p
	//
	static int validateGameType(int gameType) {
        switch (gameType) {
		case GameType::Creative:
		case GameType::Survival:
            return gameType;
        }
        return GameType::Default;
    }

	static std::string gameTypeToString(int gameType) {
		if (gameType == GameType::Survival) return "Survival";
		if (gameType == GameType::Creative) return "Creative";
		return "Undefined";
	}

private:
    const long seed;
    const int gameType;
    const int rules;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__LevelSettings_H__*/
