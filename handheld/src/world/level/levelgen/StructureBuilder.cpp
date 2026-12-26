#include "StructureBuilder.h"
#include "../Level.h"
#include "../dimension/OtherDimensions.h"
#include "../tile/Tile.h"
#include "../tile/DimensionTiles.h"
#include "../tile/entity/ChestTileEntity.h"
#include "../../entity/boss/EnderDragon.h"
#include "../../entity/player/Player.h"
#include "../storage/LevelStorage.h"
#include "../../entity/MobFactory.h"
#include "../../entity/MoreThings.h"
#include "../../Direction.h"
#include "../tile/JavaTiles.h"
#include "../dimension/Dimension.h"
#include "../../item/Item.h"
#include "../../item/ItemInstance.h"
#include "../../../util/Mth.h"

StructureBuilder::StructureBuilder(Level* level, long salt)
:	level(level), random(level->getSeed() ^ salt)
{
}

void StructureBuilder::set(int x, int y, int z, int tile, int data) {
	if (x < 0 || z < 0 || x >= LEVEL_WIDTH || z >= LEVEL_DEPTH || y < 1 || y > 125) return;
	level->setTileAndDataNoUpdate(x, y, z, tile, data);
	// keep the light queue short, it is a plain vector of pending boxes
	static int n = 0;
	if ((++n & 127) == 0) level->updateLights();
}

void StructureBuilder::box(int x0, int y0, int z0, int x1, int y1, int z1, int tile) {
	for (int x = x0; x <= x1; ++x)
		for (int z = z0; z <= z1; ++z)
			for (int y = y0; y <= y1; ++y) set(x, y, z, tile);
}

int StructureBuilder::groundY(int x, int z) {
	int y = 120;
	while (y > 1 && !level->isSolidRenderTile(x, y, z)) --y;
	return y;
}

/// loot rows: item id, max count, chance in 10
void StructureBuilder::chest(int x, int y, int z, const int (*loot)[3], int count) {
	set(x, y, z, Tile::chest->id);
	TileEntity* te = level->getTileEntity(x, y, z);
	if (!te) return;
	ChestTileEntity* c = (ChestTileEntity*)te;
	for (int i = 0; i < count; ++i)
		if (random.nextInt(10) < loot[i][2]) {
			ItemInstance item(loot[i][0], 1 + random.nextInt(loot[i][1]), 0);
			c->setItem(random.nextInt(c->getContainerSize()), &item);
		}
}

void StructureBuilder::buildMissing(Level* level) {
	LevelData* data = level->getLevelData();
	const int dim = level->dimension->id;
	const int flag = dim == Dimension::NETHER ? LevelData::BUILT_NETHER : dim == Dimension::END ? LevelData::BUILT_END : LevelData::BUILT_OVERWORLD;
	const bool lost = level->getLevelStorage() && level->getLevelStorage()->blocksLost(), built = data->hasFlag(flag) && !lost;
	const bool city = dim == Dimension::END && (lost || !data->hasFlag(LevelData::BUILT_END_CITY));
	if (built && !city) return;

	const bool neighbours = level->noNeighborUpdate;
	level->noNeighborUpdate = true;
	if (city) StructureBuilder(level, 0x3C17).endCity();
	if (built) { }
	else if (dim == Dimension::NETHER) {
		if (data->rule(GameRule::STRUCTURES)) StructureBuilder(level, 0x46F7).fortress();
	}
	else if (dim == Dimension::END)
		StructureBuilder(level, 0x7031).endTowers();
	else {
		if (data->rule(GameRule::STRUCTURES) && !data->rule(GameRule::SUPERFLAT)) {
			StructureBuilder(level, 0x5706).portalRoom();
			StructureBuilder(level, 0x2D01).ruinedPortal();
		}
		if (data->rule(GameRule::BONUS_CHEST) && !data->hasFlag(flag)) StructureBuilder(level, 0x1B0C).bonusChest();
	}
	while (level->updateLights());
	if (dim == Dimension::END && lost && data->hasFlag(LevelData::DRAGON_DEAD)) buildExitPortal(level, true);
	level->noNeighborUpdate = neighbours;
	data->setFlag(flag);
	if (city) data->setFlag(LevelData::BUILT_END_CITY);
}

