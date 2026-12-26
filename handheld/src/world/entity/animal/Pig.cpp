#include "Pig.h"
#include "../player/Player.h"
#include "../player/Inventory.h"
#include "../../level/Level.h"
#include "../../../nbt/CompoundTag.h"

Pig::Pig( Level* level ) :	super(level), saddle(false), driven(false), rider(0), boost(0)
{
	entityRendererId = ER_PIG_RENDERER;

	textureName = "mob/pig.png";
	setSize(0.9f, 0.9f);

	//entityData.define(DATA_SADDLE_ID, (SynchedEntityData::TypeChar) 0);
}

int Pig::getEntityTypeId() const
{
	return MobTypes::Pig;
}

bool Pig::interact( Player* player )
{
	ItemInstance* held = player->inventory->getSelected();
	if (!saddle && held && held->id == 329 && !isBaby()) {
		saddle = true;
		if (!player->abilities.instabuild && --held->count <= 0) player->inventory->clearSlot(player->inventory->selected);
		level->playSound(this, "entity.pig.saddle", 0.5f, 1);
		return true;
	}
	if (saddle && !rider) { rider = player->entityId; driven = false; player->startRiding(this); return true; }
	return false;
}

void Pig::addAdditonalSaveData(CompoundTag* tag) { super::addAdditonalSaveData(tag); tag->putBoolean("Saddle", saddle); }
void Pig::readAdditionalSaveData(CompoundTag* tag) { super::readAdditionalSaveData(tag); saddle = tag->getBoolean("Saddle"); }

void Pig::steer(Player* player, float, float, bool) {
	const ItemInstance* held = player->inventory->getSelected();
	driven = held && held->id == 398;
}

void Pig::tick() {
	super::tick();
	if (rider) { Entity* r = level->getEntity(rider); if (r && r->isPlayer() && ((Player*)r)->vehicleId == entityId) ((Player*)r)->sitOn(this); }
}

void Pig::travel(float xa, float ya) {
	Player* p = rider ? (Player*)level->getEntity(rider) : NULL;
	if (!p || !p->isPlayer() || p->vehicleId != entityId) { rider = 0; super::travel(xa, ya); return; }
	if (!driven) { super::travel(0, 0); return; }
	yRot = yBodyRot = p->yRot; xRot = p->xRot * 0.5f;
	const float was = walkingSpeed;
	walkingSpeed = 0.1f * (boost > 0 ? 1.6f : 0.8f);
	if (boost > 0) --boost;
	if (horizontalCollision && onGround) yd = 0.42f;
	super::travel(0, 1);
	walkingSpeed = was;
}

const char* Pig::getAmbientSound()
{
	return "mob.pig";
}

std::string Pig::getHurtSound()
{
	return "mob.pig";
}

std::string Pig::getDeathSound()
{
	return "mob.pigdeath";
}

int Pig::getDeathLoot()
{
	//@fire
	//if (isOnFire())
	//	return Item::porkChop_cooked->id;
	return Item::porkChop_raw->id;
}

Animal* Pig::getBreedOffspring( Animal* target )
{
	return new Pig(level);
}

int Pig::getMaxHealth()
{
	return 10;
}
