#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__

//package net.minecraft.world.level.tile;

#include "../../../util/Random.h"
#include "../material/Material.h"
#include "../Level.h"

#include "Tile.h"
#include "DimensionTiles.h"
#include "../biome/Biome.h"

class FireTile: public Tile
{
    int flameOdds[256];
    int burnOdds[256];
public:
    static const int FLAME_INSTANT = 60;
    static const int FLAME_EASY = 30;
    static const int FLAME_MEDIUM = 15;
    static const int FLAME_HARD = 5;

    static const int BURN_INSTANT = 100;
    static const int BURN_EASY = 60;
    static const int BURN_MEDIUM = 20;
    static const int BURN_HARD = 5;
    static const int BURN_NEVER = 0;

	FireTile(int id, int tex)
	:	Tile(id, tex, Material::fire)
	{
		for (int i = 0; i < 256; ++i)
			flameOdds[i] = burnOdds[i] = 0;

        setFlammable(Tile::wood->id, FLAME_HARD, BURN_MEDIUM);
        setFlammable(Tile::treeTrunk->id, FLAME_HARD, BURN_HARD);
        setFlammable(((Tile*)Tile::leaves)->id, FLAME_EASY, BURN_EASY);
		setFlammable(((Tile*)Tile::leaves2)->id, FLAME_EASY, BURN_EASY);
		setFlammable(Tile::log2->id, FLAME_HARD, BURN_HARD);
		setFlammable(Tile::vine->id, FLAME_INSTANT / 4, BURN_INSTANT);
        setFlammable(Tile::bookshelf->id, FLAME_EASY, BURN_MEDIUM);
        setFlammable(Tile::tnt->id, FLAME_MEDIUM, BURN_INSTANT);
        setFlammable(Tile::cloth->id, FLAME_EASY, BURN_EASY);
		static const short WOODEN[] = { 85, 107, 53, 125, 126, 134, 135, 136, 163, 164, 183, 184, 185, 186, 187, 188, 189, 190, 191, 192 };
		for (unsigned i = 0; i < sizeof(WOODEN) / sizeof(WOODEN[0]); ++i) setFlammable(WOODEN[i], FLAME_HARD, BURN_MEDIUM);
		setFlammable(171, FLAME_INSTANT, BURN_MEDIUM);   // carpet
		setFlammable(170, FLAME_INSTANT, BURN_MEDIUM);   // hay
		setFlammable(173, FLAME_HARD, BURN_HARD);        // coal
		static const short PLANTS[] = { 31, 32, 37, 38, 175 }; // grass, dead bush, flowers, tall flowers
		for (unsigned i = 0; i < sizeof(PLANTS) / sizeof(PLANTS[0]); ++i) setFlammable(PLANTS[i], FLAME_INSTANT, BURN_INSTANT);

        setTicking(true); // a fire from the disk has nobody waiting for it
    }

    AABB* getAABB(Level* level, int x, int y, int z) {
        return NULL;
    }

    bool blocksLight() {
        return false;
    }

    bool isSolidRender() {
        return false;
    }

    bool isCubeShaped() {
        return false;
    }

	int getRenderLayer() { return RENDERLAYER_ALPHATEST; }

    int getRenderShape() {
        return Tile::SHAPE_FIRE;
    }

    int getResourceCount(Random* random) {
        return 0;
    }

    int getTickDelay() {
        return 30;
    }

