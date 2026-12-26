#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__Redstone_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__Redstone_H__
class Level;
class LevelSource;

/** Java's redstone: strengths from 0 to 15, weak and strong power. Faces are numbered as in Facing. */
namespace Redstone
{
	/// What the block gives off through that face of its own
	int weak(LevelSource* level, int x, int y, int z, int face);
	/// The same, strongly enough to pass through a solid block
	int strong(LevelSource* level, int x, int y, int z, int face);
	/// What a block receives from its neighbour on that side, solid blocks passing power on
	int from(Level* level, int x, int y, int z, int side);
	/// The strongest of the six
	int power(Level* level, int x, int y, int z);
	/// Same, but not counting one side
	int powerExcept(Level* level, int x, int y, int z, int side);
	bool isSource(int tile);
	/// Whether dust bends towards it
	bool joins(LevelSource* level, int x, int y, int z, int side);
	void initTiles();
	void initItems();
}
#endif
