#include "DimensionTiles.h"
#include "FireTile.h"
#include "../Level.h"
#include "../dimension/Dimension.h"
#include "../../entity/player/Player.h"
#include "../../entity/player/Inventory.h"
#include "../../item/ItemInstance.h"
#include "../../entity/MobFactory.h"

//
// Soul sand
//
void SoulSandTile::entityInside(Level* level, int x, int y, int z, Entity* e) {
	e->xd *= 0.4f;
	e->zd *= 0.4f;
}

//
// Nether portal
//
PortalTile::PortalTile(int id, int tex): Tile(id, tex, Material::portal) { setTicking(true); }

void PortalTile::updateShape(LevelSource* level, int x, int y, int z) {
	const bool alongX = level->getTile(x - 1, y, z) == id || level->getTile(x + 1, y, z) == id
		|| (level->getTile(x, y, z - 1) != id && level->getTile(x, y, z + 1) != id
			&& level->getTile(x - 1, y, z) == Tile::obsidian->id);
	if (alongX) setShape(0, 0, 0.375f, 1, 1, 0.625f);
	else        setShape(0.375f, 0, 0, 0.625f, 1, 1);
}

bool PortalTile::shouldRenderFace(LevelSource* level, int x, int y, int z, int face) {
	return level->getTile(x, y, z) != id && face > 1;
}

static bool isFrame(Level* l, int x, int y, int z) { return l->getTile(x, y, z) == Tile::obsidian->id; }

static bool isOpen(Level* l, int x, int y, int z) { const int t = l->getTile(x, y, z); return t == 0 || t == 51; }

/// Java's sizes: an opening 2 to 21 wide and 3 to 21 high; the corners of the frame may be missing
bool PortalTile::trySpawnPortal(Level* level, int x, int y, int z) {
	for (int axis = 0; axis < 2; ++axis) {
		const int dx = axis == 0 ? 1 : 0, dz = 1 - dx;
		// drop to the bottom left corner of the opening
		int xx = x, yy = y, zz = z, wide = 1, high = 0;
		while (yy > 1 && y - yy < 21 && isOpen(level, xx, yy - 1, zz)) --yy;
		if (!isFrame(level, xx, yy - 1, zz)) continue;
		for (int i = 0; i < 21 && isOpen(level, xx - dx, yy, zz - dz) && isFrame(level, xx - dx, yy - 1, zz - dz); ++i) { xx -= dx; zz -= dz; }
		if (!isFrame(level, xx - dx, yy, zz - dz)) continue;
		while (wide < 22 && isOpen(level, xx + dx * wide, yy, zz + dz * wide) && isFrame(level, xx + dx * wide, yy - 1, zz + dz * wide)) ++wide;
		if (wide < 2 || wide > 21 || !isFrame(level, xx + dx * wide, yy, zz + dz * wide)) continue;
		for (; high < 22; ++high) { // row by row, until one is not open from side to side
			bool open = isFrame(level, xx - dx, yy + high, zz - dz) && isFrame(level, xx + dx * wide, yy + high, zz + dz * wide);
			for (int i = 0; i < wide && open; ++i) open = isOpen(level, xx + dx * i, yy + high, zz + dz * i);
			if (!open) break;
		}
		bool ok = high >= 3 && high <= 21;
		for (int i = 0; i < wide && ok; ++i) ok = isFrame(level, xx + dx * i, yy + high, zz + dz * i);
		if (!ok) continue;

		level->noNeighborUpdate = true;
		for (int i = 0; i < wide; ++i)
			for (int h = 0; h < high; ++h)
				level->setTile(xx + dx * i, yy + h, zz + dz * i, Tile::portalTile->id);
		level->noNeighborUpdate = false;
		return true;
	}
	return false;
}

/// Now and then a zombie pigman wanders out of one in the overworld
void PortalTile::tick(Level* level, int x, int y, int z, Random* random) {
	if (level->isClientSide || !level->dimension->mayRespawn() || !level->rule(GameRule::MOB_SPAWNING) || random->nextInt(2000) >= level->difficulty) return;
	while (y > 1 && !level->isSolidBlockingTile(x, y, z)) --y;
	if (level->isSolidBlockingTile(x, y + 1, z)) return;
	Mob* m = MobFactory::CreateMob(MobTypes::PigZombie, level);
	if (!m) return;
	m->moveTo(x + 0.5f, y + 1.1f, z + 0.5f, random->nextFloat() * 360, 0);
	level->addEntity(m);
}

void PortalTile::neighborChanged(Level* level, int x, int y, int z, int type) {
	// Every portal block needs frame or portal above, below and on both sides
	bool sides = false;
	for (int axis = 0; axis < 2; ++axis) {
		const int dx = axis == 0 ? 1 : 0, dz = 1 - dx;
		const int a = level->getTile(x - dx, y, z - dz), b = level->getTile(x + dx, y, z + dz);
		if ((a == id || a == Tile::obsidian->id) && (b == id || b == Tile::obsidian->id)) sides = true;
	}
	const int up = level->getTile(x, y + 1, z), down = level->getTile(x, y - 1, z);
	const bool ends = (up == id || up == Tile::obsidian->id) && (down == id || down == Tile::obsidian->id);
	if (!sides || !ends) level->setTile(x, y, z, 0);
}

