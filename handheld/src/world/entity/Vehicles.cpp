#include "Vehicles.h"
#include "../level/Commands.h"
#include "ExperienceOrb.h"
#include "item/PrimedTnt.h"
#include "item/ItemEntity.h"
#include "player/Player.h"
#include "player/Inventory.h"
#include "../item/Item.h"
#include "../item/ItemInstance.h"
#include "../item/enchantment/Enchant.h"
#include "../level/Level.h"
#include "../level/material/Material.h"
#include "../level/tile/Tile.h"
#include "../level/tile/entity/ChestTileEntity.h"
#include "../phys/HitResult.h"
#include "../../nbt/CompoundTag.h"
#include "../../nbt/ListTag.h"

Player* Vehicle::driver() {
	if (!rider) return NULL;
	Entity* e = level->getEntity(rider);
	if (e && e->isPlayer() && ((Player*)e)->vehicleId == entityId) return (Player*)e;
	rider = 0;
	return NULL;
}

bool Vehicle::interact(Player* player) {
	if (driver()) return true;
	rider = player->entityId;
	player->startRiding(this);
	return true;
}

bool Vehicle::hurt(Entity* source, int dmg) {
	if (level->isClientSide || removed) return true;
	hurtTicks = 10;
	damage += dmg * 10;
	const bool creative = source && source->isPlayer() && ((Player*)source)->abilities.instabuild;
	if (creative || damage > 40) {
		if (Player* p = driver()) p->stopRiding();
		if (!creative) drop();
		remove();
	}
	return true;
}

void Vehicle::baseVehicle() {
	++tickCount;
	xo = xOld = x; yo = yOld = y; zo = zOld = z;
	yRotO = yRot; xRotO = xRot;
	if (hurtTicks > 0) --hurtTicks;
	if (damage > 0) --damage;
	if (y < -20) remove();
	if (level->isClientSide) return;
	EntityList& near = level->getEntities(this, bb.grow(0.2f, 0, 0.2f));
	for (unsigned i = 0; i < near.size(); ++i)
		if (near[i]->entityId != rider && near[i]->isPushable()) near[i]->push(this);
}

//
// boat
//
Boat::Boat(Level* level, int wood): Vehicle(level), wood(wood), turn(0), ahead(0), spin(0) {
	entityRendererId = ER_BOAT_RENDERER;
	setSize(1.375f, 0.5625f);
	heightOffset = 0;
	oar[0] = oar[1] = 0;
}

void Boat::drop() { spawnAtLocation(wood ? 443 + wood : 333, 1); }

void Boat::steer(Player* player, float xa, float ya, bool jump) { turn = Mth::clamp(xa, -1.0f, 1.0f); ahead = Mth::clamp(ya, -1.0f, 1.0f); }

