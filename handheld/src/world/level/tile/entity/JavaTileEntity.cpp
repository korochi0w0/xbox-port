#include "JavaTileEntity.h"
#include "FurnaceTileEntity.h"
#include "../JavaTiles.h"
#include "../../Level.h"
#include "../../../Facing.h"
#include "../../../entity/MobFactory.h"
#include "../../../entity/item/ItemEntity.h"
#include "../../../entity/player/Player.h"
#include "../../../effect/MobEffect.h"
#include "../../../item/crafting/FurnaceRecipes.h"
#include "../../../../nbt/CompoundTag.h"

using namespace JavaId;

JavaTileEntity::JavaTileEntity(int tile): block(0), spin(0), oSpin(0), words(0) {
	type = TileEntityType::Java;
	rendererId = TR_DEFAULT_RENDERER;
	v[0] = v[1] = v[2] = v[3] = 0;
	if (tile) setTile(tile);
}

void JavaTileEntity::setTile(int t) {
	block = t;
	switch (t) {
		case DISPENSER: title = "Dispenser"; shown = 9; break;
		case DROPPER: title = "Dropper"; shown = 9; break;
		case HOPPER: title = "Item Hopper"; shown = 5; break;
		case SHULKER_BOX: title = "Shulker Box"; shown = 27; break;
		case BREWING_STAND: title = "Brewing Stand"; shown = 5; break;
		default: shown = 0;
	}
	if (t == SPAWNER || t == SKULL || t == BEACON || t == BANNER || t == WALL_BANNER || t == SHULKER_BOX) rendererId = TR_JAVA_RENDERER;
	if (t == ENDER_CHEST) rendererId = TR_CHEST_RENDERER;
	if (t == SPAWNER && !v[0]) { v[0] = MobTypes::Zombie; v[1] = 20; }
}

bool JavaTileEntity::holdsItems() const { return shown > 0; }

void JavaTileEntity::load(CompoundTag* tag) {
	ChestTileEntity::load(tag);
	setTile(tag->getInt("Block"));
	words = tag->contains("Words") ? ItemInstance::wordsId(tag->getString("Words")) : 0;
	v[0] = tag->getInt("V0"); v[1] = tag->getInt("V1"); v[2] = tag->getInt("V2"); v[3] = tag->getInt("V3");
}

bool JavaTileEntity::save(CompoundTag* tag) {
	if (!ChestTileEntity::save(tag)) return false;
	tag->putInt("Block", block);
	if (words) tag->putString("Words", ItemInstance::words(words));
	tag->putInt("V0", v[0]); tag->putInt("V1", v[1]); tag->putInt("V2", v[2]); tag->putInt("V3", v[3]);
	return true;
}

void JavaTileEntity::tick() {
	switch (block) {
		case SPAWNER: spawner(); break;
		case BREWING_STAND: if (!level->isClientSide) brewing(); break;
		case HOPPER: if (!level->isClientSide) hopper(); break;
		case BEACON: beacon(); break;
		case SHULKER_BOX: case ENDER_CHEST: lid(); break;
		case COMMAND_REPEAT: if (!level->isClientSide && (v[0] || v[2])) JavaBoxes::command(level, x, y, z); break;
	}
}

void JavaTileEntity::startOpen() {
	if (openCount++ == 0 && level && (block == SHULKER_BOX || block == ENDER_CHEST))
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, block == ENDER_CHEST ? "block.enderchest.open" : "block.shulker_box.open", 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
}

void JavaTileEntity::stopOpen() {
	if (openCount > 0 && --openCount == 0 && level && block == SHULKER_BOX)
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.shulker_box.close", 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
}

void JavaTileEntity::lid() {
	oOpenness = openness;
	openness = Mth::clamp(openness + (openCount > 0 ? 0.1f : -0.1f), 0.0f, 1.0f);
	if (block == ENDER_CHEST && openness < 0.5f && oOpenness >= 0.5f) level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.enderchest.close", 0.5f, level->random.nextFloat() * 0.1f + 0.9f);
}