//
// Overworld
//
/// Java's: a chest close to where you start, torches around it
void StructureBuilder::bonusChest() {
	const LevelData* data = level->getLevelData();
	for (int tries = 0; tries < 60; ++tries) {
		const int x = data->getXSpawn() + random.nextInt(10) - random.nextInt(10), z = data->getZSpawn() + random.nextInt(10) - random.nextInt(10);
		if (x == data->getXSpawn() && z == data->getZSpawn()) continue;
		const int y = groundY(x, z) + 1, under = level->getTile(x, y - 1, z), here = level->getTile(x, y, z);
		if (y < 2 || y > 120 || !Tile::tiles[under] || Tile::tiles[under]->material->isLiquid() || (here && Tile::tiles[here]->material->blocksMotion()) || (here && Tile::tiles[here]->material->isLiquid())) continue;
		set(x, y, z, Tile::chest->id);
		TileEntity* te = level->getTileEntity(x, y, z);
		if (!te) continue;
		ChestTileEntity* c = (ChestTileEntity*)te;
		static const int FOOD[3][3] = { { 260, 5, 2 }, { 297, 3, 2 }, { 349, 3, 2 } }, WOOD[4][3] = { { 280, 10, 12 }, { 5, 10, 12 }, { 17, 10, 3 }, { 162, 10, 3 } };
		for (int i = 0; i < 9; ++i) {
			ItemInstance it(i ? 270 : 271, 1, 0);
			if (i < 2) { if (random.nextInt(4) == 0) it = ItemInstance(i ? 274 : 275, 1, 0); }
			else if (i < 5) { int k = random.nextInt(11), n = 0; while (k >= FOOD[n][1]) k -= FOOD[n++][1]; it = ItemInstance(FOOD[n][0], 1 + random.nextInt(FOOD[n][2]), 0); }
			else { const int n = random.nextInt(4); it = ItemInstance(WOOD[n][0], 1 + random.nextInt(WOOD[n][2]), 0); }
			int slot = random.nextInt(27);
			while (c->getItem(slot) && !c->getItem(slot)->isNull()) slot = (slot + 1) % 27;
			c->setItem(slot, &it);
		}
		for (int i = 0; i < 4; ++i) {
			const int tx = x + (i == 0) - (i == 1), tz = z + (i == 2) - (i == 3);
			if (level->isSolidRenderTile(tx, y - 1, tz) && level->isEmptyTile(tx, y, tz)) set(tx, y, tz, Tile::torch->id, 5);
		}
		return;
	}
}

Pos StructureBuilder::getPortalRoom(Level* level) {
	Random r(level->getSeed() ^ 0x5706);
	// in the middle 256 blocks, which are there from the start
	const int edge = (LEVEL_WIDTH - CHUNK_SLOTS * CHUNK_WIDTH) / 2 + 36;
	const int x = edge + r.nextInt(CHUNK_SLOTS * CHUNK_WIDTH - 72);
	const int z = edge + r.nextInt(CHUNK_SLOTS * CHUNK_WIDTH - 72);
	return Pos(x, 18 + r.nextInt(8), z);
}