void Boat::tick() {
	baseVehicle();
	Player* p = driver();
	if (!p) turn = ahead = 0;
	// how deep it sits
	float in = 0;
	for (int i = 0; i < 5; ++i) {
		const float y0 = bb.y0 + (bb.y1 - bb.y0) * i / 5 - 0.125f, y1 = bb.y0 + (bb.y1 - bb.y0) * (i + 1) / 5 - 0.125f;
		if (level->containsLiquid(AABB(bb.x0, y0, bb.z0, bb.x1, y1, bb.z1), Material::water)) in += 0.2f;
	}
	if (in < 1) yd += 0.04f * (in * 2 - 1);
	else { if (yd < 0) yd *= 0.5f; yd += 0.007f; }
	float drag = in > 0 ? 0.9f : onGround ? 0.5f : 0.95f;
	if (onGround && in == 0) { const int t = level->getTile(Mth::floor(x), Mth::floor(bb.y0 - 0.1f), Mth::floor(z)); if (t && Tile::tiles[t]->friction > 0.7f) drag = Tile::tiles[t]->friction; }
	spin = spin * drag - turn * 1.0f;
	yRot += spin;
	float go = ahead > 0.1f ? 0.04f * ahead : ahead < -0.1f ? 0.005f * ahead : 0;
	if (go == 0 && Mth::abs(turn) > 0.1f) go = 0.005f;
	xd += -Mth::sin(yRot * Mth::DEGRAD) * go;
	zd += Mth::cos(yRot * Mth::DEGRAD) * go;
	xd *= drag; zd *= drag; yd *= 0.95f;
	move(xd, yd, zd);
	fallDistance = 0;
	if (ahead > 0.1f || turn < -0.1f) oar[0] += 0.39f;
	if (ahead > 0.1f || turn > 0.1f) oar[1] += 0.39f;
	if (p) {
		p->yRot += spin; p->yRotO += 0; // looks where the boat goes
		if (in > 0 && (ahead > 0.1f || Mth::abs(turn) > 0.1f) && tickCount % 16 == 0) level->playSound(this, "entity.boat.paddle_water", 1, 0.8f + 0.4f * level->random.nextFloat());
	}
	if (p) p->sitOn(this);
	const float speed = Mth::sqrt(xd * xd + zd * zd);
	if (in > 0 && speed > 0.15f) for (int i = 0; i < 2; ++i) level->addParticle(PARTICLETYPE(bubble), x + (level->random.nextFloat() - 0.5f) * 1.2f, bb.y0 + 0.2f, z + (level->random.nextFloat() - 0.5f) * 1.2f, 0, 0, 0);
	if (level->isClientSide) return;
	// lily pads give way
	for (int i = 0; i < 4; ++i) {
		const int xx = Mth::floor(x + (i % 2 - 0.5f) * 1.2f), zz = Mth::floor(z + (i / 2 - 0.5f) * 1.2f), yy = Mth::floor(bb.y0 + 0.3f);
		for (int dy = 0; dy < 2; ++dy) if (level->getTile(xx, yy + dy, zz) == Tile::waterLily->id) { Tile::waterLily->spawnResources(level, xx, yy + dy, zz, 0); level->setTile(xx, yy + dy, zz, 0); }
	}
}

void Boat::addAdditonalSaveData(CompoundTag* tag) { tag->putInt("Wood", wood); }
void Boat::readAdditionalSaveData(CompoundTag* tag) { wood = tag->getInt("Wood"); }

//
// minecart
//
Minecart::Minecart(Level* level, int load): Vehicle(level), load(load), fuse(-1), box(NULL), turned(false), push(0), words(0) {
	entityRendererId = ER_MINECART_RENDERER;
	setSize(0.98f, 0.7f);
	heightOffset = 0;
	setLoad(load);
}
Minecart::~Minecart() { delete box; }

void Minecart::setLoad(int l) {
	load = l;
	if (box || (l != CHEST && l != HOPPER)) return;
	box = new ChestTileEntity();
	box->carried = true;
	box->title = l == CHEST ? "Minecart with Chest" : "Minecart with Hopper";
	box->shown = l == CHEST ? 27 : 5;
}

void Minecart::drop() {
	spawnAtLocation(328, 1);
	static const int LOAD[] = { 0, 54, 61, 46, 154, 0 };
	if (load && LOAD[load] && Item::items[LOAD[load]]) spawnAtLocation(LOAD[load], 1);
	if (box) for (int i = 0; i < 27; ++i) if (box->getItem(i) && !box->getItem(i)->isNull()) spawnAtLocation(new ItemInstance(*box->getItem(i)), 0);
}

void Minecart::steer(Player* player, float xa, float ya, bool jump) { push = ya; }

bool Minecart::interact(Player* player) {
	if (load == EMPTY) return Vehicle::interact(player);
	if (load == FURNACE) {
		ItemInstance* it = player->inventory->getSelected();
		if (it && it->id == 263) { if (!player->abilities.instabuild && --it->count <= 0) player->inventory->clearSlot(player->inventory->selected); fuse += 3600; const float a = player->yRot * Mth::DEGRAD; xd = -Mth::sin(a) * 0.1f; zd = Mth::cos(a) * 0.1f; }
		return true;
	}
	if (load == COMMANDS) { if (player->abilities.instabuild) player->openCart(this); return true; }
	if (load == TNT) { ItemInstance* it = player->inventory->getSelected(); if (it && it->id == 259 && fuse < 0) { fuse = 80; level->playSound(this, "entity.tnt.primed", 1, 1); } return true; }
	if (box) player->openContainer(box);
	return true;
}

