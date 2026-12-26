#include "MoreThings.h"
#include <cmath>
#include "player/Player.h"
#include "player/Inventory.h"
#include "item/ItemEntity.h"
#include "../Direction.h"
#include "../item/ArmorItem.h"
#include "../level/Level.h"
#include "../level/tile/Tile.h"
#include "../../nbt/CompoundTag.h"
#include "../../util/Mth.h"

static void keep(CompoundTag* tag, const char* name, const ItemInstance& it) {
	if (it.isNull()) return;
	CompoundTag* t = new CompoundTag();
	ItemInstance(it).save(t);
	tag->put(name, t);
}
static void take(CompoundTag* tag, const char* name, ItemInstance& it) {
	it.setNull();
	if (tag->contains(name)) it.load(tag->getCompound(name));
	if (!it.isNull() && !Item::items[it.id]) it.setNull();
}
static void spend(Player* p, ItemInstance* held) { if (!p->abilities.instabuild && --held->count <= 0) p->inventory->clearSlot(p->inventory->selected); }

//
// item frame
//
ItemFrame::ItemFrame(Level* level): super(level), turn(0) { entityRendererId = ER_MORE_RENDERER; item.setNull(); xTile = yTile = zTile = 0; }
ItemFrame::ItemFrame(Level* level, int x, int y, int z, int dir): super(level, x, y, z, dir), turn(0) { entityRendererId = ER_MORE_RENDERER; item.setNull(); setDir(dir); }

void ItemFrame::dropItem() {
	spawnAtLocation(389, 1);
	if (!item.isNull()) spawnAtLocation(new ItemInstance(item), 0);
	item.setNull();
}

bool ItemFrame::interact(Player* player) {
	ItemInstance* held = player->inventory->getSelected();
	if (item.isNull()) {
		if (!held || held->isNull()) return true;
		item = *held; item.count = 1; turn = 0;
		spend(player, held);
		level->playSound(this, "entity.itemframe.add_item", 1, 1);
	} else {
		turn = (turn + 1) & 7;
		level->playSound(this, "entity.itemframe.rotate_item", 1, 1);
	}
	return true;
}

bool ItemFrame::hurt(Entity* source, int dmg) {
	if (item.isNull()) { level->playSound(this, "entity.itemframe.break", 1, 1); return super::hurt(source, dmg); }
	if (!(source && source->isPlayer() && ((Player*)source)->abilities.instabuild)) spawnAtLocation(new ItemInstance(item), 0);
	item.setNull();
	level->playSound(this, "entity.itemframe.remove_item", 1, 1);
	return true;
}

void ItemFrame::addAdditonalSaveData(CompoundTag* tag) { super::addAdditonalSaveData(tag); keep(tag, "Item", item); tag->putInt("Turn", turn); }
void ItemFrame::readAdditionalSaveData(CompoundTag* tag) { super::readAdditionalSaveData(tag); take(tag, "Item", item); turn = tag->getInt("Turn") & 7; }

//
// armor stand
//
ArmorStand::ArmorStand(Level* level): super(level), hitAt(-100) {
	entityRendererId = ER_MORE_RENDERER;
	setSize(0.5f, 1.975f);
	heightOffset = 0;
	blocksBuilding = true;
	for (int i = 0; i < 4; ++i) gear[i].setNull();
}

void ArmorStand::tick() {
	super::tick();
	xo = x; yo = y; zo = z;
	yd -= 0.04f;
	move(xd, yd, zd);
	xd *= 0.6f; zd *= 0.6f; yd *= 0.98f;
	if (onGround) yd = 0;
}