void StructureBuilder::portalRoom() {
	const Pos c = getPortalRoom(level);
	const int brick = Tile::stoneBrickSmooth->id;
	const int R = 7, H = 7;

	// shell, with some mossy and cracked bricks
	for (int x = -R; x <= R; ++x)
	for (int z = -R; z <= R; ++z)
	for (int y = -1; y <= H; ++y) {
		const bool wall = x == -R || x == R || z == -R || z == R || y == -1 || y == H;
		const int roll = random.nextInt(8);
		if (wall) set(c.x + x, c.y + y, c.z + z, brick, roll < 2 ? 1 + roll : 0);
		else set(c.x + x, c.y + y, c.z + z, 0);
	}

	// dais with lava under the portal
	box(c.x - 3, c.y, c.z - 3, c.x + 3, c.y + 1, c.z + 3, brick);
	box(c.x - 1, c.y, c.z - 1, c.x + 1, c.y, c.z + 1, Tile::calmLava->id);
	box(c.x - 1, c.y + 1, c.z - 1, c.x + 1, c.y + 2, c.z + 1, 0);
	for (int i = -1; i <= 1; ++i) {
		set(c.x + i, c.y, c.z + 4, Tile::stairs_stoneBrickSmooth->id, 3);
		set(c.x + i, c.y + 2, c.z - 2, Tile::endPortalFrame->id, random.nextInt(6) == 0 ? EndPortalFrameTile::EYE : 0);
		set(c.x + i, c.y + 2, c.z + 2, Tile::endPortalFrame->id, random.nextInt(6) == 0 ? EndPortalFrameTile::EYE : 0);
		set(c.x - 2, c.y + 2, c.z + i, Tile::endPortalFrame->id, random.nextInt(6) == 0 ? EndPortalFrameTile::EYE : 0);
		set(c.x + 2, c.y + 2, c.z + i, Tile::endPortalFrame->id, random.nextInt(6) == 0 ? EndPortalFrameTile::EYE : 0);
	}
	const int s = R - 2;
	for (int i = 0; i < 4; ++i) {
		const int px = c.x + ((i & 1) ? s : -s), pz = c.z + ((i & 2) ? s : -s);
		box(px, c.y, pz, px, c.y + 2, pz, brick);
		set(px, c.y + 3, pz, Tile::lightGem->id);
	}

	const int loot[][3] = {
		{ Item::enderPearl->id, 3, 9 }, { Item::ironIngot->id, 5, 7 }, { Item::bread->id, 3, 8 },
		{ Item::goldIngot->id, 3, 5 }, { Item::emerald->id, 2, 3 }, { Item::arrow->id, 12, 6 }
	};
	chest(c.x - R + 1, c.y, c.z, loot, 6);
	chest(c.x + R - 1, c.y, c.z, loot, 6);

	// a corridor to stumble into from the caves and mines around it
	for (int d = R; d < R + 16; ++d) {
		if (c.z + d > LEVEL_DEPTH - 4) break;
		for (int x = -2; x <= 2; ++x)
			for (int y = -1; y <= 4; ++y) {
				const bool wall = x == -2 || x == 2 || y == -1 || y == 4;
				set(c.x + x, c.y + y, c.z + d, wall ? brick : 0, wall && random.nextInt(5) == 0 ? 2 : 0);
			}
		if (d % 6 == 0) set(c.x, c.y + 4, c.z + d, Tile::lightGem->id);
	}
}

/// A mostly standing frame not far from spawn. There are no buckets in this
/// version, so without this obsidian is close to unobtainable in survival.
void StructureBuilder::ruinedPortal() {
	const Pos spawn = level->getSharedSpawnPos();
	int bx = spawn.x + 24, bz = spawn.z + 10, by = 0;
	for (int i = 0; i < 60; ++i) {
		const float a = random.nextFloat() * Mth::TWO_PI, r = 18 + random.nextFloat() * (20 + i);
		const int x = Mth::clamp((int)(spawn.x + Mth::cos(a) * r), 10, LEVEL_WIDTH - 12);
		const int z = Mth::clamp((int)(spawn.z + Mth::sin(a) * r), 10, LEVEL_DEPTH - 12);
		const int y = groundY(x, z);
		bx = x; bz = z; by = y;
		if (y >= 63 && level->isEmptyTile(x, y + 1, z) && Mth::abs(groundY(x + 3, z) - y) < 2) break;
	}
	by = Mth::clamp(by, 62, 110);
	const int obsidian = Tile::obsidian->id;
	for (int x = -3; x <= 4; ++x)
		for (int z = -2; z <= 2; ++z) {
			if (random.nextInt(5) != 0 || (z == 0 && x >= -1 && x <= 2))
				set(bx + x, by, bz + z, random.nextInt(3) ? Tile::netherrack->id : Tile::mossStone->id);
			for (int y = 1; y <= 6; ++y) set(bx + x, by + y, bz + z, 0);
		}
	for (int x = -1; x <= 2; ++x)
		for (int y = 0; y <= 4; ++y)
			if (x == -1 || x == 2 || y == 0 || y == 4) set(bx + x, by + y, bz, obsidian);
	set(bx + 2, by + 4, bz, 0);
	set(bx + 1, by + 4, bz, 0);
	const int loot[][3] = {
		{ Item::flintAndSteel->id, 1, 10 }, { Item::goldNugget->id, 9, 7 }, { Item::ironIngot->id, 3, 5 }, { Item::bread->id, 2, 5 }
	};
	chest(bx + 3, by + 1, bz + 1, loot, 4);
	// the two missing pieces
	TileEntity* te = level->getTileEntity(bx + 3, by + 1, bz + 1);
	if (te) {
		ItemInstance pieces(Tile::obsidian, 4);
		((ChestTileEntity*)te)->setItem(26, &pieces);
	}
}