void JavaBoxes::lid(Level* level, const ChestTileEntity* box, bool open) {
	if (box->carried && box->lidY < 0) return;
	TileEntity* te = box->carried ? level->getTileEntity(box->lidX, box->lidY, box->lidZ) : level->getTileEntity(box->x, box->y, box->z);
	if (!te || (te->type != TileEntityType::Chest && te->type != TileEntityType::Java)) return;
	ChestTileEntity* c = (ChestTileEntity*)te; ChestTileEntity* half = c->other();
	if (open) c->startOpen(); else c->stopOpen();
	if (half) { if (open) half->startOpen(); else half->stopOpen(); }
}

void JavaTileEntity::spawner() {
	if (!level->getNearestPlayer(x + 0.5f, y + 0.5f, z + 0.5f, 16)) return;
	const float px = x + level->random.nextFloat(), py = y + level->random.nextFloat(), pz = z + level->random.nextFloat();
	level->addParticle(PARTICLETYPE(smoke), px, py, pz, 0, 0, 0);
	level->addParticle(PARTICLETYPE(flame), px, py, pz, 0, 0, 0);
	oSpin = spin;
	spin += 1000.0f / (v[1] + 200.0f);
	if (level->isClientSide || --v[1] > 0) return;
	v[1] = 200 + level->random.nextInt(600);
	if (level->difficulty == 0) return;
	EntityList near;
	const AABB zone((float)x, (float)y, (float)z, x + 1.0f, y + 1.0f, z + 1.0f);
	if (level->getEntitiesOfType(v[0], zone.grow(4, 4, 4), near) >= 6) return;
	for (int i = 0; i < 4; ++i) {
		Mob* mob = MobFactory::CreateMob(v[0], level);
		if (!mob) return;
		Random& r = level->random;
		mob->moveTo(x + (r.nextFloat() - r.nextFloat()) * 4 + 0.5f, (float)(y + r.nextInt(3) - 1), z + (r.nextFloat() - r.nextFloat()) * 4 + 0.5f, r.nextFloat() * 360, 0);
		// room and darkness, but never mind what's under its feet
		const int xx = Mth::floor(mob->x), yy = Mth::floor(mob->bb.y0), zz = Mth::floor(mob->z);
		if (!level->isUnobstructed(mob->bb) || !level->getCubes(mob, mob->bb).empty() || level->containsAnyLiquid(mob->bb) || level->getRawBrightness(xx, yy, zz) > 7) { delete mob; continue; }
		level->addEntity(mob);
		for (int k = 0; k < 12; ++k) level->addParticle(PARTICLETYPE(flame), mob->x + r.nextFloat() - 0.5f, mob->y + r.nextFloat(), mob->z + r.nextFloat() - 0.5f, 0, 0, 0);
	}
}

enum { POTION = 373, BOTTLE = 374, SPLASH = 438, LINGERING = 441, GUNPOWDER = 289, BREATH = 437, POWDER = 377 };

/// What a bottle becomes, or false
static bool brewOne(ItemInstance& it, const ItemInstance& what, bool dry) {
	if (it.isNull() || (it.id != POTION && it.id != SPLASH && it.id != LINGERING)) return false;
	if (what.id == GUNPOWDER && it.id == POTION) { if (!dry) it.id = SPLASH; return true; }
	if (what.id == BREATH && it.id == SPLASH) { if (!dry) it.id = LINGERING; return true; }
	const int to = Potion::brew(it.getAuxValue(), what.id, what.getAuxValue());
	if (to < 0) return false;
	if (!dry) it.setAuxValue(to);
	return true;
}

void JavaTileEntity::brewing() {
	ItemInstance* what = getItem(3), *fuel = getItem(4);
	if (v[1] <= 0 && fuel && !fuel->isNull() && fuel->id == POWDER) { v[1] = 20; if (--fuel->count <= 0) clearSlot(4); setChanged(); }
	bool can = false;
	if (what && !what->isNull()) for (int i = 0; i < 3; ++i) { ItemInstance* b = getItem(i); if (b && brewOne(*b, *what, true)) can = true; }
	if (v[0] > 0) {
		if (!can || what->id != v[2]) { v[0] = 0; return; }
		if (--v[0] > 0) return;
		for (int i = 0; i < 3; ++i) if (ItemInstance* b = getItem(i)) brewOne(*b, *what, false);
		if (--what->count <= 0) clearSlot(3);
		level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.brewing_stand.brew", 1, 1);
		setChanged();
	} else if (can && v[1] > 0) {
		--v[1];
		v[0] = 400; v[2] = what->id;
		setChanged();
	}
	// shows its bottles
	int bits = 0;
	for (int i = 0; i < 3; ++i) { ItemInstance* b = getItem(i); if (b && !b->isNull()) bits |= 1 << i; }
	if (level->getData(x, y, z) != bits) { level->setData(x, y, z, bits); level->setTilesDirty(x, y, z, x, y, z); }
}