bool ArmorStand::interact(Player* player) {
	ItemInstance* held = player->inventory->getSelected();
	const bool empty = !held || held->isNull();
	int slot = -1;
	if (!empty) {
		if (ItemInstance::isArmorItem(held)) slot = ((ArmorItem*)held->getItem())->slot;
		else if (held->id == 397 || held->id == 86) slot = 0;
		else if (held->id == 443) slot = 1;
		else return true;
	} else { // what is looked at, else whatever it wears
		const float dx = x - player->x, dz = z - player->z, h = player->y - tanf(player->xRot * Mth::DEGRAD) * Mth::sqrt(dx * dx + dz * dz) - bb.y0;
		slot = h > 1.5f ? 0 : h > 0.85f ? 1 : h > 0.4f ? 2 : 3;
		for (int i = 0; i < 4 && gear[slot].isNull(); ++i) slot = (slot + 1) & 3;
		if (gear[slot].isNull()) return true;
	}
	ItemInstance was = gear[slot];
	if (empty) gear[slot].setNull();
	else { gear[slot] = *held; gear[slot].count = 1; spend(player, held); }
	if (!was.isNull()) {
		if (!player->inventory->getSelected()) player->inventory->setItem(Inventory::MAX_SELECTION_SIZE + player->inventory->selected, &was);
		else if (!player->inventory->add(&was)) spawnAtLocation(new ItemInstance(was), 1);
	}
	level->playSound(this, "item.armor.equip_generic", 1, 1);
	return true;
}

bool ArmorStand::hurt(Entity* source, int dmg) {
	if (removed) return false;
	const bool creative = source && source->isPlayer() && ((Player*)source)->abilities.instabuild;
	if (!creative && tickCount - hitAt > 10 && dmg < 20) { hitAt = tickCount; level->playSound(this, "entity.armorstand.hit", 0.3f, 1); return true; }
	level->playSound(this, "entity.armorstand.break", 1, 1);
	if (!creative) spawnAtLocation(416, 1);
	for (int i = 0; i < 4; ++i) if (!gear[i].isNull()) spawnAtLocation(new ItemInstance(gear[i]), 1);
	remove();
	return true;
}

static const char* const GEAR[4] = { "Head", "Chest", "Legs", "Feet" };
void ArmorStand::addAdditonalSaveData(CompoundTag* tag) { for (int i = 0; i < 4; ++i) keep(tag, GEAR[i], gear[i]); }
void ArmorStand::readAdditionalSaveData(CompoundTag* tag) { for (int i = 0; i < 4; ++i) take(tag, GEAR[i], gear[i]); }

//
// leads
//
LeashKnot::LeashKnot(Level* level): super(level) { entityRendererId = ER_MORE_RENDERER; setSize(0.375f, 0.5f); heightOffset = 0; }

LeashKnot* LeashKnot::at(Level* level, int x, int y, int z, bool make) {
	EntityList near;
	level->getEntitiesOfType(EntityTypes::IdLeashKnot, AABB((float)x, (float)y, (float)z, x + 1.0f, y + 1.0f, z + 1.0f), near);
	if (!near.empty()) return (LeashKnot*)near[0];
	const int t = level->getTile(x, y, z);
	if (!make || !t || Tile::tiles[t]->getRenderShape() != Tile::SHAPE_FENCE) return NULL;
	LeashKnot* k = new LeashKnot(level);
	k->moveTo(x + 0.5f, y + 0.25f, z + 0.5f, 0, 0);
	level->addEntity(k);
	level->playSound(k, "entity.leashknot.place", 1, 1);
	return k;
}

bool LeashKnot::tie(Player* player, Level* level, int x, int y, int z) {
	EntityList& in = level->getEntities(player, player->bb.grow(8, 6, 8));
	std::vector<Mob*> led;
	for (unsigned i = 0; i < in.size(); ++i) if (in[i]->isMob() && ((Mob*)in[i])->leash == player->entityId) led.push_back((Mob*)in[i]);
	if (led.empty()) return false;
	LeashKnot* k = at(level, x, y, z);
	if (!k) return false;
	for (unsigned i = 0; i < led.size(); ++i) led[i]->leash = k->entityId;
	return true;
}

void LeashKnot::tick() {
	super::tick();
	if (tickCount % 40) return;
	const int t = level->getTile(Mth::floor(x), Mth::floor(y), Mth::floor(z));
	if (!t || Tile::tiles[t]->getRenderShape() != Tile::SHAPE_FENCE) letGo();
}