	/// Java 1.12.2's rules and odds, step by step
    void tick(Level* level, int x, int y, int z, Random* random) {
		if (!level->rule(GameRule::FIRE_SPREADS)) return;
        if (!stands(level, x, y, z)) { level->setTile(x, y, z, 0); return; }
		const int under = level->getTile(x, y - 1, z);
        const bool forever = under == 87 || under == 213 || (under == 7 && level->dimension->id == 1); // netherrack, magma; bedrock in the End
        const int age = level->getData(x, y, z);
		if (!forever && nearRain(level, x, y, z) && random->nextFloat() < 0.2f + age * 0.03f) { level->setTile(x, y, z, 0); return; }

        if (age < 15) level->setDataNoUpdate(x, y, z, age + random->nextInt(3) / 2);
        level->addToTickNextTick(x, y, z, id, getTickDelay() + random->nextInt(10));
		if (!forever) {
			if (!isValidFireLocation(level, x, y, z)) {
				if (!level->isSolidBlockingTile(x, y - 1, z) || age > 3) level->setTile(x, y, z, 0);
				return;
			}
			if (!canBurn(level, x, y - 1, z) && age == 15 && random->nextInt(4) == 0) { level->setTile(x, y, z, 0); return; }
		}

		const bool humid = level->getBiome(x, z)->rain > 0.85f;
		const int more = humid ? -50 : 0;
        checkBurn(level, x + 1, y, z, 300 + more, random, age);
        checkBurn(level, x - 1, y, z, 300 + more, random, age);
        checkBurn(level, x, y - 1, z, 250 + more, random, age);
        checkBurn(level, x, y + 1, z, 250 + more, random, age);
        checkBurn(level, x, y, z - 1, 300 + more, random, age);
        checkBurn(level, x, y, z + 1, 300 + more, random, age);

		// jumps to what can burn close by, up to four blocks above: the older the fire, the less often
        for (int xx = x - 1; xx <= x + 1; xx++)
            for (int zz = z - 1; zz <= z + 1; zz++)
                for (int yy = y - 1; yy <= y + 4; yy++) {
                    if (xx == x && yy == y && zz == z) continue;
                    int odds = getFireOdds(level, xx, yy, zz);
                    if (odds <= 0) continue;
                    const int rate = yy > y + 1 ? 100 + (yy - (y + 1)) * 100 : 100;
                    odds = (odds + 40 + level->difficulty * 7) / (age + 30);
                    if (humid) odds /= 2;
                    if (odds > 0 && random->nextInt(rate) <= odds && !nearRain(level, xx, yy, zz)) level->setTileAndData(xx, yy, zz, id, older(age, random));
                }
    }

    bool mayPick() {
        return false;
    }

    bool canBurn(LevelSource* level, int x, int y, int z) {
        return flameOdds[level->getTile(x, y, z)] > 0;
    }

    int getFlammability(Level* level, int x, int y, int z, int odds) {

        int f = flameOdds[level->getTile(x, y, z)];
        if (f > odds) return f;
        return odds;
    }


    bool mayPlace(Level* level, int x, int y, int z, unsigned char face) {
        return level->isSolidBlockingTile(x, y - 1, z) || isValidFireLocation(level, x, y, z);
    }

    void neighborChanged(Level* level, int x, int y, int z, int type) {
        if (!level->isSolidBlockingTile(x, y - 1, z) && !isValidFireLocation(level, x, y, z)) {
            level->setTile(x, y, z, 0);
            return;
        }
    }

    void onPlace(Level* level, int x, int y, int z) {
		if (level->isGeneratingTerrain) return;
		if (level->getTile(x, y - 1, z) == 49 && level->dimension->canHavePortal() && PortalTile::trySpawnPortal(level, x, y, z)) return;
        if (!stands(level, x, y, z)) { level->setTile(x, y, z, 0); return; }
        level->addToTickNextTick(x, y, z, id, getTickDelay() + level->random.nextInt(10));
    }

	/// A place for fire: on top of something solid, or beside something that burns
	bool stands(Level* level, int x, int y, int z) { return level->isSolidBlockingTile(x, y - 1, z) || isValidFireLocation(level, x, y, z); }
	/// Puts fire in an empty place that can hold it
	bool light(Level* level, int x, int y, int z) {
		if (y < 1 || y > 126 || !level->isEmptyTile(x, y, z) || !stands(level, x, y, z)) return false;
		return level->setTile(x, y, z, id);
	}

    bool isFlammable(int tile) {
        return flameOdds[tile] > 0;
    }

    void ignite(Level* level, int x, int y, int z) {
        bool lit = false;
        if (!lit) lit = tryIgnite(level, x, y + 1, z);
        if (!lit) lit = tryIgnite(level, x - 1, y, z);
        if (!lit) lit = tryIgnite(level, x + 1, y, z);
        if (!lit) lit = tryIgnite(level, x, y, z - 1);
        if (!lit) lit = tryIgnite(level, x, y, z + 1);
        if (!lit) lit = tryIgnite(level, x, y - 1, z);
        if (!lit) {
            level->setTile(x, y, z, Tile::fire->id);
        }
    }

