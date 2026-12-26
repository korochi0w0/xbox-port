#include "Player.h"
#include "../Vehicles.h"
#include "../../level/tile/JavaTextures.h"
#include "Inventory.h"
#include "../../level/tile/JavaTiles.h"
#include "../item/ItemEntity.h"
#include "../../level/Level.h"
#include "../../item/ItemInstance.h"
#include "../../item/BowItem.h"
#include "../../inventory/BaseContainerMenu.h"
#include "../../../nbt/CompoundTag.h"

#include "../../../network/RakNetInstance.h"
#include "../../../network/packet/AnimatePacket.h"
#include "../../inventory/FurnaceMenu.h"
#include "../SharedFlags.h"
#include "../../level/tile/BedTile.h"
#include "../../Direction.h"
#include "../EntityEvent.h"
#include "../../Difficulty.h"
#include "../../item/ArmorItem.h"
#include "../../item/enchantment/Enchant.h"
#include "../../level/material/Material.h"
#include "../ExperienceOrb.h"
#include "../../level/tile/entity/ChestTileEntity.h"
#include "../animal/Animal.h"
#include "../JavaMobs.h"

const float Player::DEFAULT_WALK_SPEED = 0.1f;
const float Player::DEFAULT_FLY_SPEED = 0.02f;

// @todo: Move out to ArmorInventory
static ListTag* saveArmor(ItemInstance* armor);
static void loadArmor(ItemInstance* armor, ListTag* listTag);

Player::Player(Level* level, bool isCreative)
:	super(level),
	userType(0),
	playerHasRespawnPosition(false),
	hasFakeInventory(false),
	containerMenu(NULL),
	useItemDuration(0),
	enderItems(NULL),
	playerIsSleeping(false),
	sleepCounter(0),
	bedOffsetX(0),
	bedOffsetY(0),
	bedOffsetZ(0),
	respawnPosition(0, -1, 0),
	allPlayersSleeping(false)
{
	portalTarget = portalTime = 0;
	sprinting = false;
	xpLevel = xpTotal = takeXpDelay = 0;
	xpProgress = 0;
	xpSeed = level->random.nextInt();
	effects.clear();
	hurtBy = NULL;
	insidePortal = portalBlocked = false;
	canRemove = false;
	gliding = false; glideTicks = 0;
	off.setNull();

	_init();
	entityRendererId = ER_PLAYER_RENDERER;

	autoSendPosRot = false;
	inventory = new Inventory(this, isCreative);

	//inventoryMenu = /*new*/ InventoryMenu(inventory, !level.isOnline);
    //containerMenu = inventoryMenu;

	heightOffset = 1.62f;

	Pos spawnPos = level->getSharedSpawnPos();
    this->moveTo((float)spawnPos.x + 0.5f, (float)(spawnPos.y + 1), (float)spawnPos.z + 0.5f, 0, 0);

    health = MAX_HEALTH;
    modelName = "humanoid";
    rotOffs = 180;
    flameTime = 20;

    textureName = "mob/char.png";
	entityData.define(DATA_PLAYER_FLAGS_ID, (PlayerFlagIDType) 0);
	entityData.define(DATA_BED_POSITION_ID, Pos());
	//entityData.define(DATA_PLAYER_RUNNING_ID, (SynchedEntityData::TypeChar) 0);
}

Player::~Player() {
	delete inventory;
}
bool Player::isSleeping() {
	return playerIsSleeping;
}
int Player::startSleepInBed( int x, int y, int z ) {
	if(!level->isClientSide) {
		if(isSleeping() || !isAlive()) {
			return BedSleepingResult::OTHER_PROBLEM;
		}
		if(Mth::abs(this->x - x) > 3 || Mth::abs(this->y - y) > 4 || Mth::abs(this->z - z) > 3) {
			return BedSleepingResult::TOO_FAR_AWAY;
		}
		if(level->dimension->isNaturalDimension()) {
			return BedSleepingResult::NOT_POSSIBLE_HERE;
		}
		if(level->isDay()) {
			return BedSleepingResult::NOT_POSSIBLE_NOW;
		}
		float hRange = 8;
		float vRange = 5;
		EntityList monsters;
		level->getEntitiesOfClass(MobTypes::BaseEnemy, AABB(x- hRange, y - vRange, z - hRange, x + hRange, y + vRange, z + hRange), monsters);
		if(!monsters.empty()) {
			return BedSleepingResult::NOT_SAFE;
		}
	}

	setSize(0.2f, 0.2f);
	heightOffset = 0.2f;
	if(level->hasChunkAt(x, y, z)) {
		int data = level->getData(x, y, z);
		int direction = BedTile::getDirection(data);
		float xo = 0.5f, zo = 0.5f;
		switch(direction) {
		case Direction::SOUTH:
			zo = 0.9f;
			break;
		case Direction::NORTH:
			zo = 0.1f;
			break;
		case Direction::WEST:
			xo = 0.1f;
			break;
		case Direction::EAST:
			xo = 0.9f;
			break;
		}
		setBedOffset(direction);
		setPos(x + xo, y + 15.0f / 16.0f, z + zo);
	} else {
		setPos(x + 0.5f, y + 1.0f / 16.0f, z + 0.5f);
	}
	playerIsSleeping = true;
	sleepCounter = 0;
	bedPosition = Pos(x, y, z);
	xd = zd = yd = 0;
	if(!level->isClientSide) {
		level->updateSleepingPlayerList();
	}
	entityData.set<Pos>(DATA_BED_POSITION_ID, bedPosition);
	entityData.setFlag<SharedFlagsInformation::SharedFlagsInformationType>(DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG);
	return BedSleepingResult::OK;
}

void Player::stopSleepInBed( bool forcefulWakeUp, bool updateLevelList, bool saveRespawnPoint ) {
	if(!isSleeping())
		return;
	setSize(0.6f, 1.8f);
	setDefaultHeadHeight();
	Pos standUp = bedPosition;
	if(BedTile::is(level->getTile(int(bedPosition.x), int(bedPosition.y), int(bedPosition.z)))) {
		BedTile::setOccupied(level, int(bedPosition.x), int(bedPosition.y), int(bedPosition.z), false);
		bool foundStandUpPosition = BedTile::findStandUpPosition(level, int(bedPosition.x), int(bedPosition.y), int(bedPosition.z), 0, standUp);
		if(!foundStandUpPosition) {
			standUp = Pos(bedPosition.x, bedPosition.y, bedPosition.z);
		}
		setPos(standUp.x + 0.5f, standUp.y + heightOffset + 0.1f, standUp.z + 0.5f);
	}
	playerIsSleeping = false;
	if(!level->isClientSide && updateLevelList) {
		level->updateSleepingPlayerList();
	}
	if(forcefulWakeUp) {
		sleepCounter = 0;
	} else {
		sleepCounter = SLEEP_DURATION;
	}
	// Quick fix to make the spawn position always saved, not sure if we always want to save this position but I like it.
	if(true || saveRespawnPoint) {
		Pos newRespawnPos;
		BedTile::findStandUpPosition(level, bedPosition.x, bedPosition.y, bedPosition.z, 0, newRespawnPos);
		setRespawnPosition(newRespawnPos);
	}
	entityData.clearFlag<SharedFlagsInformation::SharedFlagsInformationType>(DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG);
	allPlayersSleeping = false;
}

