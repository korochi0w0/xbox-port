#ifndef NET_MINECRAFT_WORLD_ENTITY_PLAYER__Player_H__
#define NET_MINECRAFT_WORLD_ENTITY_PLAYER__Player_H__

//package net.minecraft.world.entity.player;

#include "Abilities.h"
#include "../Mob.h"
#include "../../Pos.h"
#include "../../food/SimpleFoodData.h"
#include "../../item/crafting/Recipe.h"

class Tile;
class ItemEntity;
class ItemInstance;
class Inventory;
class FillingContainer;
class FurnaceTileEntity;
class CompoundTag;
class ChestTileEntity;
class BaseContainerMenu;
class TileEntity;
class BedSleepingResult {
public:	
	static const int OK = 0;
	static const int NOT_POSSIBLE_HERE = 1;
	static const int NOT_POSSIBLE_NOW = 2;
	static const int TOO_FAR_AWAY = 3;
	static const int OTHER_PROBLEM = 4;
	static const int NOT_SAFE = 5;
};

class Player: public Mob
{
	typedef Mob super;
	typedef SynchedEntityData::TypeChar PlayerFlagIDType;

	static const int DATA_PLAYER_FLAGS_ID = 16;
	static const int DATA_BED_POSITION_ID = 17;
	static const int PLAYER_SLEEP_FLAG = 1;

public:
	static const int MAX_NAME_LENGTH = 16;
    static const int MAX_HEALTH = 20;
	static const float DEFAULT_WALK_SPEED;
	static const float DEFAULT_FLY_SPEED;
	static const int SLEEP_DURATION = 100;
	static const int WAKE_UP_DURATION = 10;

	Player(Level* level, bool isCreative);
	virtual ~Player();

	void _init();
	virtual void reset();

    static bool isPlayer(Entity* e);
    static Player* asPlayer(Entity* e);

	virtual void tick();
    void aiStep();
	void travel(float xa, float ya);
	void doTravel(float xa, float ya);

	virtual float getWalkingSpeedModifier();

    void die(Entity* source);
    void remove();
    void respawn();
    void resetPos(bool clearMore);
    Pos getRespawnPosition();
    void setRespawnPosition(const Pos& respawnPosition);
    
    bool isShootable();
    bool isCreativeModeAllowed();
	bool isPlayer();
    bool isInWall();

	/// Called every tick by portal blocks the player is standing in
	void handleInsidePortal(int target) { portalTarget = target; insidePortal = true; }
	/// After arriving, nothing happens until the player has stepped out
	void blockPortal() { portalBlocked = true; portalTime = 0; }
	float getPortalAmount() const { return portalTime / 60.0f; }

	virtual bool hasResource( int id );

	bool isUsingItem();
	ItemInstance* getUseItem();

	void startUsingItem(ItemInstance instance, int duration);
	void stopUsingItem();
	void releaseUsingItem();
	virtual void completeUsingItem();

	int getUseItemDuration();
	int getTicksUsingItem();

    int getScore();
    void awardKillScore(Entity* victim, int score);
	void handleEntityEvent(char id);

	virtual void take(Entity* e, int orgCount);
	//void drop();
	virtual void drop(ItemInstance* item);
	virtual void drop(ItemInstance* item, bool randomly);
	void reallyDrop(ItemEntity* thrownItem);

    bool canDestroy(Tile* tile);
	float getDestroySpeed(Tile* tile);

	int getMaxHealth();
	bool isHurt();

	bool hurt(Entity* source, int dmg);
	void hurtArmor(int dmg);
	void setArmor(int slot, const ItemInstance* item);
	ItemInstance* getArmor(int slot);
	/// What the left hand holds, NULL for nothing
	ItemInstance* offHand() { return off.isNull() || off.count <= 0 ? NULL : &off; }
	void setOffHand(const ItemInstance& item) { off = item; if (off.count <= 0) off.setNull(); }
	ItemInstance off;
	/// Whether a shield is up, in either hand
	bool blocking();
	/// In creative mode no creature hunts, stares or strikes back
	bool ignoredByMobs() const { return abilities.invulnerable || abilities.instabuild; }
	/// On elytra; whether they can carry him
	bool gliding;
	int glideTicks;
	bool canGlide() { return armor[1].id == 443 && !armor[1].isNull() && armor[1].getAuxValue() < 431; }
	void glide();
	int getArmorTypeHash();

    /// Whether it did something, so that the held item isn't used as well
    bool interact(Entity* entity);
    void attack(Entity* entity);
	virtual ItemInstance* getCarriedItem();
	bool canUseCarriedItemWhileMoving();

	virtual void startCrafting(int x, int y, int z, int tableSize);
	virtual void startStonecutting(int x, int y, int z);