//
// Nether
//
void StructureBuilder::fortress() {
	const int brick = Tile::netherBrick->id, fence = Tile::netherFence->id;
	const int cx = 128 + (random.nextInt(2) ? 1 : -1) * (24 + random.nextInt(24));
	const int cz = 128 + (random.nextInt(2) ? 1 : -1) * (24 + random.nextInt(24));
	const int y = 62;

	// four bridges
	for (int arm = 0; arm < 4; ++arm) {
		const int dx = arm == 0 ? 1 : arm == 1 ? -1 : 0, dz = arm == 2 ? 1 : arm == 3 ? -1 : 0;
		const int length = 34 + random.nextInt(18);
		for (int d = 8; d < length; ++d) {
			const int x = cx + dx * d, z = cz + dz * d;
			if (x < 4 || z < 4 || x > LEVEL_WIDTH - 5 || z > LEVEL_DEPTH - 5) break;
			for (int s = -2; s <= 2; ++s) {
				const int xs = x + dz * s, zs = z + dx * s;
				set(xs, y, zs, brick);
				set(xs, y - 1, zs, brick);
				for (int h = 1; h <= 5; ++h) set(xs, y + h, zs, 0);
				if (s == -2 || s == 2) {
					set(xs, y + 1, zs, brick);
					if (d % 4) set(xs, y + 2, zs, fence); else box(xs, y + 2, zs, xs, y + 3, zs, brick);
				}
				// piers down to whatever is below
				if (d % 12 < 3)
					for (int h = y - 2; h > 4; --h) {
						const int t = level->getTile(xs, h, zs);
						if (t != 0 && t != Tile::calmLava->id && t != Tile::lava->id) break;
						set(xs, h, zs, brick);
					}
			}
		}
	}

	// the keep, open on all four sides
	const int R = 8, H = 9;
	for (int x = -R; x <= R; ++x)
	for (int z = -R; z <= R; ++z) {
		const bool wall = Mth::abs(x) == R || Mth::abs(z) == R;
		set(cx + x, y - 1, cz + z, brick);
		set(cx + x, y, cz + z, brick);
		set(cx + x, y + H, cz + z, brick);
		for (int h = 1; h < H; ++h) {
			const bool door = (Mth::abs(x) <= 1 || Mth::abs(z) <= 1) && h <= 4;
			const bool window = h >= 5 && h <= 6 && ((x + z) & 1);
			set(cx + x, y + h, cz + z, wall && !door ? (window ? fence : brick) : 0);
		}
		if (wall) set(cx + x, y + H + 1, cz + z, (x + z) & 1 ? brick : fence);
		if (Mth::abs(x) >= R - 1 && Mth::abs(z) >= R - 1)
			for (int h = y - 2; h > 4; --h) {
				const int t = level->getTile(cx + x, h, cz + z);
				if (t != 0 && t != Tile::calmLava->id && t != Tile::lava->id) break;
				set(cx + x, h, cz + z, brick);
			}
	}
	for (int i = 0; i < 4; ++i)
		set(cx + ((i & 1) ? 5 : -5), y + H - 1, cz + ((i & 2) ? 5 : -5), Tile::lightGem->id);

	const int loot[][3] = {
		{ Item::goldIngot->id, 5, 8 }, { Item::ironIngot->id, 5, 7 }, { Item::emerald->id, 3, 5 },
		{ Item::blazeRod->id, 2, 5 }, { 372, 4, 4 }, { Tile::obsidian->id, 4, 5 }, { Item::netherQuartz->id, 8, 7 }
	};
	chest(cx - 6, y + 1, cz - 6, loot, 7);
	chest(cx + 6, y + 1, cz + 6, loot, 7);
}

//
// The End
//
void StructureBuilder::endCrystal(int i) {
	const int C = EndDimension::CENTER, top = 74 + (i * 3) % 8 * 3;
	const float a = Mth::TWO_PI * i / 8, x = C + (int)(Mth::cos(a) * 42) + 0.5f, z = C + (int)(Mth::sin(a) * 42) + 0.5f;
	EntityList near;
	if (level->getEntitiesOfType(EntityTypes::IdEnderCrystal, AABB(x - 2, top - 2.0f, z - 2, x + 2, top + 4.0f, z + 2), near)) return;
	EnderCrystal* crystal = new EnderCrystal(level);
	crystal->moveTo(x, top + 1.0f, z, 0, 0);
	level->addEntity(crystal);
}