bool LeashKnot::interact(Player* player) {
	if (!tie(player, level, Mth::floor(x), Mth::floor(y), Mth::floor(z))) letGo();
	return true;
}

void LeashKnot::letGo() {
	EntityList in = level->getEntities(this, bb.grow(12, 12, 12));
	for (unsigned i = 0; i < in.size(); ++i) if (in[i]->isMob() && ((Mob*)in[i])->leash == entityId) ((Mob*)in[i])->unleash(true);
	level->playSound(this, "entity.leashknot.break", 1, 1);
	remove();
}

/// Kept apart from Mob's other work: only for the few that are on a lead
void Mob::tickLeash() {
	if (level->isClientSide) return;
	if (!leash) { // just loaded: find the other end again
		if (tickCount < 20) return;
		if (leashY >= 0) { if (LeashKnot* k = LeashKnot::at(level, leashX, leashY, leashZ)) leash = k->entityId; }
		else if (Player* p = level->getNearestPlayer(x, y, z, 10)) leash = p->entityId;
		leashLost = false;
		if (!leash) { spawnAtLocation(420, 1); return; }
	}
	Entity* e = level->getEntity(leash);
	if (!e || e->removed) { unleash(true); return; }
	const float dx = e->x - x, dy = e->y - e->heightOffset - bb.y0, dz = e->z - z, d = Mth::sqrt(dx * dx + dy * dy + dz * dz);
	if (d > 12) { unleash(true); return; }
	if (d > 4) {
		const float pull = d > 6 ? 0.12f : 0.05f;
		xd += dx / d * pull; zd += dz / d * pull;
		if (d > 6) yd += dy > 1 ? 0.08f : 0;
		if (horizontalCollision && onGround) yd = 0.42f;
		if (dy > 0) fallDistance = 0;
	}
}

void Mob::unleash(bool drop) {
	if (!leash) return;
	leash = 0;
	if (drop) spawnAtLocation(420, 1);
}

//
// fireworks
//
const int Firework::COLOR[16] = { 0xF0F0F0, 0xEB8844, 0xC354CD, 0x6689D3, 0xDECF2A, 0x41CD34, 0xD88198, 0x434343, 0xABABAB, 0x287697, 0x7B2FBE, 0x253192, 0x51301A, 0x3B511A, 0xB3312C, 0x1E1B1B };

Firework::Firework(Level* level): super(level), aux(1), life(0), lasts(20), owner(0) { entityRendererId = ER_MORE_RENDERER; setSize(0.25f, 0.25f); heightOffset = 0; }

void Firework::set(int aux_, Entity* pulls) {
	aux = aux_;
	owner = pulls ? pulls->entityId : 0;
	lasts = 10 * (1 + (aux & 3)) + level->random.nextInt(6) + level->random.nextInt(7);
	xd = level->random.nextFloat() * 0.002f - 0.001f; zd = level->random.nextFloat() * 0.002f - 0.001f; yd = 0.05f;
}

void Firework::tick() {
	super::tick();
	xo = x; yo = y; zo = z;
	Entity* who = owner ? level->getEntity(owner) : NULL;
	if (who) {
		if (who->isPlayer() && ((Player*)who)->gliding) {
			Player* p = (Player*)who;
			const float c = Mth::cos(p->xRot * Mth::DEGRAD), lx = -Mth::sin(p->yRot * Mth::DEGRAD) * c, ly = -Mth::sin(p->xRot * Mth::DEGRAD), lz = Mth::cos(p->yRot * Mth::DEGRAD) * c;
			p->xd += lx * 0.1f + (lx * 1.5f - p->xd) * 0.5f;
			p->yd += ly * 0.1f + (ly * 1.5f - p->yd) * 0.5f;
			p->zd += lz * 0.1f + (lz * 1.5f - p->zd) * 0.5f;
		}
		setPos(who->x, who->bb.y0, who->z);
	} else {
		xd *= 1.15f; zd *= 1.15f; yd += 0.04f;
		move(xd, yd, zd);
	}
	if (life == 0) level->playSound(this, "entity.firework.launch", 3, 1);
	if (life % 2 == 0) level->addParticle(PARTICLETYPE(spark), x, y - 0.3f, z, level->random.nextGaussian() * 0.05f, -yd * 0.5f, level->random.nextGaussian() * 0.05f, 0xFFFFFF);
	if (++life > lasts) { burst(); remove(); }
}