	virtual void openContainer(ChestTileEntity* container);
	virtual void openFurnace(FurnaceTileEntity* e);
	virtual void openEnchanting(int x, int y, int z) {}
	virtual void openAnvil(int x, int y, int z) {}
	virtual void openBrewing(ChestTileEntity* stand) {}
	void tileEntityDestroyed( int tileEntityId );

	virtual void displayClientMessage(const std::string& messageId);
	virtual void animateRespawn();
	float getHeadHeight();

	// id == 0 -> not possible to create via serialization (yet)
	int getEntityTypeId() const { return 0; }

	int getItemInHandIcon(ItemInstance* item, int layer);
	bool isSleeping();
	virtual int startSleepInBed(int x, int y, int z);
	virtual void stopSleepInBed(bool forcefulWakeUp, bool updateLevelList, bool saveRespawnPoint);
	virtual int getSleepTimer();
	void setAllPlayersSleeping();
	float getSleepRotation();
	bool isSleepingLongEnough();
	ItemInstance* getSelectedItem();
	Inventory* inventory;
	bool hasRespawnPosition();
	virtual void openTextEdit( TileEntity* tileEntity );
    //AbstractContainerMenu inventoryMenu;
    //AbstractContainerMenu containerMenu;
    int getArmorValue();
protected:
	bool isImmobile();
	void updateAi();
	virtual void closeContainer();
	void setDefaultHeadHeight();

	void readAdditionalSaveData(CompoundTag* entityTag);
	void addAdditonalSaveData(CompoundTag* entityTag);
	
	void setBedOffset(int bedDirection);
	bool checkBed();

	static void animateRespawn(Player* player, Level* level);
	void spawnEatParticles(const ItemInstance* useItem, int count);
private:
	void touch(Entity* entity);
	
	//void eat( ItemInstance* instance );
	
public:
    char userType;
    int score;
	int totem;             ///< ticks of green and gold left after it saved you
	int toolId, toolSlot;  ///< a tool in the hand that has one use left
	void sparks(Entity* e, const char* name);
    float oBob, bob;

    std::string name;
    int dimension;

	int portalTarget, portalTime;
	bool insidePortal, portalBlocked;

	Abilities abilities;
	SimpleFoodData foodData;
	bool sprinting;

	// Experience, as in Java: progress is the part of the bar that's full
	int xpLevel, xpTotal, xpSeed, takeXpDelay;
	float xpProgress;
	int xpForNextLevel() const { return xpLevel >= 30 ? 112 + (xpLevel - 30) * 9 : xpLevel >= 15 ? 37 + (xpLevel - 15) * 5 : 7 + xpLevel * 2; }
	/// What its ender chests hold, wherever they stand
	ChestTileEntity* enderBox();
	/// The entity it is riding, or 0
	int vehicleId;
	void startRiding(Entity* e);
	void stopRiding();
	/// Puts him in the seat, moving as smoothly as what he sits on
	void sitOn(Entity* e);
	virtual void openTrading(Entity* villager) {}
	/// The book in the hand; a command block or a structure block; the command of a cart; the banner in the hand
	virtual void openBook() {}
	virtual void openCommand(int x, int y, int z) {}
	virtual void openStructure(int x, int y, int z) {}
	virtual void openCart(Entity* cart) {}
	virtual void openBanner() {}
	virtual void setCreative(bool on) {}
	virtual void setDifficulty(int d) {}
	ChestTileEntity* enderItems;
	void giveExperience(int amount);
	void giveLevels(int n);
	/// Mending takes its share first; returns what is left
	int mend(int amount);
	/// Highest level of an enchantment on what's worn
	int armorEnchant(int kind);

	/// What foods do besides filling up
	struct Effects {
		int absorption;
		void clear() { absorption = 0; }
	} effects;
	void actuallyHurt(int dmg);
	void jumpFromGround();
    //Stats stats;

	BaseContainerMenu* containerMenu;

	// ok I know it's not so nice to build in RakNet dependency here, BUT I DON'T CARE! MUAHAHAHAHAHAHAHAHAHAHAHAHAHAHAHHAHAHAHAHAHAHAHAHHAHAHAHAHAHAHA
	RakNet::RakNetGUID owner;
	bool hasFakeInventory;
	Pos bedPosition;
	float bedOffsetX;
	float bedOffsetY;
	float bedOffsetZ;
protected:
	ItemInstance useItem;
	Entity* hurtBy; // while hurt() runs
	int useItemDuration;
	short sleepCounter;
	
	static const int NUM_ARMOR = 4;
private:
    Pos respawnPosition;
	bool playerHasRespawnPosition;
	bool playerIsSleeping;
	bool allPlayersSleeping;

    ItemInstance armor[NUM_ARMOR];
	//FishingHook fishing = NULL;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_PLAYER__Player_H__*/