void StructureBuilder::endTowers() {
	const int C = EndDimension::CENTER;
	for (int i = 0; i < 8; ++i) {
		const float a = Mth::TWO_PI * i / 8;
		const int tx = C + (int)(Mth::cos(a) * 42), tz = C + (int)(Mth::sin(a) * 42);
		const int r = 2 + (i * 5) % 3, top = 74 + (i * 3) % 8 * 3;
		for (int x = -r; x <= r; ++x)
			for (int z = -r; z <= r; ++z) {
				if (x * x + z * z > r * r + 1) continue;
				for (int y = 48; y <= top; ++y) set(tx + x, y, tz + z, Tile::obsidian->id);
			}
		set(tx, top, tz, Tile::unbreakable->id);
		endCrystal(i);
	}
	buildExitPortal(level, false);
	if (!level->getLevelData()->hasFlag(LevelData::DRAGON_DEAD)) {
		EnderDragon* dragon = new EnderDragon(level);
		dragon->moveTo(C + 0.5f, 90, C + 30.5f, 0, 0);
		level->addEntity(dragon);
	}
}

static int exitPortalY(Level* level) {
	const int C = EndDimension::CENTER;
	int y = 100;
	while (y > 20 && level->getTile(C + 4, y, C + 4) != Tile::whiteStone->id) --y;
	return y;
}

void StructureBuilder::buildExitPortal(Level* level, bool open) {
	const int C = EndDimension::CENTER, y = exitPortalY(level) + 1;
	const bool quiet = level->noNeighborUpdate;
	level->noNeighborUpdate = true;
	for (int x = -4; x <= 4; ++x)
	for (int z = -4; z <= 4; ++z) {
		const int d = x * x + z * z;
		if (d > 13) continue;
		for (int h = 1; h < 6; ++h) level->setTile(C + x, y + h, C + z, 0);
		level->setTile(C + x, y - 1, C + z, Tile::unbreakable->id);
		const bool ring = d > 7;
		level->setTile(C + x, y, C + z, ring ? Tile::unbreakable->id : (open && d > 0 ? Tile::endPortalTile->id : 0));
	}
	for (int h = 0; h < 4; ++h) level->setTile(C, y + h, C, Tile::unbreakable->id);
	if (open) level->setTile(C, y + 4, C, Tile::dragonEgg->id);
	level->setTile(C + 1, y + 2, C, Tile::torch->id);
	level->noNeighborUpdate = quiet;
}

void StructureBuilder::openExitPortal(Level* level) {
	level->getLevelData()->setFlag(LevelData::DRAGON_DEAD);
	buildExitPortal(level, true);
	level->saveLevelData();
}

void StructureBuilder::callDragon(Level* level) {
	if (!level->getLevelData()->hasFlag(LevelData::DRAGON_DEAD)) return;
	const int C = EndDimension::CENTER, y = exitPortalY(level) + 1;
	static const int AT[4][2] = { { 3, 0 }, { -3, 0 }, { 0, 3 }, { 0, -3 } };
	Entity* four[4];
	for (int i = 0; i < 4; ++i) {
		EntityList near;
		level->getEntitiesOfType(EntityTypes::IdEnderCrystal, AABB(C + AT[i][0] - 0.3f, y - 2.0f, C + AT[i][1] - 0.3f, C + AT[i][0] + 1.3f, y + 4.0f, C + AT[i][1] + 1.3f), near);
		if (near.empty()) return;
		four[i] = near[0];
	}
	for (int i = 0; i < 4; ++i) {
		for (int k = 0; k < 20; ++k) level->addParticle(PARTICLETYPE(largesmoke), four[i]->x, four[i]->y + 1, four[i]->z, 0, 0.1f, 0);
		four[i]->remove();
	}
	level->getLevelData()->clearFlag(LevelData::DRAGON_DEAD);
	buildExitPortal(level, false);
	StructureBuilder b(level, 0);
	for (int i = 0; i < 8; ++i) b.endCrystal(i);
	EnderDragon* dragon = new EnderDragon(level);
	dragon->moveTo(C + 0.5f, 90, C + 30.5f, 0, 0);
	level->addEntity(dragon);
	level->playSound(dragon, "entity.enderdragon.growl", 10, 1);
	level->saveLevelData();
}

