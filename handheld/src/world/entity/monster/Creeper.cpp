#include "Creeper.h"
#include "../Entity.h"
#include "../../item/Item.h"
#include "../../level/Level.h"
#include "../player/Player.h"
#include "../player/Inventory.h"
#include "../../../nbt/CompoundTag.h"

Creeper::Creeper( Level* level )
:	super(level),
	swell(0),
	oldSwell(0),
	swellDir(-1),
	ignited(false)
{
	entityRendererId = ER_CREEPER_RENDERER;
	this->textureName = "mob/creeper.png";

	entityData.define(DATA_SWELL_DIR, (SynchedEntityData::TypeChar) -1);
}

int Creeper::getMaxHealth() {
	return 20;
}

void Creeper::tick() {
	oldSwell = swell;
	if (level->isClientSide) {
		int swellDir = getSwellDir();
		if (swellDir > 0 && swell == 0) {
			level->playSound(this, "random.fuse", 1, 0.5f);
		}
		swell += swellDir;
		if (swell < 0) swell = 0;
		if (swell >= MAX_SWELL) swell = MAX_SWELL;
	}
	super::tick();

	if (ignited && !level->isClientSide && isAlive()) {
		setSwellDir(1);
		if (++swell >= MAX_SWELL) burst();
		return;
	}

	if (!level->isClientSide && attackTargetId == 0) {
		if (swell > 0) {
			setSwellDir(-1);
			swell--;
			if (swell < 0) {
				swell = 0;
			}
		}
	}
}

void Creeper::burst() {
	level->explode(this, x, y, z, 2.4f);
	remove();
}

bool Creeper::interact(Player* player) {
	ItemInstance* held = player->inventory->getSelected();
	if (!held || held->id != Item::flintAndSteel->id) return super::interact(player);
	level->playSound(this, "fire.ignite", 1, random.nextFloat() * 0.4f + 0.8f);
	player->swing();
	if (!level->isClientSide && !ignited) {
		ignited = true;
		level->playSound(this, "random.fuse", 1, 0.5f);
		if (!player->abilities.instabuild) held->hurt(1);
		if (held->count <= 0) player->inventory->clearSlot(player->inventory->selected);
	}
	return true;
}

void Creeper::addAdditonalSaveData(CompoundTag* tag) { super::addAdditonalSaveData(tag); if (ignited) tag->putInt("ignited", 1); }
void Creeper::readAdditionalSaveData(CompoundTag* tag) { super::readAdditionalSaveData(tag); ignited = tag->contains("ignited"); }

float Creeper::getSwelling( float a ) {
	return (oldSwell + (swell - oldSwell) * a) / (MAX_SWELL - 2);
}

int Creeper::getEntityTypeId() const {
	return MobTypes::Creeper;
}

int Creeper::getDeathLoot() {
	return Item::sulphur->id;
}

void Creeper::checkCantSeeTarget( Entity* target, float d ) {
	if (level->isClientSide || ignited) return;
	if (swell > 0) {
		setSwellDir(-1);
		swell--;
		if (swell < 0) {
			swell = 0;
		}
	}
}

std::string Creeper::getHurtSound() {
	return "mob.creeper";
}

std::string Creeper::getDeathSound() {
	return "mob.creeperdeath";
}

void Creeper::checkHurtTarget( Entity* target, float d ) {
	if (level->isClientSide) return;
	if (ignited) { holdGround = true; return; }
	const int swellDir = getSwellDir();
	if ((swellDir <= 0 && d < 3) || (swellDir > 0 && d < 7)) {
		if (swell == 0) {
			level->playSound(this, "random.fuse", 1, 0.5f);
		}
		setSwellDir(1);

		if (++swell >= MAX_SWELL) {
			burst();
		}
		holdGround = true;
	} else {
		setSwellDir(-1);
		if (--swell < 0)
			swell = 0;
	}
}

int Creeper::getSwellDir() {
	return (int) entityData.getByte(DATA_SWELL_DIR);
}

void Creeper::setSwellDir( int dir ) {
	entityData.set(DATA_SWELL_DIR, (SynchedEntityData::TypeChar) dir);
}

//@todo
//void die(DamageSource* source) {
//    super::die(source);

//    if (source.getEntity() instanceof Skeleton) {
//        spawnAtLocation(Item::record_01->id + random.nextInt(2), 1);
//    }
//}