int Player::getSleepTimer() {
	return allPlayersSleeping ? sleepCounter : 0;
}
void Player::setAllPlayersSleeping() {
	sleepCounter = 0;
	allPlayersSleeping = true;
}
void Player::setBedOffset( int bedDirection ) {
	bedOffsetX = 0;
	bedOffsetZ = 0;
	switch(bedDirection) {
	case Direction::SOUTH:
		bedOffsetZ = -1.8f;
		break;
	case Direction::NORTH:
		bedOffsetZ = 1.8f;
		break;
	case Direction::WEST:
		bedOffsetX = 1.8f;
		break;
	case Direction::EAST:
		bedOffsetX = -1.8f;
		break;
	}
}
bool Player::isSleepingLongEnough() {
	return isSleeping() && sleepCounter >= SLEEP_DURATION;
}

float Player::getSleepRotation() {
	if(isSleeping()) {
		int data = level->getData(bedPosition.x, bedPosition.y, bedPosition.z);
		int direction = BedTile::getDirection(data);
		switch(direction) {
		case Direction::SOUTH:
			return 90;
		case Direction::WEST:
			return 0;
		case Direction::NORTH:
			return 270;
		case Direction::EAST:
			return 180;
		}
	}
	return 0;
}

bool Player::checkBed() {
	return BedTile::is(level->getTile(bedPosition.x, bedPosition.y, bedPosition.z));
}

void Player::tick() {
	bool shouldSleep = entityData.getFlag<SharedFlagsInformation::SharedFlagsInformationType>(DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG);
	if(shouldSleep != isSleeping()) {
		if(isSleeping()) {
			stopSleepInBed(true, true, true);
		} else {
			bedPosition = entityData.getPos(DATA_BED_POSITION_ID);
			startSleepInBed(bedPosition.x, bedPosition.y, bedPosition.z);
		}
	}
	if(isSleeping()) {
		sleepCounter++;
		if(sleepCounter > SLEEP_DURATION) {
			sleepCounter = SLEEP_DURATION;
		}
		if(!level->isClientSide) {
			if(!checkBed()) {
				stopSleepInBed(true, true, false);
			} else if(level->isDay()) {
				stopSleepInBed(false, true, true);
			}
		} 
	} else if(sleepCounter > 0) {
		sleepCounter++;
		if(sleepCounter >= (SLEEP_DURATION + WAKE_UP_DURATION)) {
			sleepCounter = 0;
		}
	}
    super::tick();

	if (!level->isClientSide) {
		foodData.tick(this);
	//	if (containerMenu != NULL && !containerMenu->stillValid(this)) {
	//		closeContainer();
	//	}
	}
}

int Player::getMaxHealth() {
	return MAX_HEALTH;
}

//
// Use items
//
bool Player::isUsingItem() {
	return !useItem.isNull();
}

ItemInstance* Player::getUseItem() {
	return &useItem;
}