static const signed char EXITS[10][2][3] = { { { 0, 0, -1 }, { 0, 0, 1 } }, { { -1, 0, 0 }, { 1, 0, 0 } }, { { -1, -1, 0 }, { 1, 0, 0 } }, { { -1, 0, 0 }, { 1, -1, 0 } }, { { 0, 0, -1 }, { 0, -1, 1 } },
	{ { 0, -1, -1 }, { 0, 0, 1 } }, { { 0, 0, 1 }, { 1, 0, 0 } }, { { 0, 0, 1 }, { -1, 0, 0 } }, { { 0, 0, -1 }, { -1, 0, 0 } }, { { 0, 0, -1 }, { 1, 0, 0 } } };

void Minecart::tick() {
	baseVehicle();
	yd -= 0.04f;
	const int xt = Mth::floor(x), zt = Mth::floor(z);
	int yt = Mth::floor(y);
	if (level->getMaterial(xt, yt, zt) == NULL) return;
	int t = level->getTile(xt, yt - 1, zt);
	if (t == 66 || t == 27 || t == 28 || t == 157) --yt; else t = level->getTile(xt, yt, zt);
	if (t == 66 || t == 27 || t == 28 || t == 157) rails(xt, yt, zt, t, level->getData(xt, yt, zt));
	else {
		xd = Mth::clamp(xd, -0.4f, 0.4f); zd = Mth::clamp(zd, -0.4f, 0.4f);
		if (onGround) { xd *= 0.5f; yd *= 0.5f; zd *= 0.5f; }
		move(xd, yd, zd);
		if (!onGround) { xd *= 0.95f; yd *= 0.95f; zd *= 0.95f; }
	}
	fallDistance = 0;
	xRot = 0;
	const float dx = xo - x, dz = zo - z;
	if (dx * dx + dz * dz > 0.001f) { yRot = Mth::atan2(dz, dx) * Mth::RADDEG; if (turned) yRot += 180; }
	float turn = yRot - yRotO;
	while (turn < -180) turn += 360;
	while (turn >= 180) turn -= 360;
	if (turn < -170 || turn >= 170) { yRot += 180; turned = !turned; }
	while (yRot - yRotO < -180) yRotO -= 360;
	while (yRot - yRotO >= 180) yRotO += 360;

	if (Player* p = driver()) p->sitOn(this);
	const float speed = Mth::sqrt(xd * xd + zd * zd);
	if (speed > 0.05f && tickCount % 30 == 0) level->playSound(this, driver() ? "entity.minecart.inside" : "entity.minecart.riding", Mth::Min(0.7f, speed), 1);
	if (level->isClientSide) return;
	if (load == TNT && fuse >= 0) {
		level->addParticle(PARTICLETYPE(smoke), x, y + 0.5f, z, 0, 0, 0);
		if (!level->rule(GameRule::TNT_EXPLODES)) { fuse = -1; return; }
		if (fuse-- == 0) { remove(); level->explode(this, x, y, z, 4); return; }
	}
	if (load == FURNACE && fuse > 0) {
		--fuse;
		if (level->random.nextInt(4) == 0) level->addParticle(PARTICLETYPE(largesmoke), x, y + 0.8f, z, 0, 0, 0);
		if (speed > 0.001f && speed < 0.2f) { xd *= 1 + 0.02f / speed * 0.5f; zd *= 1 + 0.02f / speed * 0.5f; }
	}
	if (load == HOPPER && tickCount % 4 == 0) {
		EntityList& near = level->getEntities(this, bb.grow(0.25f, 0.2f, 0.25f));
		for (unsigned i = 0; i < near.size(); ++i) {
			if (!near[i]->isItemEntity() || near[i]->removed) continue;
			ItemInstance& it = ((ItemEntity*)near[i])->item;
			if (box->push(it)) if (it.count <= 0) near[i]->remove();
		}
	}
}

