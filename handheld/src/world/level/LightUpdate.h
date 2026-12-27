#ifndef NET_MINECRAFT_WORLD_LEVEL__LightUpdate_H__
#define NET_MINECRAFT_WORLD_LEVEL__LightUpdate_H__

//package net.minecraft.world.level;

#include "LightLayer.h"
#include "chunk/LevelChunk.h"
#include <vector>

class Level;

/**
 * Keeps daylight and lamp light right when blocks change. The game used to queue boxes and look
 * at every block in them again and again until nothing changed any more. Here only the blocks
 * that changed are looked at. What shone through or from them is taken away as far as it
 * reached, and then what is left around the hole flows back in: every block is touched about
 * twice, and the result is exact.
 */
class LightEngine
{
public:
	LightEngine(Level* level): level(level) {}
	/// The light in this block, or what lets it through, may have changed
	void check(bool sky, int x, int y, int z) { checks[sky].push_back(x << 17 | z << 7 | y); }
	bool waiting() const { return !checks[0].empty() || !checks[1].empty(); }
	void run();
private:
	typedef std::vector<unsigned> Cells; // x << 17 | z << 7 | y, and a light level above that where one is kept
	void run(bool sky);
	void changed(int x, int y, int z);
	void tellRenderer();
	Level* level;
	Cells checks[2], removed, added, lamps;
	struct Box { int key, x0, y0, z0, x1, y1, z1; };
	std::vector<Box> boxes; // what changed, by section
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__LightUpdate_H__*/