void PortalTile::entityInside(Level* level, int x, int y, int z, Entity* e) {
	if (e->isPlayer()) ((Player*)e)->handleInsidePortal(Dimension::NETHER);
}

void PortalTile::animateTick(Level* level, int x, int y, int z, Random* random) {
	if (random->nextInt(100) == 0) level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "block.portal.ambient", 0.5f, random->nextFloat() * 0.4f + 0.8f);
	const bool alongX = level->getTile(x - 1, y, z) == id || level->getTile(x + 1, y, z) == id;
	for (int i = 0; i < 4; ++i) {
		float px = x + random->nextFloat(), pz = z + random->nextFloat();
		float vx = (random->nextFloat() - 0.5f) * 0.5f, vy = (random->nextFloat() - 0.5f) * 0.5f, vz = (random->nextFloat() - 0.5f) * 0.5f;
		const int side = random->nextInt(2) * 2 - 1;
		if (alongX) { pz = z + 0.5f + 0.25f * side; vz = random->nextFloat() * 2 * side; }
		else { px = x + 0.5f + 0.25f * side; vx = random->nextFloat() * 2 * side; }
		level->addParticle(PARTICLETYPE(portal), px, y + random->nextFloat(), pz, vx, vy, vz);
	}
}

//
// End portal
//
void EndPortalTile::entityInside(Level* level, int x, int y, int z, Entity* e) {
	if (e->isPlayer() && e->bb.y0 < y + 0.75f) ((Player*)e)->handleInsidePortal(Dimension::END);
}

void EndPortalTile::animateTick(Level* level, int x, int y, int z, Random* random) {
	level->addParticle(PARTICLETYPE(smoke), x + random->nextFloat(), y + 0.8f, z + random->nextFloat(), 0, 0, 0);
}

int EndPortalFrameTile::getTexture(int face, int data) {
	if (box == 1) return tex + 16; // the eye, drawn on top of the frame's picture there
	if (face == 1) return tex;
	if (face == 0) return Tile::whiteStone->tex;
	return tex + 1;
}

bool EndPortalFrameTile::use(Level* level, int x, int y, int z, Player* player) {
	ItemInstance* held = player->getSelectedItem();
	const int data = level->getData(x, y, z);
	if (!held || held->id != Item::eyeOfEnder->id || (data & EYE)) return false;
	if (level->isClientSide) return true;
	level->setData(x, y, z, data | EYE);
	if (!player->abilities.instabuild && --held->count <= 0)
		player->inventory->clearSlot(player->inventory->selected);
	level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "random.glass", 0.6f, 0.6f);
	for (int i = 0; i < 12; ++i)
		level->addParticle(PARTICLETYPE(smoke), x + 0.3f + level->random.nextFloat() * 0.4f, y + 0.85f, z + 0.3f + level->random.nextFloat() * 0.4f, 0, 0, 0);
	tryOpenPortal(level, x, y, z);
	return true;
}

/// Looks for a 3x3 opening ringed by twelve filled frames with this one on the ring
bool EndPortalFrameTile::tryOpenPortal(Level* level, int x, int y, int z) {
	const int frame = Tile::endPortalFrame->id;
	for (int cx = x - 2; cx <= x + 2; ++cx)
	for (int cz = z - 2; cz <= z + 2; ++cz) {
		int filled = 0;
		for (int i = -1; i <= 1; ++i) {
			const int px[4] = { cx + i, cx + i, cx - 2, cx + 2 };
			const int pz[4] = { cz - 2, cz + 2, cz + i, cz + i };
			for (int k = 0; k < 4; ++k)
				if (level->getTile(px[k], y, pz[k]) == frame && (level->getData(px[k], y, pz[k]) & EYE)) ++filled;
		}
		if (filled != 12) continue;
		for (int i = -1; i <= 1; ++i)
			for (int j = -1; j <= 1; ++j)
				level->setTile(cx + i, y, cz + j, Tile::endPortalTile->id);
		level->playSound(cx + 0.5f, y + 0.5f, cz + 0.5f, "random.explode", 1.5f, 0.6f);
		return true;
	}
	return false;
}

//
// Dragon egg
//
bool DragonEggTile::teleport(Level* level, int x, int y, int z) {
	if (level->isClientSide) return true;
	Random& r = level->random;
	for (int i = 0; i < 500; ++i) {
		const int xt = x + r.nextInt(12) - r.nextInt(12);
		const int zt = z + r.nextInt(12) - r.nextInt(12);
		int yt = y + r.nextInt(6) - r.nextInt(6);
		if (yt < 2 || yt > 120 || !level->isEmptyTile(xt, yt, zt)) continue;
		while (yt > 2 && level->isEmptyTile(xt, yt - 1, zt)) --yt;
		if (yt <= 2) continue; // over the void
		level->setTile(xt, yt, zt, id);
		level->setTile(x, y, z, 0);
		for (int k = 0; k < 128; ++k) { // a trail between the two places
			const float at = r.nextFloat();
			level->addParticle(PARTICLETYPE(portal), xt + (x - xt) * at + r.nextFloat(), yt + (y - yt) * at + r.nextFloat() - 0.5f, zt + (z - zt) * at + r.nextFloat(), (r.nextFloat() - 0.5f) * 0.2f, (r.nextFloat() - 0.5f) * 0.2f, (r.nextFloat() - 0.5f) * 0.2f);
		}
		return true;
	}
	return false;
}
