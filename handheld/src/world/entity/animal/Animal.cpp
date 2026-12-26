#include "Animal.h"
#include "../../level/Level.h"
#include "../../level/tile/Tile.h"

#include "../../../nbt/CompoundTag.h"
#include "../JavaMobs.h"
#include "../MobFactory.h"
#include "../ExperienceOrb.h"
#include "../player/Inventory.h"


Animal::Animal( Level* level )
:	super(level),
	inLove(0), partner(0), together(0)
{
	//entityData.define(DATA_AGE_ID, (SynchedEntityData::TypeInt)0);
}

bool Animal::hurt( Entity* source, int dmg )
{
	fleeTime = 3 * SharedConstants::TicksPerSecond;
	attackTargetId = 0;
	inLove = 0;
	return super::hurt(source, dmg);
}

bool Animal::canSpawn()
{
	int xt = Mth::floor(x);
	int yt = Mth::floor(bb.y0);
	int zt = Mth::floor(z);
	return level->getTile(xt, yt - 1, zt) == ((Tile*)Tile::grass)->id && level->getRawBrightness(xt, yt, zt) > 8 && super::canSpawn();
}

bool Animal::isFood(int id, int aux) const {
	switch (getEntityTypeId()) {
		case MobTypes::Cow: case MobTypes::Sheep: case MobTypes::Mooshroom: return id == 296;
		case MobTypes::Pig: return id == 391 || id == 392 || id == 434;
		case MobTypes::Chicken: return id == 295 || id == 361 || id == 362 || id == 435;
		case MobTypes::Wolf: return id == 319 || id == 320 || (id >= 363 && id <= 367) || id == 423 || id == 424 || id == 411 || id == 412;
		case MobTypes::Ocelot: return id == 349 && aux < 2;
		case MobTypes::Rabbit: return id == 391 || id == 396 || id == 37;
		case MobTypes::Horse: case MobTypes::Donkey: return id == 396 || id == 322;
		case MobTypes::Llama: return id == 170;
	}
	return false;
}

bool Animal::feed(Player* player) {
	ItemInstance* held = player->inventory->getSelected();
	if (!held || held->isNull() || !isFood(held->id, held->getAuxValue())) return false;
	const MobKind* kind = MobKind::get(getEntityTypeId());
	if (kind) {
		JavaMob* m = (JavaMob*)this;
		if ((kind->flags & (MobKind::TAMES | MobKind::RIDDEN)) && !m->isTame()) return false;
		if (m->isEntityType(MobTypes::Wolf) && health < getMaxHealth()) return false;
	}
	if (isBaby()) setAge(getAge() - getAge() / 10); // grows up a tenth sooner
	else if (getAge() == 0 && inLove == 0) inLove = 600;
	else return true;
	if (!player->abilities.instabuild && --held->count <= 0) player->inventory->clearSlot(player->inventory->selected);
	for (int i = 0; i < 7; ++i)
		level->addParticle(PARTICLETYPE(heart), x + (random.nextFloat() - 0.5f) * bbWidth * 2, bb.y0 + 0.5f + random.nextFloat() * bbHeight, z + (random.nextFloat() - 0.5f) * bbWidth * 2, 0, 0, 0);
	return true;
}

void Animal::aiStep() {
	super::aiStep();
	if (level->isClientSide || inLove <= 0) return;
	--inLove;
	if (inLove % 10 == 0) level->addParticle(PARTICLETYPE(heart), x + (random.nextFloat() - 0.5f) * bbWidth * 2, bb.y0 + 0.5f + random.nextFloat() * bbHeight, z + (random.nextFloat() - 0.5f) * bbWidth * 2, 0, 0, 0);
	if (inLove % 5) return;
	EntityList near;
	level->getEntitiesOfType(getEntityTypeId(), bb.grow(8, 4, 8), near);
	Animal* mate = NULL;
	float best = 100;
	for (unsigned i = 0; i < near.size(); ++i) {
		Animal* a = (Animal*)near[i];
		if (a == this || a->inLove <= 0 || !a->isAlive()) continue;
		const float d = distanceTo(a);
		if (d < best) { best = d; mate = a; }
	}
	if (!mate) { together = 0; return; }
	if (best > 2) { Path p; level->findPath(&p, this, mate, 16, false, false); setPath(p); return; }
	if (++together < 6 || entityId > mate->entityId) return; // one of the two has it
	Animal* baby = (Animal*)MobFactory::CreateMob(getEntityTypeId(), level);
	if (!baby) return;
	baby->setAge(-24000);
	baby->moveTo(x, bb.y0, z, yRot, 0);
	if (const MobKind* kind = MobKind::get(getEntityTypeId())) {
		((JavaMob*)baby)->setVariant(((JavaMob*)(random.nextBoolean() ? this : mate))->variant);
		if (kind->flags & MobKind::TAMES) ((JavaMob*)baby)->setTame(true);
	}
	level->addEntity(baby);
	setAge(6000); mate->setAge(6000);
	inLove = mate->inLove = together = mate->together = 0;
	ExperienceOrb::spawn(level, x, y, z, 1 + random.nextInt(7));
}

int Animal::getAmbientSoundInterval()
{
	return 12 * SharedConstants::TicksPerSecond;
}

float Animal::getWalkTargetValue( int x, int y, int z )
{
	if (level->getTile(x, y - 1, z) == ((Tile*)Tile::grass)->id) return 10;
	return level->getBrightness(x, y, z) - 0.5f;
}

Entity* Animal::findAttackTarget()
{
	return NULL;

	//if (fleeTime > 0)
	//	return NULL;

	//int inLove = -1;

	//float r = 8;
	//if (inLove > 0) {
	//	EntityList others;
	//	level->getEntitiesOfType(getEntityTypeId(), bb.expand(r, r, r), others);
	//	for (unsigned int i = 0; i < others.size(); i++) {
	//		Animal* p = (Animal*) others[i];
	//		if (p != this && p->inLove > 0) {
	//			return p;
	//		}
	//	}
	//} else {
	//	/*			if (getAge() == 0) {
	//	List<Entity> players = level.getEntitiesOfClass(Player.class, bb.expand(r, r, r));
	//	for (int i = 0; i < players.size(); i++) {
	//	Player p = (Player) players.get(i);
	//	if (p.getSelectedItem() != null && this.isFood(p.getSelectedItem())) {
	//	return p;
	//	}
	//	}
	//	} else if (getAge() > 0) {
	//	EntityList others;
	//	level->getEntitiesOfType(getEntityTypeId(), bb.expand(r, r, r), others);
	//	for (unsigned int i = 0; i < others.size(); i++) {
	//	Animal* p = (Animal*) others[i];
	//	if (p != this && p->getAge() < 0) {
	//	return p;
	//	}
	//	}
	//	}
	//	*/
	//}
	//return NULL;
}

bool Animal::removeWhenFarAway()
{
	return false;
}

int Animal::getCreatureBaseType() const {
	return MobTypes::BaseCreature;
}