/// One item from a box into anything that takes them
static bool give(Level* level, ItemInstance& one, int x, int y, int z, int fromFace) {
	if (ChestTileEntity* box = JavaBoxes::at(level, x, y, z)) {
		JavaTileEntity* j = JavaBoxes::java(level, x, y, z);
		if (j && j->block == BREWING_STAND) {
			if (one.id == POWDER && fromFace != 1) return box->push(one, 4, 5);
			if (fromFace == 1) return Potion::isIngredient(one.id) && box->push(one, 3, 4);
			for (int i = 0; i < 3; ++i) if ((one.id == POTION || one.id == SPLASH || one.id == LINGERING) && (!box->getItem(i) || box->getItem(i)->isNull())) return box->push(one, i, i + 1);
			return false;
		}
		return JavaBoxes::push(box, one);
	}
	TileEntity* te = level->getTileEntity(x, y, z);
	if (!TileEntity::isType(te, TileEntityType::Furnace)) return false;
	FurnaceTileEntity* f = (FurnaceTileEntity*)te;
	const int slot = fromFace == 1 ? FurnaceTileEntity::SLOT_INGREDIENT : FurnaceTileEntity::SLOT_FUEL;
	if (slot == FurnaceTileEntity::SLOT_FUEL && !FurnaceTileEntity::isFuel(one)) return false;
	ItemInstance* there = f->getItem(slot);
	if (!there || there->isNull()) { ItemInstance copy(one); f->setItem(slot, &copy); one.count = 0; return true; }
	if (!ItemInstance::isStackable(there, &one) || there->count >= there->getMaxStackSize()) return false;
	++there->count; one.count = 0;
	return true;
}

void JavaTileEntity::hopper() {
	if (v[0] > 0) { --v[0]; return; }
	const int data = level->getData(x, y, z);
	if (data & 8) return; // switched off
	bool moved = false;
	// out
	const int f = data & 7;
	for (int i = 0; i < 5 && !moved; ++i) {
		ItemInstance* it = getItem(i);
		if (!it || it->isNull()) continue;
		ItemInstance one(*it); one.count = 1;
		if (give(level, one, x + Facing::STEP_X[f], y + Facing::STEP_Y[f], z + Facing::STEP_Z[f], f ^ 1)) { if (--it->count <= 0) clearSlot(i); moved = true; }
	}
	// in, from above
	if (ChestTileEntity* box = JavaBoxes::at(level, x, y + 1, z)) {
		JavaTileEntity* j = JavaBoxes::java(level, x, y + 1, z);
		ChestTileEntity* halves[2] = { box, box->other() };
		if (halves[1] && !box->isFirst()) std::swap(halves[0], halves[1]);
		for (int h = 0; h < 2 && halves[h] && !moved; ++h)
		for (int i = 0, n = j && j->block == BREWING_STAND ? 3 : box->shown; i < n; ++i) {
			ItemInstance* it = halves[h]->getItem(i);
			if (!it || it->isNull()) continue;
			ItemInstance one(*it); one.count = 1;
			if (push(one)) { if (--it->count <= 0) halves[h]->clearSlot(i); halves[h]->setChanged(); moved = true; break; }
		}
	} else if (TileEntity::isType(level->getTileEntity(x, y + 1, z), TileEntityType::Furnace)) {
		FurnaceTileEntity* fu = (FurnaceTileEntity*)level->getTileEntity(x, y + 1, z);
		ItemInstance* it = fu->getItem(FurnaceTileEntity::SLOT_RESULT);
		if (it && !it->isNull()) { ItemInstance one(*it); one.count = 1; if (push(one)) { if (--it->count <= 0) it->setNull(); moved = true; } }
	} else {
		EntityList& near = level->getEntities(NULL, AABB((float)x, y + 0.6f, (float)z, x + 1.0f, y + 1.8f, z + 1.0f));
		for (unsigned i = 0; i < near.size(); ++i) {
			if (!near[i]->isItemEntity() || near[i]->removed) continue;
			ItemInstance& it = ((ItemEntity*)near[i])->item;
			if (push(it)) { moved = true; if (it.count <= 0) near[i]->remove(); break; }
		}
	}
	if (moved) { v[0] = 8; setChanged(); }
}