//
// A tower of the End's own: shulkers on the way up, and a pair of elytra at the top
//
void StructureBuilder::endCity() {
	const int C = EndDimension::CENTER;
	int cx = 0, cz = 0, y = 0;
	for (int i = 0; i < 40 && !y; ++i) { // out where the island is still broad enough
		const float a = random.nextFloat() * Mth::TWO_PI, r = 62 + random.nextFloat() * 14;
		cx = C + (int)(Mth::cos(a) * r); cz = C + (int)(Mth::sin(a) * r);
		int lo = 127, hi = 0;
		for (int x = -4; x <= 4; x += 4) for (int z = -4; z <= 4; z += 4) {
			int h = 100;
			while (h > 10 && level->getTile(cx + x, h, cz + z) != Tile::whiteStone->id) --h;
			lo = Mth::Min(lo, h); hi = Mth::Max(hi, h);
		}
		if (lo > 40 && hi - lo < 9 && hi < 70) y = lo;
	}
	if (!y) return;
	const int wall = JavaId::PURPUR, pillar = JavaId::PURPUR_PILLAR, brick = JavaId::END_BRICKS, R = 4, FLOORS = 4, H = 7;
	for (int f = 0; f <= FLOORS; ++f) {
		const int y0 = y + f * H, r = f == FLOORS ? R + 1 : R;
		for (int x = -r; x <= r; ++x) for (int z = -r; z <= r; ++z) {
			const int ax = Mth::abs(x), az = Mth::abs(z);
			const bool side = ax == r || az == r, corner = ax == r && az == r;
			set(cx + x, y0, cz + z, side ? brick : wall);
			for (int h = 1; h < H; ++h) {
				const bool door = f == 0 && x == 0 && z == -r && h < 4, window = f > 0 && (ax == 0 || az == 0) && h > 1 && h < 5;
				int t = 0;
				if (side && !door) t = corner ? pillar : window ? 95 : wall;
				if (f == FLOORS && side && h > 1) t = corner && h < 5 ? pillar : 0;
				set(cx + x, y0 + h, cz + z, t, t == 95 ? 2 : 0);
			}
		}
		// rods for light, and a way up along the wall
		for (int k = 0; k < 4; ++k) set(cx + (k & 1 ? r - 1 : 1 - r), y0 + 1, cz + (k & 2 ? r - 1 : 1 - r), JavaId::END_ROD, 1);
	}
	for (int h = 1; h <= FLOORS * H; ++h) set(cx + R - 1, y + h, cz, Tile::ladder->id, 4);
	for (int f = 1; f < FLOORS; ++f) for (int k = 0; k < 2; ++k) {
		Mob* m = MobFactory::CreateMob(MobTypes::Shulker, level);
		m->moveTo(cx + (k ? -2 : 1) + 0.5f, y + f * H + 1.0f, cz + (k ? 2 : -2) + 0.5f, 0, 0);
		level->addEntity(m);
	}
	const int loot[][3] = { { 264, 4, 7 }, { 265, 8, 8 }, { 266, 6, 7 }, { 388, 5, 6 }, { 403, 1, 1 }, { 419, 1, 1 }, { 329, 1, 1 }, { 276, 1, 1 }, { 435, 4, 5 } };
	chest(cx - 2, y + (FLOORS - 1) * H + 1, cz - 2, loot, 9);
	chest(cx - 3, y + FLOORS * H + 1, cz + 3, loot, 9);
	// the treasure hangs in a frame on a pillar in the middle of the roof
	for (int h = 1; h < 4; ++h) set(cx, y + FLOORS * H + h, cz, pillar);
	ItemFrame* frame = new ItemFrame(level, cx, y + FLOORS * H + 2, cz, Direction::NORTH);
	frame->item = ItemInstance(443, 1, 0);
	level->addEntity(frame);
	LOGI("End tower at %d %d %d\n", cx, y, cz);
}