void Minecart::rails(int xt, int yt, int zt, int tile, int data) {
	const bool powerRail = tile == 27, on = tile != 66 && (data & 8);
	const int shape = tile == 66 ? data % 10 : (data & 7) % 6;
	const float y0_ = y;
	y = (float)yt;
	if (shape >= 2 && shape <= 5) y = yt + 1.0f;
	const float slope = 0.0078125f;
	if (shape == 2) xd -= slope;
	if (shape == 3) xd += slope;
	if (shape == 4) zd += slope;
	if (shape == 5) zd -= slope;
	const signed char (*e)[3] = EXITS[shape];
	const float before = y0_;
	float ex = (float)(e[1][0] - e[0][0]), ez = (float)(e[1][2] - e[0][2]);
	const float len = Mth::sqrt(ex * ex + ez * ez);
	if (xd * ex + zd * ez < 0) { ex = -ex; ez = -ez; }
	const float speed = Mth::Min(2.0f, Mth::sqrt(xd * xd + zd * zd));
	xd = speed * ex / len; zd = speed * ez / len;
	if (Player* p = driver()) {
		if (push > 0.1f && xd * xd + zd * zd < 0.01f) { const float a = p->yRot * Mth::DEGRAD; xd += -Mth::sin(a) * 0.1f; zd += Mth::cos(a) * 0.1f; }
	}
	push = 0;
	if (powerRail && !on) {
		if (speed < 0.03f) xd = yd = zd = 0; else { xd *= 0.5f; yd = 0; zd *= 0.5f; }
	}
	const float x0 = xt + 0.5f + e[0][0] * 0.5f, z0 = zt + 0.5f + e[0][2] * 0.5f, x1 = xt + 0.5f + e[1][0] * 0.5f, z1 = zt + 0.5f + e[1][2] * 0.5f;
	ex = x1 - x0; ez = z1 - z0;
	float at;
	if (ex == 0) { x = xt + 0.5f; at = z - zt; }
	else if (ez == 0) { z = zt + 0.5f; at = x - xt; }
	else at = ((x - x0) * ex + (z - z0) * ez) * 2;
	x = x0 + ex * at; z = z0 + ez * at;
	setPos(x, y + 0.0625f, z);
	const float k = driver() ? 0.75f : 1, mx = Mth::clamp(xd * k, -0.4f, 0.4f), mz = Mth::clamp(zd * k, -0.4f, 0.4f);
	move(mx, 0, mz);
	const int nx = Mth::floor(x), nz = Mth::floor(z);
	if (e[0][1] && nx - xt == e[0][0] && nz - zt == e[0][2]) setPos(x, y + e[0][1], z);
	else if (e[1][1] && nx - xt == e[1][0] && nz - zt == e[1][2]) setPos(x, y + e[1][1], z);
	const float drag = driver() || load ? 0.997f : 0.96f;
	xd *= drag; yd = 0; zd *= drag;
	// height along a slope
	const int s2 = shape;
	if (s2 >= 2 && s2 <= 5 && nx == xt && nz == zt) {
		const float up = s2 == 2 ? x - xt : s2 == 3 ? 1 - (x - xt) : s2 == 4 ? 1 - (z - zt) : z - zt;
		setPos(x, yt + 0.0625f + Mth::clamp(up, 0.0f, 1.0f), z);
	}
	{ // what it falls becomes speed, what it climbs costs some
		const float v = Mth::sqrt(xd * xd + zd * zd);
		if (v > 0) { const float w = Mth::Max(0.0f, v + (before - bb.y0) * 0.05f) / v; xd *= w; zd *= w; }
	}
	if (nx != xt || nz != zt) { const float v = Mth::sqrt(xd * xd + zd * zd); xd = v * (nx - xt); zd = v * (nz - zt); }
	if (powerRail && on) {
		const float v = Mth::sqrt(xd * xd + zd * zd);
		if (v > 0.01f) { xd += xd / v * 0.06f; zd += zd / v * 0.06f; }
		else if (shape == 1) { if (level->isSolidBlockingTile(xt - 1, yt, zt)) xd = 0.02f; else if (level->isSolidBlockingTile(xt + 1, yt, zt)) xd = -0.02f; }
		else if (shape == 0) { if (level->isSolidBlockingTile(xt, yt, zt - 1)) zd = 0.02f; else if (level->isSolidBlockingTile(xt, yt, zt + 1)) zd = -0.02f; }
	}
	if (tile == 157 && on && load == COMMANDS && words && tickCount % 4 == 0) { std::string said; Commands::run(level, x, y, z, ItemInstance::words(words), said); if (removed) return; }
	if (tile == 157 && on) { if (load == TNT && fuse < 0) { fuse = 80; level->playSound(this, "entity.tnt.primed", 1, 1); } if (Player* p = driver()) p->stopRiding(); }
}