void Firework::burst() {
	const int star = (aux >> 2) - 1;
	if (star < 0) return;
	const int c = COLOR[star & 15], shape = star >> 4 & 7;
	level->playSound(this, shape == 1 ? "entity.firework.large_blast" : "entity.firework.blast", 20, 0.95f + level->random.nextFloat() * 0.1f);
	if (shape == 4) level->playSound(this, "entity.firework.twinkle", 20, 1);
	#define SPARK(a, b, d) level->addParticle(PARTICLETYPE(spark), x, y, z, (a), (b), (d), c | (shape == 4 ? 1 << 25 : 0))
	level->addParticle(PARTICLETYPE(flash), x, y, z, 0, 0, 0, c);
	if (shape == 2 || shape == 3) { // a star and a creeper's face, flat towards the south
		static const signed char CREEPER[][2] = { { -3, 2 }, { -2, 2 }, { 2, 2 }, { 3, 2 }, { -3, 1 }, { -2, 1 }, { 2, 1 }, { 3, 1 }, { 0, 0 }, { -1, 0 }, { 1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, -2 }, { 1, -2 }, { -2, -1 }, { 2, -1 }, { -2, -2 }, { 2, -2 } };
		if (shape == 3) for (unsigned i = 0; i < sizeof(CREEPER) / 2; ++i) { SPARK(CREEPER[i][0] * 0.1f, CREEPER[i][1] * 0.1f, 0.01f); SPARK(CREEPER[i][0] * 0.1f + 0.03f, CREEPER[i][1] * 0.1f, -0.01f); }
		else for (int i = 0; i < 60; ++i) {
			const float at = i / 6.0f, f = at - (int)at; const int k = (int)at;
			const float a0 = k * Mth::PI / 5, a1 = (k + 1) * Mth::PI / 5, r0 = k & 1 ? 0.16f : 0.4f, r1 = k & 1 ? 0.4f : 0.16f;
			SPARK((Mth::sin(a0) * r0) * (1 - f) + Mth::sin(a1) * r1 * f, (Mth::cos(a0) * r0) * (1 - f) + Mth::cos(a1) * r1 * f, 0);
		}
	} else {
		const int n = shape == 1 ? 130 : 70; const float speed = shape == 1 ? 0.45f : 0.25f;
		for (int i = 0; i < n; ++i) {
			const float up = 1 - 2 * (i + 0.5f) / n, r = Mth::sqrt(1 - up * up), a = i * 2.39996f, s = shape == 4 ? speed * (0.3f + level->random.nextFloat()) : speed;
			SPARK(Mth::cos(a) * r * s, up * s + (shape == 4 ? 0.1f : 0), Mth::sin(a) * r * s);
		}
	}
	#undef SPARK
	if (owner) if (Entity* e = level->getEntity(owner)) e->hurt(NULL, 7);
	EntityList near = level->getEntities(this, bb.grow(5, 5, 5));
	for (unsigned i = 0; i < near.size(); ++i) if (near[i]->isMob() && near[i]->entityId != owner && near[i]->distanceToSqr(this) < 25) near[i]->hurt(this, 7);
}

void Firework::addAdditonalSaveData(CompoundTag* tag) { tag->putInt("Aux", aux); tag->putInt("Life", life); tag->putInt("Lasts", lasts); }
void Firework::readAdditionalSaveData(CompoundTag* tag) { aux = tag->getInt("Aux"); life = tag->getInt("Life"); lasts = tag->getInt("Lasts"); }