void Player::spawnEatParticles(const ItemInstance* useItem, int count) {
	if (useItem->getUseAnimation() == UseAnim::drink) {
		level->playSound(this, "random.drink", 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
	}
	else if (useItem->getUseAnimation() == UseAnim::eat) {
		for (int i = 0; i < count; i++) {
			const float xx = -xRot * Mth::PI / 180;
			const float yy = -yRot * Mth::PI / 180;
			Vec3 d((random.nextFloat() - 0.5f) * 0.1f, Mth::random() * 0.1f + 0.1f, 0);
			d.xRot(xx);
			d.yRot(yy);
			Vec3 p((random.nextFloat() - 0.5f) * 0.3f, -random.nextFloat() * 0.6f - 0.3f, 0.6f);
			p.xRot(xx);
			p.yRot(yy);
			p = p.add(x, y + getHeadHeight(), z);
			level->addParticle(PARTICLETYPE(iconcrack), p.x, p.y, p.z, d.x, d.y + 0.05f, d.z, useItem->getItem()->id);
		}
		level->playSound(this, "random.eat", .5f + .5f * random.nextInt(2), (random.nextFloat() - random.nextFloat()) * 0.2f + 1.0f);
	}
}

void Player::startUsingItem(ItemInstance instance, int duration) {
	if(instance == useItem) return;
	useItem = instance;
	useItemDuration = duration;
	if(!level->isClientSide) {
		setSharedFlag(SharedFlagsInformation::FLAG_USINGITEM, true);
	}
}

void Player::stopUsingItem() {
	if(getCarriedItem() != NULL && useItem.id == getCarriedItem()->id)
		getCarriedItem()->setAuxValue(useItem.getAuxValue());
	useItem.setNull();
	useItemDuration = 0;
	if(!level->isClientSide) {
		setSharedFlag(SharedFlagsInformation::FLAG_USINGITEM, false);
	}
}

void Player::releaseUsingItem() {
	if(!useItem.isNull()) {
		useItem.releaseUsing(level, this, useItemDuration);
	}
	stopUsingItem();
}

void Player::completeUsingItem() {
	if(!useItem.isNull()) {
		spawnEatParticles(&useItem, 10);

		// Check if the item is valid, and if we should overwrite the
		// inventory item afterwards.
		ItemInstance* selected = inventory->getSelected();
		bool doOverwrite = selected && ItemInstance::matches(&useItem, selected);

		ItemInstance itemInstance = useItem.useTimeDepleted(level, this);

		if (doOverwrite && !abilities.instabuild) {
			*selected = useItem;
			if (selected->count == 0)
				inventory->clearSlot(inventory->selected);
		}

		/*
		int oldCount = useItem.count;
		if (!itemInstance.matches(&useItem)) {
			ItemInstance* selected = inventory->getSelected();
			if (ItemInstance::matches(&useItem, selected)) {
				if (selected) *selected = itemInstance;
				if (itemInstance.count == 0) {
					inventory->clearSlot(inventory->selected);
				}
			}
		}
		*/

		stopUsingItem();
	}
}

int Player::getUseItemDuration() {
	return useItemDuration;
}

int Player::getTicksUsingItem() {
	if(isUsingItem()) {
		return useItem.getUseDuration() - useItemDuration;	
	}
	return 0;
}

void Player::jumpFromGround() {
	super::jumpFromGround();
	if (sprinting) {
		const float a = yRot * Mth::PI / 180;
		xd -= Mth::sin(a) * 0.2f;
		zd += Mth::cos(a) * 0.2f;
	}
	foodData.addExhaustion(sprinting ? 0.2f : 0.05f);
}

ChestTileEntity* Player::enderBox() {
	if (!enderItems) { enderItems = new ChestTileEntity(); enderItems->carried = true; enderItems->title = "Ender Chest"; }
	return enderItems;
}

void Player::startRiding(Entity* e) {
	vehicleId = e->entityId;
	sprinting = false;
}

void Player::sitOn(Entity* e) {
	const float up = e->bb.y0 - e->y + e->seat() - 0.35f + heightOffset;
	setPos(e->x, e->y + up, e->z);
	xo = xOld = e->xo; yo = yOld = e->yo + up; zo = zOld = e->zo;
	xd = yd = zd = 0;
	fallDistance = 0;
	onGround = true;
}

void Player::stopRiding() {
	Entity* e = vehicleId ? level->getEntity(vehicleId) : NULL;
	vehicleId = 0;
	if (!e) return;
	// to whichever side has room
	static const int DX[] = { 1, -1, 0, 0, 0 }, DZ[] = { 0, 0, 1, -1, 0 };
	for (int i = 0; i < 5; ++i) {
		const float r = i < 4 ? e->bbWidth * 0.5f + 0.5f : 0;
		setPos(e->x + DX[i] * r, e->bb.y0 + heightOffset + (i < 4 ? 0.1f : e->bbHeight), e->z + DZ[i] * r);
		if (level->getCubes(this, bb).empty()) break;
	}
	xd = yd = zd = 0;
	fallDistance = 0;
}

void Player::travel(float xa, float ya) {
	if (vehicleId) {
		Entity* e = level->getEntity(vehicleId);
		if (e && !e->removed && e->isAlive() && health > 0) {
			e->steer(this, xa, ya, jumping);
			sitOn(e);
			return;
		}
		stopRiding();
	}
	const float px = x, pz = z;
	doTravel(xa, ya);
	const float dx = x - px, dz = z - pz, dist = Mth::sqrt(dx * dx + dz * dz);
	if (dist > 2) return; // moved by something else
	if (isInWater()) foodData.addExhaustion(dist * 0.01f);
	else if (onGround && sprinting) foodData.addExhaustion(dist * 0.1f); // walking is free
}

bool Player::blocking() {
	const ItemInstance* held = inventory->getSelected();
	if (held && held->id == 442 && isUsingItem()) return true;
	return offHand() && off.id == 442 && isSneaking() && !isUsingItem() && !abilities.flying;
}

/// Java's own flight: falling turns into speed, looking up turns speed into height
void Player::glide() {
	if (yd > -0.5f) fallDistance = 1;
	const float pitch = xRot * Mth::DEGRAD, c = Mth::cos(pitch), lx = -Mth::sin(yRot * Mth::DEGRAD) * c, ly = -Mth::sin(pitch), lz = Mth::cos(yRot * Mth::DEGRAD) * c;
	const float flat = Mth::sqrt(lx * lx + lz * lz), was = Mth::sqrt(xd * xd + zd * zd), lift = c * c;
	yd += -0.08f + lift * 0.06f;
	if (yd < 0 && flat > 0) { const float k = yd * -0.1f * lift; yd += k; xd += lx * k / flat; zd += lz * k / flat; }
	if (pitch < 0 && flat > 0) { const float k = was * ly * 0.04f; yd += k * 3.2f; xd -= lx * k / flat; zd -= lz * k / flat; }
	if (flat > 0) { xd += (lx / flat * was - xd) * 0.1f; zd += (lz / flat * was - zd) * 0.1f; }
	xd *= 0.99f; yd *= 0.98f; zd *= 0.99f;
	move(xd, yd, zd);
	if (horizontalCollision) {
		const float hit = (was - Mth::sqrt(xd * xd + zd * zd)) * 10 - 3;
		if (hit > 0) { level->playSound(this, hit > 4 ? "damage.fallbig" : "damage.fallsmall", 1, 1); hurtKind = HURT_FALL; hurt(NULL, (int)hit); hurtKind = HURT_PLAIN; }
	}
	if (++glideTicks % 20 == 0 && !abilities.instabuild) armor[1].hurt(1);
}

void Player::doTravel(float xa, float ya) {
	if (gliding && (onGround || abilities.flying || isInWater() || isInLava() || vehicleId || !canGlide())) gliding = false;
	if (gliding) { glide(); return; }
	glideTicks = 0;
	if (abilities.flying) {
		float ydo = yd;
		float ofs = flyingSpeed;
		flyingSpeed = sprinting ? 0.1f : 0.05f;
		super::travel(xa, ya);
		yd = ydo * 0.6f;
		flyingSpeed = ofs;
	} else {
		super::travel(xa, ya);
	}
}

/*protected*/
bool Player::isImmobile() {
    return health <= 0 || isSleeping();
}

/*protected*/
void Player::closeContainer() {
	containerMenu = NULL;
    //containerMenu = inventoryMenu;
}

void Player::resetPos(bool clearMore) {
    if(!isSleeping()) {
		heightOffset = 1.62f;
		setSize(0.6f, 1.8f);
		super::resetPos(clearMore);
	}
	invisible = false;
	
	if (clearMore) {
		health = getMaxHealth();
		foodData.reset();
		effects.clear();
		effectList.clear();
		xpLevel = xpTotal = 0;
		xpProgress = 0;
		sprinting = false;
		deathTime = 0;
		playerIsSleeping = false;
	}
}

/*protected*/
void Player::updateAi() {
	updateAttackAnim();
}

int Player::getItemInHandIcon(ItemInstance* item, int layer) {
	int icon = item->getIcon();
	if (item->id == 346) { // its line is out
		EntityList hooks;
		level->getEntitiesOfType(EntityTypes::IdFishingHook, bb.grow(40, 40, 40), hooks);
		for (unsigned i = 0; i < hooks.size(); ++i) if (((FishingHook*)hooks[i])->owner() == this && !hooks[i]->removed) return JavaTex::I_fishing_rod_cast;
	}
	if(useItem.id != 0 && item->id == Item::bow->id) {
		int ticksHeld = (item->getUseDuration() - useItemDuration);
		if(ticksHeld >= BowItem::MAX_DRAW_DURATION - 2) {
			return 5 + 8 * 16;
		}
		if(ticksHeld > (2 * BowItem::MAX_DRAW_DURATION) / 3) {
			return 5 + 7*16;
		}
		if(ticksHeld > 0) {
			return 5 + 6 * 16;
		}
	}
	return icon;
}

void Player::aiStep() {
    if (level->difficulty == Difficulty::PEACEFUL && health < MAX_HEALTH && level->rule(GameRule::NATURAL_REGENERATION)) {
        if (tickCount % SharedConstants::TicksPerSecond == 0) heal(1);
    }
    //inventory.tick();
	if (takeXpDelay > 0) --takeXpDelay;
	if (const int walk = onGround && !level->isClientSide ? armorEnchant(Enchant::FROST_WALKER) : 0) {
		const int r = 2 + walk, by = Mth::floor(bb.y0 - 0.2f);
		for (int bx = Mth::floor(x) - r; bx <= Mth::floor(x) + r; ++bx) for (int bz = Mth::floor(z) - r; bz <= Mth::floor(z) + r; ++bz) {
			const float dx = bx + 0.5f - x, dz = bz + 0.5f - z;
			if (dx * dx + dz * dz <= r * r && level->getMaterial(bx, by, bz) == Material::water && level->getData(bx, by, bz) == 0 && level->isEmptyTile(bx, by + 1, bz)) level->setTile(bx, by, bz, JavaId::FROSTED_ICE);
		}
	}
	if (const int h = effect(MobEffect::HUNGER)) foodData.addExhaustion(0.005f * h);
	if (effects.absorption && effectTicks(MobEffect::ABSORPTION) == 1) effects.absorption = 0;
	if (totem > 0) {
		--totem;
		for (int i = 0; i < 8; ++i) {
			const float a = random.nextFloat() * 2 - 1, b = random.nextFloat() * 2 - 1, c = random.nextFloat() * 2 - 1;
			if (a * a + b * b + c * c <= 1) level->addParticle(PARTICLETYPE(totem), x + a * bbWidth / 4, bb.y0 + bbHeight / 2 + b * bbHeight / 4, z + c * bbWidth / 4, a, b + 0.2f, c);
		}
	}
	{ // a tool at the end of its life breaks with a snap and splinters
		const ItemInstance* now = inventory->getSelected();
		const bool none = !now || now->isNull() || now->count <= 0;
		if (none && toolId && toolSlot == inventory->selected && Item::items[toolId]) {
			level->playSound(this, "entity.item.break", 0.8f, 0.8f + random.nextFloat() * 0.4f);
			const float yr = yRot * Mth::DEGRAD, xr = xRot * Mth::DEGRAD, fx = -Mth::sin(yr) * Mth::cos(xr), fy = -Mth::sin(xr), fz = Mth::cos(yr) * Mth::cos(xr);
			for (int i = 0; i < 5; ++i) level->addParticle(PARTICLETYPE(iconcrack), x + fx * 0.6f + (random.nextFloat() - 0.5f) * 0.3f, y + fy * 0.6f - 0.2f, z + fz * 0.6f + (random.nextFloat() - 0.5f) * 0.3f, (random.nextFloat() - 0.5f) * 0.1f, random.nextFloat() * 0.1f + 0.15f, (random.nextFloat() - 0.5f) * 0.1f, toolId);
		}
		toolSlot = inventory->selected;
		toolId = !none && now->isDamageableItem() && now->getAuxValue() >= now->getMaxDamage() - 1 ? now->id : 0;
	}
    oBob = bob;
	// moved the super::aiStep() part to the local player

    float tBob = (float) Mth::sqrt(xd * xd + zd * zd);
    float tTilt = (float) Mth::atan(-yd * 0.2f) * 15.f;
    if (tBob > 0.1f) tBob = 0.1f;
    if (!onGround || health <= 0) tBob = 0;
    if (onGround || health <= 0) tTilt = 0;
    bob += (tBob - bob) * 0.4f;
    tilt += (tTilt - tilt) * 0.8f;

    if (health > 0) {
        EntityList& entities = level->getEntities(this, bb.grow(1, 0, 1));
        for (unsigned int i = 0; i < entities.size(); i++) {
            Entity* e = entities[i];
            if (!e->removed) {
                touch(e);
            }
        }
    }
}

/*private*/
void Player::touch(Entity* entity) {
    if (!level->guest) entity->playerTouch(this); // for a guest the host does it
}

int Player::getScore() {
    return score;
}

void Player::die(Entity* source) {
    super::die(source);
    this->setSize(0.2f, 0.2f);
    setPos(x, y, z);
    yd = 0.1f;

	//inventory->dropAll(level->isClientSide);

    if (source != NULL) {
        xd = -(float) Mth::cos((hurtDir + yRot) * Mth::PI / 180) * 0.1f;
        zd = -(float) Mth::sin((hurtDir + yRot) * Mth::PI / 180) * 0.1f;
    } else {
        xd = zd = 0;
    }
    this->heightOffset = 0.1f;
}

void Player::reset() {
	super::reset();
	this->_init();
}

void Player::_init() {
	oBob = bob = 0;
	swinging = 0;
	swingTime = 0;
	score = 0;
	totem = toolId = toolSlot = 0;
	vehicleId = 0;
}

float Player::getWalkingSpeedModifier() {
	return (sprinting ? 1.3f : 1.0f) * (1.0f + 0.2f * effect(MobEffect::SPEED)) * Mth::Max(0.0f, 1.0f - 0.15f * effect(MobEffect::SLOWNESS));
}


void Player::awardKillScore(Entity* victim, int score) {
    this->score += score;
}

bool Player::isShootable() {
    return true;
}

bool Player::isCreativeModeAllowed() {
    return true;
}

//void Player::drop() {
//    //drop(inventory.removeItem(inventory.selected, 1), false);
//}

void Player::drop(ItemInstance* item) {
    drop(item, false);
}

void Player::drop(ItemInstance* item, bool randomly) {
    if (item == NULL || item->isNull())
        return;

    ItemEntity* thrownItem = new ItemEntity(level, x, y - 0.3f + getHeadHeight(), z, *item);
	{ //@todo:itementity
		delete item;
		item = NULL;
	}
    thrownItem->throwTime = 20 * 2;

    float pow = 0.1f;
    if (randomly) {
        float _pow = random.nextFloat() * 0.5f;
        float dir = random.nextFloat() * Mth::PI * 2;
        thrownItem->xd = -Mth::sin(dir) * _pow;
        thrownItem->zd = Mth::cos(dir) * _pow;
        thrownItem->yd = 0.2f;

    } else {
        pow = 0.3f;
        thrownItem->xd = -Mth::sin(yRot / 180 * Mth::PI) * Mth::cos(xRot / 180 * Mth::PI) * pow;
        thrownItem->zd = Mth::cos(yRot / 180 * Mth::PI) * Mth::cos(xRot / 180 * Mth::PI) * pow;
        thrownItem->yd = -Mth::sin(xRot / 180 * Mth::PI) * pow + 0.1f;
        pow = 0.02f;

        float dir = random.nextFloat() * Mth::PI * 2;
        pow *= random.nextFloat();
        thrownItem->xd += Mth::cos(dir) * pow;
        thrownItem->yd += (random.nextFloat() - random.nextFloat()) * 0.1f;
        thrownItem->zd += Mth::sin(dir) * pow;
    }

    reallyDrop(thrownItem);
}

/*protected*/
void Player::reallyDrop(ItemEntity* thrownItem) {
    level->addEntity(thrownItem);
}

float Player::getDestroySpeed(Tile* tile) {
    float speed = inventory->getDestroySpeed(tile);
	const ItemInstance* tool = inventory->getSelected();
	const int eff = tool && !tool->isNull() && speed > 1 ? tool->enchant(Enchant::EFFICIENCY) : 0;
	if (eff) speed += eff * eff + 1;
	if (const int h = effect(MobEffect::HASTE)) speed *= 1 + 0.2f * h;
	if (const int f = effect(MobEffect::FATIGUE)) speed *= f == 1 ? 0.3f : f == 2 ? 0.09f : 0.0027f;
	if (isUnderLiquid(Material::water) && !armorEnchant(Enchant::AQUA_AFFINITY)) speed /= 5;
    //if (isUnderLiquid(Material.water)) speed /= 5;
    //if (!onGround) speed /= 5;
    return speed;
}

bool Player::canDestroy(Tile* tile) {
	return inventory->canDestroy(tile);
}

//@SuppressWarnings("unchecked")
void Player::readAdditionalSaveData(CompoundTag* entityTag) {
    super::readAdditionalSaveData(entityTag);

	if (entityTag->contains("Inventory", Tag::TAG_List)) {
		ListTag* inventoryList = entityTag->getList("Inventory");
		inventory->load(inventoryList);
	}
	if (entityTag->contains("Armor", Tag::TAG_List)) {
		loadArmor(armor, entityTag->getList("Armor"));
	}
	off.setNull();
	if (entityTag->contains("OffHand")) off.load(entityTag->getCompound("OffHand"));

    dimension = entityTag->getInt("Dimension");
	foodData.load(entityTag);
	xpLevel = entityTag->getInt("XpLevel");
	xpTotal = entityTag->getInt("XpTotal");
	xpProgress = entityTag->getFloat("XpP");
	if (entityTag->contains("XpSeed")) xpSeed = entityTag->getInt("XpSeed");
	effects.absorption = entityTag->getInt("Absorption");
	if (entityTag->contains("EnderItems")) enderBox()->FillingContainer::load(entityTag->getList("EnderItems"));

	//return;
	if(entityTag->contains("Sleeping") && entityTag->contains("SleepTimer")
		&& entityTag->contains("BedPositionX") && entityTag->contains("BedPositionY") && entityTag->contains("BedPositionZ")) {
			playerIsSleeping = entityTag->getBoolean("Sleeping");
			sleepCounter = entityTag->getShort("SleepTimer");
			bedPosition = Pos(entityTag->getInt("BedPositionX"), entityTag->getInt("BedPositionY"), entityTag->getInt("BedPositionZ"));
	} else {
		playerIsSleeping = false;
		bedPosition = Pos(0,0,0);
	}

	if(!playerIsSleeping) {
		stopSleepInBed(true, true, false);
		entityData.clearFlag<SharedFlagsInformation::SharedFlagsInformationType>(DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG);
	} else {
		playerIsSleeping = false;
		startSleepInBed(bedPosition.x, bedPosition.y, bedPosition.z);
		entityData.setFlag<SharedFlagsInformation::SharedFlagsInformationType>(DATA_PLAYER_FLAGS_ID, PLAYER_SLEEP_FLAG);
	}
	entityData.set<Pos>(DATA_BED_POSITION_ID, bedPosition);
    if (entityTag->contains("SpawnX") && entityTag->contains("SpawnY") && entityTag->contains("SpawnZ")) {
		respawnPosition.set(entityTag->getInt("SpawnX"), entityTag->getInt("SpawnY"), entityTag->getInt("SpawnZ"));
    }
	playerHasRespawnPosition = respawnPosition.y >= 0;
}

void Player::addAdditonalSaveData(CompoundTag* entityTag) {
    super::addAdditonalSaveData(entityTag);
	
	ListTag* inventoryTag = inventory->save(new ListTag());
 //   if (inventoryTag->size() > 0)
		entityTag->put("Inventory", inventoryTag);
	//else
	//	delete inventoryTag;

	ListTag* armorTag = saveArmor(armor);
	entityTag->put("Armor", armorTag);
	if (offHand()) { CompoundTag* t = new CompoundTag(); off.save(t); entityTag->put("OffHand", t); }

    entityTag->putInt("Dimension", dimension);
	foodData.save(entityTag);
	entityTag->putInt("XpLevel", xpLevel);
	entityTag->putInt("XpTotal", xpTotal);
	entityTag->putFloat("XpP", xpProgress);
	entityTag->putInt("XpSeed", xpSeed);
	entityTag->putInt("Absorption", effects.absorption);
	if (enderItems) entityTag->put("EnderItems", enderItems->FillingContainer::save(new ListTag()));
	//return;
	
	entityTag->putBoolean("Sleeping", isSleeping());
	entityTag->putShort("SleepTimer", sleepCounter);
	entityTag->putInt("BedPositionX", bedPosition.x);
	entityTag->putInt("BedPositionY", bedPosition.y);
	entityTag->putInt("BedPositionZ", bedPosition.z);
    
	entityTag->putInt("SpawnX", respawnPosition.x);
	entityTag->putInt("SpawnY", respawnPosition.y);
	entityTag->putInt("SpawnZ", respawnPosition.z);
}

//static Pos getRespawnPosition(Level level, CompoundTag entityTag) {
//    if (entityTag.contains("SpawnX") && entityTag.contains("SpawnY") && entityTag.contains("SpawnZ")) {
//        return /*new*/ Pos(entityTag.getInt("SpawnX"), entityTag.getInt("SpawnY"), entityTag.getInt("SpawnZ"));
//    }
//    return level.getSharedSpawnPos();
//}

void Player::startCrafting(int x, int y, int z, int tableSize) {
}

void Player::startStonecutting(int x, int y, int z) {
}

void Player::openFurnace(FurnaceTileEntity* e) {
}

void Player::take(Entity* e, int orgCount) {
}

float Player::getHeadHeight() {
    return 0.12f; // heightOffset; // 0.12f;
}

/*protected*/
void Player::setDefaultHeadHeight() {
    heightOffset = 1.62f;
}

bool Player::isHurt() {
	return health > 0 && health < getMaxHealth();
}

bool Player::hurt(Entity* source, int dmg) {
	if (abilities.invulnerable) return false;

	noActionTime = 0;
    if (health <= 0) return false;
	if(isSleeping() && !level->isClientSide) {
		stopSleepInBed(true, true, false);
	}

    if (source != NULL && (source->getCreatureBaseType() == MobTypes::BaseEnemy
						|| source->getEntityTypeId() == EntityTypes::IdArrow)) {

		if (source->isMob() && level->adventureSettings.noMvP)
			return false;

        if (level->difficulty == Difficulty::PEACEFUL) dmg = 0;
        else if (level->difficulty == Difficulty::EASY) dmg = dmg / 3 + 1;
        else if (level->difficulty == Difficulty::HARD) dmg = dmg * 3 / 2;
    }

   if (dmg == 0) return false;
	if (!bypassArmor && invulnerableTime <= invulnerableDuration / 2) foodData.addExhaustion(0.1f);

 //   Entity* attacker = source;
 //   //if (attacker instanceof Arrow) {
 //   //    if (((Arrow) attacker).owner != NULL) {
 //   //        attacker = ((Arrow) attacker).owner;
 //   //    }
 //   //}
	if (source && !bypassArmor && blocking()) { // from the front the shield takes it
		float dx = source->x - x, dz = source->z - z;
		if (dx * -Mth::sin(yRot * Mth::DEGRAD) + dz * Mth::cos(yRot * Mth::DEGRAD) > 0) {
			ItemInstance* held = inventory->getSelected();
			const bool main = held && held->id == 442 && isUsingItem();
			ItemInstance* shield = main ? held : &off;
			if (dmg >= 3 && !abilities.instabuild) shield->hurt(1 + dmg);
			level->playSound(this, "item.shield.block", 1, 0.8f + random.nextFloat() * 0.4f);
			if (shield->count <= 0) { level->playSound(this, "item.shield.break", 0.8f, 0.8f + random.nextFloat() * 0.4f); if (main) { stopUsingItem(); inventory->clearSlot(inventory->selected); } else off.setNull(); }
			if (source->isMob()) ((Mob*)source)->knockback(this, 0, x - source->x, z - source->z);
			return false;
		}
	}
	const int healthBefore = health + effects.absorption;
	hurtBy = source;
    const bool hit = super::hurt(source, dmg);
	hurtBy = NULL;
	if (hit && source && source->isMob() && healthBefore > health + effects.absorption) {
		for (int i = 0; i < NUM_ARMOR; ++i) {
			const int t = armor[i].isNull() ? 0 : armor[i].enchant(Enchant::THORNS);
			if (t && random.nextFloat() < 0.15f * t) {
				source->hurt(this, 1 + random.nextInt(4));
				armor[i].hurt(2);
				if (armor[i].count == 0) armor[i].setNull();
				break;
			}
		}
	}
	return hit;
}

/// Armour, then enchantments (4% for each point, 80% at most), then the golden hearts
void Player::actuallyHurt(int dmg) {
	if (const int r = effect(MobEffect::RESISTANCE)) dmg = dmg * Mth::Max(0, 5 - r) / 5;
	if (!bypassArmor) {
		dmg = getDamageAfterArmorAbsorb(dmg);
		const bool shot = hurtBy && !hurtBy->isMob();
		int points = 0;
		for (int i = 0; i < NUM_ARMOR; ++i) {
			const ItemInstance& a = armor[i];
			if (a.isNull() || !a.isEnchanted()) continue;
			points += a.enchant(Enchant::PROTECTION);
			if (hurtKind == HURT_FIRE) points += 2 * a.enchant(Enchant::FIRE_PROTECTION);
			else if (hurtKind == HURT_FALL) points += 3 * a.enchant(Enchant::FEATHER_FALLING);
			else if (hurtKind == HURT_BLAST) points += 2 * a.enchant(Enchant::BLAST_PROTECTION);
			else if (shot) points += 2 * a.enchant(Enchant::PROJECTILE_PROTECTION);
		}
		if (points > 20) points = 20;
		if (points) {
			const float left = dmg * (25 - points) / 25.0f;
			dmg = (int)left;
			if (random.nextFloat() < left - dmg) ++dmg; // health is whole points here
		}
	}
	const int gold = Mth::Min(effects.absorption, dmg);
	effects.absorption -= gold;
	health -= dmg - gold;
	ItemInstance* charm = inventory->getSelected();
	const bool other = offHand() && off.id == 449;
	if (health <= 0 && ((charm && charm->id == 449) || other)) { // a totem in the hand takes death's place
		if (other) off.setNull(); else inventory->clearSlot(inventory->selected);
		health = 1;
		effectList.clear();
		addEffect(MobEffect::REGENERATION, 900, 2);
		addEffect(MobEffect::ABSORPTION, 100, 2);
		addEffect(MobEffect::FIRE_RESISTANCE, 800);
		effects.absorption = 8;
		level->playSound(this, "item.totem.use", 1, 1);
		totem = 30;
	}
}

int Player::armorEnchant(int kind) {
	int best = 0;
	for (int i = 0; i < NUM_ARMOR; ++i) if (!armor[i].isNull()) best = Mth::Max(best, armor[i].enchant(kind));
	return best;
}

void Player::giveExperience(int amount) {
	xpTotal += amount;
	xpProgress += (float)amount / xpForNextLevel();
	while (xpProgress >= 0.9999f) { // a full bar, whatever rounding made of it
		xpProgress = Mth::Max(xpProgress - 1, 0.0f) * xpForNextLevel();
		giveLevels(1);
		xpProgress /= xpForNextLevel();
	}
}

void Player::giveLevels(int n) {
	xpLevel += n;
	if (xpLevel < 0) { xpLevel = xpTotal = 0; xpProgress = 0; }
	if (n > 0 && xpLevel % 5 == 0) level->playSound(this, "random.levelup", Mth::Min(xpLevel / 30.0f, 1.0f) * 0.75f, 1);
}

int Player::mend(int amount) {
	ItemInstance* all[NUM_ARMOR + 1];
	int n = 0;
	for (int i = 0; i < NUM_ARMOR; ++i) all[n++] = &armor[i];
	all[n++] = inventory->getSelected();
	const int first = random.nextInt(n);
	for (int i = 0; i < n; ++i) {
		ItemInstance* it = all[(first + i) % n];
		if (!it || it->isNull() || it->getAuxValue() <= 0 || !it->enchant(Enchant::MENDING)) continue;
		const int fix = Mth::Min(amount * 2, it->getAuxValue());
		it->setAuxValue(it->getAuxValue() - fix);
		return amount - fix / 2;
	}
	return amount;
}

bool Player::interact(Entity* entity) {
	if (entity->isMob() && !entity->isPlayer()) { // leads and name tags work on any creature
		Mob* m = (Mob*)entity;
		ItemInstance* held = inventory->getSelected();
		if (m->leash == entityId) { m->unleash(!abilities.instabuild); return true; }
		const int t = m->getEntityTypeId();
		const bool tied = m->getCreatureBaseType() != MobTypes::BaseEnemy && t != MobTypes::Villager && t != MobTypes::EnderDragon && t != MobTypes::Bat;
		if (held && held->id == 420 && !m->leash && tied) {
			m->leash = entityId;
			level->playSound(m, "entity.leashknot.place", 1, 1);
			if (!abilities.instabuild && --held->count <= 0) inventory->clearSlot(inventory->selected);
			return true;
		}
		if (held && held->id == 421 && held->name && t != MobTypes::EnderDragon) {
			m->tagName = held->name;
			if (!abilities.instabuild && --held->count <= 0) inventory->clearSlot(inventory->selected);
			return true;
		}
	}
    if (entity->isMob() && entity->getCreatureBaseType() == MobTypes::BaseCreature && ((Animal*)entity)->feed(this)) return true;
    if (entity->interact(this)) return true;
	ItemInstance* item = inventory->getSelected();
	if (item != NULL && entity->isMob()) {
        item->interactEnemy((Mob*)entity);
        if (item->count <= 0) {
            //item.snap(this);
            inventory->clearSlot(inventory->selected);
        }
    }
	return false;
}

//void Player::swing() {
	//LOGI("swinging: %d\n", swinging);
//	if (!swinging || swingTime >= 3 || swingTime < 0) {
//		swingTime = -1;
//		swinging = true;
//	}

		//level->raknetInstance->send(owner, new AnimatePacket(AnimatePacket::Swing, this));
	//}
//}

/// Java's emitter: all around the one that was hit, flying outwards
void Player::sparks(Entity* e, const char* name) {
	for (int i = 0; i < 48; ++i) {
		const float a = random.nextFloat() * 2 - 1, b = random.nextFloat() * 2 - 1, c = random.nextFloat() * 2 - 1;
		if (a * a + b * b + c * c > 1) continue;
		level->addParticle(name, e->x + a * e->bbWidth / 4, e->bb.y0 + e->bbHeight / 2 + b * e->bbHeight / 4, e->z + c * e->bbWidth / 4, a, b + 0.2f, c);
	}
}

void Player::attack(Entity* entity) {
	int dmg = blow(inventory->getAttackDamage(entity));
	int push = 0;
	const ItemInstance* held = inventory->getSelected();
	const bool magic = held && !held->isNull() && held->isEnchanted() && held->id != JavaId::ENCHANTED_BOOK;
	if (magic) {
		const int type = entity->getEntityTypeId(), sharp = held->enchant(Enchant::SHARPNESS);
		float more = sharp ? 0.5f + 0.5f * sharp : 0;
		if (type == MobTypes::Zombie || type == MobTypes::Skeleton || type == MobTypes::PigZombie) more += 2.5f * held->enchant(Enchant::SMITE);
		if (type == MobTypes::Spider) more += 2.5f * held->enchant(Enchant::BANE);
		dmg += (int)(more + 0.5f);
		push = held->enchant(Enchant::KNOCKBACK);
	}
	// falling onto it: half as much again
	const bool crit = dmg > 0 && fallDistance > 0 && !onGround && !onLadder() && !isInWater() && !effect(MobEffect::BLINDNESS) && !vehicleId && !sprinting && entity->isMob();
	if (crit) dmg = dmg * 3 / 2;
    if (dmg > 0) {
		const int had = entity->isMob() ? ((Mob*)entity)->health : 0;
        const bool hit = entity->hurt(this, dmg);
		if (hit) {
			const float mid = entity->bb.y0 + entity->bbHeight * 0.5f;
			if (crit) { sparks(entity, "crit"); level->playSound(this, "entity.player.attack.crit", 1, 1); }
			if (magic) sparks(entity, "magicCrit");
			const int took = entity->isMob() ? had - ((Mob*)entity)->health : 0;
			if (took > 2) level->addParticles(PARTICLETYPE(damageIndicator), took / 2, entity->x, mid, entity->z, 0.1f, 0, 0.1f, 0.2f);
			if (!crit) { if (dmg > 4) level->playSound(this, "entity.player.attack.strong", 1, 1); else level->playSound(this, "entity.player.attack.weak", 1, 1); }
		}
		if (hit && magic) {
			if (const int fire = held->enchant(Enchant::FIRE_ASPECT)) if (entity->isMob() && !((Mob*)entity)->isFireImmune()) entity->setOnFire(fire * 4);
			if (push && entity->isMob()) {
				const float a = yRot * Mth::PI / 180;
				entity->xd -= Mth::sin(a) * 0.5f * push;
				entity->zd += Mth::cos(a) * 0.5f * push;
				entity->yd += 0.1f;
			}
		}
		if (hit && !crit && held && onGround && !sprinting && (held->id == 267 || held->id == 268 || held->id == 272 || held->id == 276 || held->id == 283)) {
			// a sword's swing catches whoever stands next to it
			const int edge = held->enchant(Enchant::SWEEPING), more = 1 + dmg * edge / (edge + 1);
			EntityList near = level->getEntities(this, entity->bb.grow(1, 0.25f, 1));
			for (unsigned i = 0; i < near.size(); ++i)
				if (near[i] != entity && near[i]->isMob() && near[i]->entityId != vehicleId && distanceTo(near[i]) < 3 && !(near[i]->getEntityTypeId() == MobTypes::Wolf && ((JavaMob*)near[i])->isTame())) near[i]->hurt(this, more);
			level->playSound(this, "entity.player.attack.sweep", 1, 1);
			const float yr = yRot * Mth::DEGRAD, sx = -Mth::sin(yr), sz = Mth::cos(yr);
			level->addParticle(PARTICLETYPE(sweepAttack), x + sx, bb.y0 + bbHeight * 0.5f, z + sz, 0, 0, 0);
		}
		foodData.addExhaustion(0.1f);
		if (hit && sprinting && entity->isMob()) {
			// a running hit throws them back further, and stops you
			const float a = yRot * Mth::PI / 180;
			entity->xd -= Mth::sin(a) * 0.5f;
			entity->zd += Mth::cos(a) * 0.5f;
			entity->yd += 0.1f;
			xd *= 0.6f; zd *= 0.6f;
			sprinting = false;
		}
        ItemInstance* item = inventory->getSelected();
        if (item != NULL && entity->isMob() && abilities.instabuild != true) {
            item->hurtEnemy((Mob*) entity);
            if (item->count <= 0) {
                //item->snap(this);
                inventory->clearSlot(inventory->selected);
            }
        }
    }
}

void Player::respawn() {
}

/*protected static*/
void Player::animateRespawn(Player* player, Level* level) {
    //for (int i = 0; i < 45; i++) {
    //    float angle = i * Mth::PI * 4.0f / 25.0f;
    //    float xo = Mth::cos(angle) * .7f;
    //    float zo = Mth::sin(angle) * .7f;
    //}
}

/*virtual*/
void Player::animateRespawn() {}

//void carriedChanged(ItemInstance carried) {
//}
ItemInstance* Player::getCarriedItem() {
	return inventory->getSelected();
}

void Player::remove() {
	invisible = true;
    super::remove();
}

//@Override
bool Player::isInWall() {
    return super::isInWall();
}

bool Player::hasResource( int id ) {
	return inventory->hasResource(id);
}

/**
    * This method is currently only relevant to client-side players. It will
    * try to load the messageId from the language file and display it to the
    * client.
    */
void Player::displayClientMessage(const std::string& messageId) {
}

Pos Player::getRespawnPosition() {
    return respawnPosition;
}

void Player::setRespawnPosition(const Pos& respawnPosition) { // @attn WARNING CHECK THIS THROUGH @fix @todo: rewrite
	if (respawnPosition.y < 0) {
		playerHasRespawnPosition = false;
	}
	else {
		playerHasRespawnPosition = true;
	}
	this->respawnPosition = respawnPosition;
}

bool Player::isPlayer() { return true; }

/*static*/
bool Player::isPlayer( Entity* e ) {
    return e && e->isPlayer();
}

Player* Player::asPlayer( Entity* e ) {
    return isPlayer(e)? (Player*) e : NULL;
}

void Player::openContainer(ChestTileEntity* container)
{
}

void Player::tileEntityDestroyed( int tileEntityId ) {

	//LOGI("TileEntityDestroyed, container: %p, %p\n", this, containerMenu);

	if (!containerMenu) return;

	//LOGI("TileEntityDestroyed, id: %d, %p, %d\n", this, tileEntityId, ((FurnaceMenu*)containerMenu)->furnaceTileEntityId);

	if (containerMenu->tileEntityDestroyedIsInvalid(tileEntityId))
		closeContainer();
}

bool Player::canUseCarriedItemWhileMoving() {
	ItemInstance* item = getCarriedItem();
	return item &&
		(	item->id == Item::bow->id
		||	item->getItem()->isFood());
}

void Player::handleEntityEvent( char id ) {
	if (id == EntityEvent::USE_ITEM_COMPLETE) {
		completeUsingItem();
	} else {
		super::handleEntityEvent(id);
	}
}

ItemInstance* Player::getSelectedItem() {
	return inventory->getSelected();
}

bool Player::hasRespawnPosition(){
	return playerHasRespawnPosition;
}

void Player::openTextEdit( TileEntity* tileEntity ) {
	// Do nothing on the server, this is a client thing :)
}

//
// Armor code. Move this out to an ArmorInventory
//
static ListTag* saveArmor(ItemInstance* armor) {
	ListTag* listTag = new ListTag();
	for (int i = 0; i < 4; ++i) {
		CompoundTag* tag = new CompoundTag();
		armor[i].save(tag);
		listTag->add(tag);
	}
	return listTag;
}

static void loadArmor(ItemInstance* armor, ListTag* listTag) {
	if (!listTag)
		return;

	const int count = Mth::Min(4, listTag->size());
	for (int i = 0; i < count; ++i) {
		Tag* tag = listTag->get(i);
		if (tag->getId() != Tag::TAG_Compound) continue;

		armor[i].load((CompoundTag*) tag);
	}
}

ItemInstance* Player::getArmor(int slot) {
	if (slot < 0 || slot >= NUM_ARMOR)
		return NULL;

	if (armor[slot].isNull())
		return NULL;

	return &armor[slot];
}

void Player::setArmor(int slot, const ItemInstance* item) {
	if (item == NULL)
		armor[slot].setNull();
	else {
		armor[slot] = *item;
	}
}

void Player::hurtArmor( int dmg ) {
	dmg = Mth::Max(1, dmg / 4);

	for (int i = 0; i < NUM_ARMOR; i++) {
		ItemInstance& item = armor[i];
		if (!ItemInstance::isArmorItem(&item))
			continue;

		item.hurt(dmg);
		if (item.count == 0) {
			item.setNull();
		}
	}
}

int Player::getArmorTypeHash() {
	return	(armor[0].id      ) +
			(armor[1].id <<  8) +
			(armor[2].id << 16) +
			(armor[3].id << 24);
}

int Player::getArmorValue() {
    int val = 0;

    for (int i = 0; i < NUM_ARMOR; i++) {
        ItemInstance& item = armor[i];
        if (!ItemInstance::isArmorItem(&item))
            continue;

        int baseProtection = ((ArmorItem*) item.getItem())->defense;
        val += baseProtection;
    }
    return val;
}