//
// Arriving
//
Pos StructureBuilder::buildPortal(int px, int pz) {
	px = Mth::clamp(px, 8, LEVEL_WIDTH - 10);
	pz = Mth::clamp(pz, 8, LEVEL_DEPTH - 10);
	const bool nether = level->dimension->id == Dimension::NETHER;
	const int yMin = nether ? 34 : 60, yMax = nether ? 110 : 115;

	// nearest spot with a floor and headroom for the frame and a step out
	int bx = 0, by = -1, bz = 0, best = 1 << 30;
	for (int x = px - 16; x <= px + 16; ++x)
	for (int z = pz - 16; z <= pz + 16; ++z) {
		if (x < 6 || z < 6 || x > LEVEL_WIDTH - 8 || z > LEVEL_DEPTH - 8) continue;
		const int d = (x - px) * (x - px) + (z - pz) * (z - pz);
		if (d >= best) continue;
		for (int y = yMin; y < yMax; ++y) {
			bool ok = true;
			for (int i = -1; i <= 2 && ok; ++i)
				for (int k = -1; k <= 1 && ok; ++k) {
					ok = level->isSolidRenderTile(x + i, y, z + k);
					for (int h = 1; h <= 4 && ok; ++h) ok = level->isEmptyTile(x + i, y + h, z + k);
				}
			if (ok) { best = d; bx = x; by = y; bz = z; break; }
		}
	}
	if (by < 0) { // carve one out
		bx = px; bz = pz; by = nether ? 64 : 70;
		box(bx - 2, by + 1, bz - 2, bx + 3, by + 5, bz + 2, 0);
		box(bx - 2, by, bz - 2, bx + 3, by, bz + 2, Tile::obsidian->id);
	}
	// frame stands on the floor block row: opening is 2 wide, 3 high
	for (int x = -1; x <= 2; ++x)
		for (int h = 0; h <= 4; ++h) {
			const bool edge = x == -1 || x == 2 || h == 0 || h == 4;
			set(bx + x, by + h, bz, edge ? Tile::obsidian->id : Tile::portalTile->id);
		}
	while (level->updateLights());
	return Pos(bx, by + 1, bz);
}

void StructureBuilder::arrive(Level* level, Entity* e, int from) {
	const bool quiet = level->noNeighborUpdate;
	level->noNeighborUpdate = true;
	StructureBuilder b(level, 0);
	if (level->dimension->id == Dimension::END) {
		const int x = EndDimension::ARRIVE_X, y = EndDimension::ARRIVE_Y, z = EndDimension::ARRIVE_Z;
		b.box(x - 2, y, z - 2, x + 2, y + 3, z + 2, 0);
		b.box(x - 2, y - 1, z - 2, x + 2, y - 1, z + 2, Tile::obsidian->id);
		// a causeway to the island, then steps cut up through it to the surface
		int floor = y - 1;
		for (int cx = x - 3; cx > EndDimension::CENTER + 12; --cx) {
			int top = 110;
			while (top > 0 && level->getTile(cx, top, z) != Tile::whiteStone->id) --top;
			if (top == floor) break; // already on the surface, or built last time
			if (top > floor) ++floor;
			b.box(cx, floor, z - 1, cx, floor, z + 1, Tile::whiteStone->id);
			b.box(cx, floor + 1, z - 1, cx, floor + 4, z + 1, 0);
			if (top <= floor && top > 0) break;
		}
		e->moveTo(x + 0.5f, (float)y, z + 0.5f, 90, 0);
	} else {
		const int px = Mth::floor(e->x), pz = Mth::floor(e->z);
		Pos p(0, -1, 0);
		int best = 1 << 30;
		for (int x = Mth::Max(px - 40, 0); x <= px + 40 && x < LEVEL_WIDTH; ++x)
		for (int z = Mth::Max(pz - 40, 0); z <= pz + 40 && z < LEVEL_DEPTH; ++z) {
			const int d = (x - px) * (x - px) + (z - pz) * (z - pz);
			if (d >= best) continue;
			for (int y = 1; y < 126; ++y)
				if (level->getTile(x, y, z) == Tile::portalTile->id && level->getTile(x, y - 1, z) != Tile::portalTile->id) {
					best = d; p = Pos(x, y, z);
					break;
				}
		}
		if (p.y < 0) p = b.buildPortal(px, pz);
		e->moveTo(p.x + 0.5f, (float)p.y, p.z + 0.5f, e->yRot, 0);
	}
	level->noNeighborUpdate = quiet;
	e->xd = e->yd = e->zd = 0;
	e->fallDistance = 0;
}
