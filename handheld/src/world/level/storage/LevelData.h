#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__LevelData_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__LevelData_H__

//package net.minecraft.world.level.storage;

#include <string>
#include "PlayerData.h"
#include "../LevelSettings.h"
#include "../dimension/Dimension.h"

// sorry for RakNet dependency, but I really like using BitStream
#include "../../../raknet/BitStream.h"
#include "../../../platform/time.h"
#include "../../../nbt/CompoundTag.h"

/// How long until the rain and the thunder change
struct WeatherData { int rainTime, thunderTime; bool raining, thundering; WeatherData(): rainTime(0), thunderTime(0), raining(false), thundering(false) {} };

class LevelData
{
public:
	WeatherData weather;
	LevelData();
    LevelData(const LevelSettings& settings, const std::string& levelName, int generatorVersion = -1);
	LevelData(CompoundTag* tag);
	LevelData(const LevelData& rhs);
	LevelData& operator=(const LevelData& rhs);
	~LevelData();

	void		v1_write(RakNet::BitStream& bitStream);
	void		v1_read(RakNet::BitStream& bitStream, int storageVersion);

	// Caller's responsibility to destroy this Tag
    CompoundTag* createTag();
    CompoundTag* createTag(const std::vector<Player*>& players);

	void		getTagData(const CompoundTag* tag);
    void		setTagData(CompoundTag* tag, CompoundTag* playerTag);

    long		getSeed() const;
    int			getXSpawn() const;
    int			getYSpawn() const;
    int			getZSpawn() const;
    long		getTime() const;
    long		getSizeOnDisk() const;

	void		 setPlayerTag(CompoundTag* tag);
	CompoundTag* getLoadedPlayerTag();
	void		 setLoadedPlayerTo(Player* p);

    int			getDimension();

    void		setSeed(long seed);
    void		setXSpawn(int xSpawn);
    void		setYSpawn(int ySpawn);
    void		setZSpawn(int zSpawn);
	void		setSpawn(int xSpawn, int ySpawn, int zSpawn);

    void		setTime(long time);
    void		setSizeOnDisk(long sizeOnDisk);
    void		setLoadedPlayerTag(CompoundTag* playerTag);
    void		setDimension(int dimension);

    std::string getLevelName();
    void		setLevelName(const std::string& levelName);

    int			getGeneratorVersion() const;
    void		setGeneratorVersion(int version);

    long		getLastPlayed() const;

	int			getStorageVersion() const;
	void		setStorageVersion(int version);
	int			getGameType() const;
	void		setGameType(int type);
	bool		getSpawnMobs() const;

	/// One-off world state: which structures exist, whether the dragon is dead
	static const int BUILT_OVERWORLD = 1;
	static const int BUILT_NETHER = 2;
	static const int BUILT_END = 4;
	static const int DRAGON_DEAD = 8;
	static const int BUILT_END_CITY = 1 << 16;
	static const int BIG_STRUCTURES = 1 << 17; // made since there were monuments and mansions: every chunk knows of them
	static const int BUILT_END_ISLES = 1 << 18;
	void		clearFlag(int flag) { worldFlags &= ~flag; }
	bool		hasFlag(int flag) const { return (worldFlags & flag) != 0; }
	void		setFlag(int flag) { worldFlags |= flag; }
	/// Which step of the tutorial is showing, 0 for none; kept beside the flags
	int			getTutorialStep() const { return (worldFlags >> 8) & 0xff; }
	void		setTutorialStep(int n) { worldFlags = (worldFlags & ~0xff00) | (n << 8); }
	/// Width of the overworld; saves from before it could be larger say nothing
	int			getWorldChunks() const { return worldChunks; }
	void		setWorldChunks(int n) { worldChunks = n; }
	/// The width of a dimension of this world
	int			chunksOf(int dimension) const { return dimension == Dimension::NETHER ? netherChunks : dimension == Dimension::END ? endChunks : worldChunks; }
	void		setChunksOf(int nether, int end) { netherChunks = nether; endChunks = end; }
	void		setSpawnMobs(bool doSpawn);
	bool		rule(int r) const { return (rules >> r & 1) != 0; }
	void		setRule(int r, bool on) { rules = on ? rules | 1 << r : rules & ~(1 << r); }
	/// 0 small, 1 medium, 2 large
	int			getBiomeScale() const { return rules >> GameRule::BIOME_SCALE & 3; }
	/// What the sun goes by. The other clock never stops: everything that waits its turn uses it
	long		getDayTime() const { return time + dayOffset; }
	void		setDayTime(long t) { dayOffset = t - time; }

public:
	PlayerData playerData;
	int playerDataVersion;
	std::string levelName;
private:
	long seed;
	int xSpawn;
	int ySpawn;
	int zSpawn;
	long time;
	int lastPlayed;
	long sizeOnDisk;
	CompoundTag* loadedPlayerTag;
	int dimension;
	int worldFlags;
	int worldChunks, netherChunks, endChunks;
	int rules;
	long dayOffset;
	int gameType;
	int storageVersion;
	bool spawnMobs;
	//@note: This version is never written or loaded to disk. The only purpose
	//       is to use it in the level generator on server and clients.
	int generatorVersion;
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__LevelData_H__*/
