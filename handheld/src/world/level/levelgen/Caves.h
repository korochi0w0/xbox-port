#ifndef NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__Caves_H__
#define NET_MINECRAFT_WORLD_LEVEL_LEVELGEN__Caves_H__
#include "../../../util/Random.h"

/** Java 1.12.2's caves and ravines, cut into a chunk before it is lit. */
class Caves
{
public:
	Caves(long seed): seed(seed) {}
	void carve(int xc, int zc, unsigned char* blocks);
private:
	struct Way { double x, y, z; float thick, yaw, pitch; int step, steps; double flat; };
	void tunnel(long seed, Way w);
	void ravine(long seed, Way w);
	void cut(double x, double y, double z, double r, double h, const float* wide);
	bool passes(const Way& w, int step, int steps, float margin) const;
	long seed;
	int xc, zc;
	unsigned char* blocks;
};
#endif