void Minecart::addAdditonalSaveData(CompoundTag* tag) {
	tag->putInt("Load", load);
	if (words) tag->putString("Words", ItemInstance::words(words));
	tag->putInt("Fuse", fuse);
	if (box) tag->put("Items", box->FillingContainer::save(new ListTag()));
}
void Minecart::readAdditionalSaveData(CompoundTag* tag) {
	setLoad(Mth::clamp(tag->getInt("Load"), 0, 5));
	words = tag->contains("Words") ? ItemInstance::wordsId(tag->getString("Words")) : 0;
	fuse = tag->getInt("Fuse");
	if (box && tag->contains("Items")) box->FillingContainer::load(tag->getList("Items"));
}

//
// fishing
//
FishingHook::FishingHook(Level* level, Mob* mob): Throwable(level), hooked(0), bite(0), wait(100 + level->random.nextInt(500)), floating(false), wander(level->random.nextFloat() * 6.28f) {
	entityRendererId = ER_HOOK_RENDERER;
	setSize(0.25f, 0.25f);
	if (!mob) return;
	ownerId = mob->entityId;
	const float yr = mob->yRot * Mth::DEGRAD, xr = mob->xRot * Mth::DEGRAD;
	moveTo(mob->x - Mth::cos(yr) * 0.16f, mob->y + (mob->isPlayer() ? 0 : mob->getHeadHeight()) - 0.1f, mob->z - Mth::sin(yr) * 0.16f, mob->yRot, mob->xRot);
	heightOffset = 0;
	shoot(-Mth::sin(yr) * Mth::cos(xr), -Mth::sin(xr), Mth::cos(yr) * Mth::cos(xr), 0.9f, 1);
	if (mob->isPlayer()) {
		const ItemInstance* rod = ((Player*)mob)->inventory->getSelected();
		if (rod && !rod->isNull()) wait = Mth::Max(20, wait - 100 * rod->enchant(Enchant::LURE));
	}
}

Entity* FishingHook::owner() { return level->getEntity(ownerId); }

void FishingHook::onHit(const HitResult& res) {
	if (res.type == ENTITY) { if (res.entity->entityId != ownerId) { hooked = res.entity->entityId; res.entity->hurt(this, 0); } }
	else { xd = yd = zd = 0; }
}

void FishingHook::tick() {
	Entity* o = owner();
	if (!level->isClientSide && (!o || !o->isAlive() || distanceToSqr(o) > 32 * 32)) { remove(); return; }
	if (o && o->isPlayer()) { const ItemInstance* held = ((Player*)o)->inventory->getSelected(); if (!held || held->id != 346) { remove(); return; } }
	if (hooked) {
		Entity* e = level->getEntity(hooked);
		if (e && e->isAlive()) { ++tickCount; xOld = xo = x; yOld = yo = y; zOld = zo = z; setPos(e->x, e->bb.y0 + e->bbHeight * 0.8f, e->z); return; }
		hooked = 0;
	}
	const int xt = Mth::floor(x), yt = Mth::floor(y), zt = Mth::floor(z);
	const bool water = level->getMaterial(xt, yt, zt) == Material::water;
	if (!water && level->isSolidBlockingTile(xt, Mth::floor(y - 0.15f), zt) && Mth::abs(xd) + Mth::abs(zd) < 0.05f) { ++tickCount; xOld = xo = x; yOld = yo = y; zOld = zo = z; return; }
	if (!water && !floating) { super::tick(); return; }
	// bobs on the surface until something bites
	++tickCount;
	xOld = xo = x; yOld = yo = y; zOld = zo = z;
	floating = water;
	xd *= 0.8f; zd *= 0.8f;
	const float top = yt + 0.9f;
	if (water) yd = yd * 0.7f + (level->getMaterial(xt, yt + 1, zt) == Material::water ? 0.08f : (top - y) * 0.15f); else yd -= 0.03f;
	if (bite > 0) {
		if (--bite == 0) wait = 100 + level->random.nextInt(500);
		yd -= 0.02f * level->random.nextFloat();
	} else if (water && --wait <= 0) {
		bite = 20 + level->random.nextInt(20);
		yd -= 0.35f;
		level->playSound(this, "entity.bobber.splash", 0.4f, 1 + (level->random.nextFloat() - level->random.nextFloat()) * 0.4f);
		level->addParticles(PARTICLETYPE(bubble), 6, x, y + 0.1f, z, 0.25f, 0, 0.25f, 0.2f);
		level->addParticles(PARTICLETYPE(wake), 6, x, yt + 1.0f, z, 0.25f, 0, 0.25f, 0.2f);
	} else if (water && wait < 80) { // the fish draws a line in the water as it comes
		wander += level->random.nextGaussian() * 0.07f;
		const float c = Mth::sin(wander), s = Mth::cos(wander), px = x + c * wait * 0.1f, pz = z + s * wait * 0.1f;
		if (level->getMaterial(Mth::floor(px), yt, Mth::floor(pz)) == Material::water) {
			if (level->random.nextFloat() < 0.15f) level->addParticle(PARTICLETYPE(bubble), px, yt + 0.9f, pz, c, 0.1f, s);
			level->addParticle(PARTICLETYPE(wake), px, yt + 1.0f, pz, s * 0.04f, 0.01f, -c * 0.04f);
			level->addParticle(PARTICLETYPE(wake), px, yt + 1.0f, pz, -s * 0.04f, 0.01f, c * 0.04f);
		}
	} else if (water && level->random.nextFloat() < 0.15f) { // and splashes further off
		const float a = level->random.nextFloat() * 6.28f, r = 2.5f + level->random.nextFloat() * 3.5f, px = x + Mth::sin(a) * r, pz = z + Mth::cos(a) * r;
		if (level->getMaterial(Mth::floor(px), yt, Mth::floor(pz)) == Material::water) level->addParticles(PARTICLETYPE(splash), 2 + level->random.nextInt(2), px, yt + 1.0f, pz, 0.1f, 0, 0.1f, 0);
	}
	move(xd, yd, zd);
}