void JavaTileEntity::beacon() {
	oSpin = spin; spin += 1;
	if (level->getTime() % 80 != 0) return;
	int levels = 0;
	for (int l = 1; l <= 4; ++l) {
		bool whole = true;
		for (int dx = -l; dx <= l && whole; ++dx) for (int dz = -l; dz <= l && whole; ++dz) {
			const int t = level->getTile(x + dx, y - l, z + dz);
			whole = t == 41 || t == 42 || t == 57 || t == EMERALD_BLOCK;
		}
		if (!whole) break;
		levels = l;
	}
	for (int yy = y + 1; yy < 128 && levels; ++yy) if (Tile::lightBlock[level->getTile(x, yy, z)] > 14) levels = 0;
	v[0] = levels;
	if (!levels || level->isClientSide) return;
	static const unsigned char FX[] = { MobEffect::SPEED, MobEffect::HASTE, MobEffect::RESISTANCE, MobEffect::JUMP, MobEffect::STRENGTH, MobEffect::REGENERATION }, NEEDS[] = { 1, 1, 2, 2, 3, 4 };
	const int k = v[1] % 6;
	for (unsigned i = 0; i < level->players.size(); ++i) {
		Player* p = level->players[i];
		const float dx = p->x - x, dz = p->z - z, r = levels * 10.0f + 10;
		if (NEEDS[k] <= levels && dx * dx + dz * dz < r * r) p->addEffect(FX[k], 180 + levels * 40, levels == 4 && k < 5 ? 2 : 1);
	}
}

bool JavaBoxes::push(ChestTileEntity* box, ItemInstance& item) {
	ChestTileEntity* half = box->other();
	if (!half) return box->push(item);
	const bool a = (box->isFirst() ? box : half)->push(item);
	return (item.count > 0 && (box->isFirst() ? half : box)->push(item)) || a;
}

ChestTileEntity* JavaBoxes::at(Level* level, int x, int y, int z) {
	TileEntity* te = level->getTileEntity(x, y, z);
	if (TileEntity::isType(te, TileEntityType::Chest)) return (ChestTileEntity*)te;
	if (TileEntity::isType(te, TileEntityType::Java) && ((JavaTileEntity*)te)->holdsItems()) return (ChestTileEntity*)te;
	return NULL;
}

JavaTileEntity* JavaBoxes::java(Level* level, int x, int y, int z) {
	TileEntity* te = level->getTileEntity(x, y, z);
	return TileEntity::isType(te, TileEntityType::Java) ? (JavaTileEntity*)te : NULL;
}

int JavaBoxes::fullness(Level* level, int x, int y, int z) {
	Container* c = at(level, x, y, z);
	int n = c ? ((ChestTileEntity*)c)->shown : 3;
	if (!c && TileEntity::isType(level->getTileEntity(x, y, z), TileEntityType::Furnace)) c = (FurnaceTileEntity*)level->getTileEntity(x, y, z);
	if (!c) {
		JavaTileEntity* j = java(level, x, y, z);
		if (j && j->block == JUKEBOX) return j->v[0] ? j->v[0] - RECORD_13 + 1 : 0;
		const int t = level->getTile(x, y, z), d = level->getData(x, y, z);
		if (t == CAKE) return (7 - d) * 2;
		if (t == CAULDRON) return d & 3;
		return -1;
	}
	float sum = 0; bool any = false;
	ChestTileEntity* box = at(level, x, y, z); Container* half = box ? box->other() : NULL;
	for (int i = 0; i < n; ++i) { ItemInstance* it = c->getItem(i); if (it && !it->isNull()) { any = true; sum += (float)it->count / it->getMaxStackSize(); } }
	if (half) { for (int i = 0; i < n; ++i) { ItemInstance* it = half->getItem(i); if (it && !it->isNull()) { any = true; sum += (float)it->count / it->getMaxStackSize(); } } n *= 2; }
	return Mth::floor(sum / n * 14) + (any ? 1 : 0);
}