    void animateTick(Level* level, int x, int y, int z, Random* random) {
        if (random->nextInt(24) == 0) level->playSound(x + 0.5f, y + 0.5f, z + 0.5f, "fire.fire", 1 + random->nextFloat(), random->nextFloat() * 0.7f + 0.3f);

        if (level->isSolidBlockingTile(x, y - 1, z) || Tile::fire->canBurn(level, x, y - 1, z)) {
            for (int i = 0; i < 3; i++) {
                float xx = x + random->nextFloat();
                float yy = y + random->nextFloat() * 0.5f + 0.5f;
                float zz = z + random->nextFloat();
                level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
            }
        } else {
            if (Tile::fire->canBurn(level, x - 1, y, z)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + random->nextFloat() * 0.1f;
                    float yy = y + random->nextFloat();
                    float zz = z + random->nextFloat();
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
            if (Tile::fire->canBurn(level, x + 1, y, z)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + 1 - random->nextFloat() * 0.1f;
                    float yy = y + random->nextFloat();
                    float zz = z + random->nextFloat();
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
            if (Tile::fire->canBurn(level, x, y, z - 1)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + random->nextFloat();
                    float yy = y + random->nextFloat();
                    float zz = z + random->nextFloat() * 0.1f;
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
            if (Tile::fire->canBurn(level, x, y, z + 1)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + random->nextFloat();
                    float yy = y + random->nextFloat();
                    float zz = z + 1 - random->nextFloat() * 0.1f;
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
            if (Tile::fire->canBurn(level, x, y + 1, z)) {
                for (int i = 0; i < 2; i++) {
                    float xx = x + random->nextFloat();
                    float yy = y + 1 - random->nextFloat() * 0.1f;
                    float zz = z + random->nextFloat();
                    level->addParticle(PARTICLETYPE(largesmoke), xx, yy, zz, 0, 0, 0);
                }
            }
        }
    }

private:
    void setFlammable(int id, int flame, int burn) {
        flameOdds[id] = flame;
        burnOdds[id] = burn;
    }

	static int older(int age, Random* random) { return Mth::Min(15, age + random->nextInt(5) / 4); }

	/// Rain on this block or on one beside it
	static bool nearRain(Level* level, int x, int y, int z) {
		const Weather& w = level->weather;
		return w.raining() && (w.wet(level, x, y, z) || w.wet(level, x - 1, y, z) || w.wet(level, x + 1, y, z) || w.wet(level, x, y, z - 1) || w.wet(level, x, y, z + 1));
	}

	/// Eats the block next to it: young fires take its place, old ones leave a gap
    void checkBurn(Level* level, int x, int y, int z, int chance, Random* random, int age) {
		const int t = level->getTile(x, y, z);
        if (random->nextInt(chance) >= burnOdds[t]) return;
		if (random->nextInt(age + 10) < 5 && !level->weather.wet(level, x, y, z)) level->setTileAndData(x, y, z, id, older(age, random));
		else level->setTile(x, y, z, 0);
		if (t == Tile::tnt->id) Tile::tnt->destroy(level, x, y, z, 1);
    }

    bool isValidFireLocation(Level* level, int x, int y, int z) {
        if (canBurn(level, x + 1, y, z)) return true;
        if (canBurn(level, x - 1, y, z)) return true;
        if (canBurn(level, x, y - 1, z)) return true;
        if (canBurn(level, x, y + 1, z)) return true;
        if (canBurn(level, x, y, z - 1)) return true;
        if (canBurn(level, x, y, z + 1)) return true;

        return false;
    }

    int getFireOdds(Level* level, int x, int y, int z) {
				int odds = 0;
        if (!level->isEmptyTile(x, y, z)) return 0;

        odds = getFlammability(level, x + 1, y, z, odds);
        odds = getFlammability(level, x - 1, y, z, odds);
        odds = getFlammability(level, x, y - 1, z, odds);
        odds = getFlammability(level, x, y + 1, z, odds);
        odds = getFlammability(level, x, y, z - 1, odds);
        odds = getFlammability(level, x, y, z + 1, odds);

        return odds;
    }

	bool tryIgnite(Level* level, int x, int y, int z) {
				int t = level->getTile(x, y, z);
        if (t == Tile::fire->id) return true;
        if (t == 0) {
            level->setTile(x, y, z, Tile::fire->id);
            return true;
        }
        return false;
    }
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_TILE__FireTile_H__*/