int FishingHook::reel(Player* player) {
	int wear = 0;
	level->playSound(player, "entity.bobber.retrieve", 1, 1);
	Entity* e = hooked ? level->getEntity(hooked) : NULL;
	if (e) {
		const float dx = player->x - x, dy = player->y - y, dz = player->z - z, d = Mth::sqrt(Mth::sqrt(dx * dx + dy * dy + dz * dz));
		e->xd += dx * 0.1f; e->yd += dy * 0.1f + d * 0.08f; e->zd += dz * 0.1f;
		wear = 3;
	} else if (bite > 0) {
		// Java's odds: 85 fish, 10 junk, 5 treasure; Luck of the Sea moves them
		const ItemInstance* rod = player->inventory->getSelected();
		const int luck = rod ? rod->enchant(Enchant::LUCK_OF_THE_SEA) : 0;
		Random& r = level->random;
		const int n = r.nextInt(100), treasure = 5 + 2 * luck, junk = Mth::Max(1, 10 - 2 * luck);
		ItemInstance got(349, 1, 0);
		if (n < treasure) {
			static const short T[] = { 261, 403, 346, 329, 111, 421 };
			const int id = T[r.nextInt(6)];
			if (Item::items[id]) got = ItemInstance(id, 1, 0);
			if (id == 403) { const int k = 1 + r.nextInt(Enchant::KINDS - 1); got.setEnchant(k, 1 + r.nextInt(Enchant::maxLevel(k))); }
			if (id == 261 || id == 346) got.setAuxValue(r.nextInt(got.getMaxDamage() / 4 + 1));
		} else if (n < treasure + junk) {
			static const short J_[] = { 301, 334, 352, 373, 287, 346, 281, 280, 351, 131, 367 };
			const int id = J_[r.nextInt(11)];
			if (Item::items[id]) got = ItemInstance(id, id == 351 ? 10 : 1, 0);
		} else {
			const int f = r.nextInt(100);
			got.setAuxValue(f < 60 ? 0 : f < 85 ? 1 : f < 87 ? 2 : 3);
		}
		ItemEntity* it = new ItemEntity(level, x, y, z, got);
		const float dx = player->x - x, dy = player->y - y, dz = player->z - z, d = Mth::sqrt(Mth::sqrt(dx * dx + dy * dy + dz * dz));
		it->xd = dx * 0.1f; it->yd = dy * 0.1f + d * 0.08f; it->zd = dz * 0.1f;
		level->addEntity(it);
		ExperienceOrb::spawn(level, player->x, player->y, player->z, 1 + r.nextInt(6));
		wear = 1;
	}
	remove();
	return wear;
}
