#ifndef NET_MINECRAFT_WORLD_LEVEL_TILE__TileFlags_H__
#define NET_MINECRAFT_WORLD_LEVEL_TILE__TileFlags_H__
class Level;

/**
 * What the hot loops ask of a block, one byte per id, after Lithium's block state flags.
 * A test is a load and an AND, where a virtual call costs a likely cache miss.
 */
class TileFlags
{
public:
	enum {
		EXISTS     = 1,   // there is a Tile for this id
		FULL_BOX   = 2,   // collides as exactly one unit cube, whatever its data
		LIQUID     = 4,
		SOLID      = 8,   // isSolidRender(): hides its neighbours' faces
		CUBE       = 16   // isCubeShaped()
	};
	static bool is(int id, int flags) { return (of[id] & flags) != 0; }
	/// Needs all tiles and a level with land in it; asks each tile what it really does
	static void init(Level* level);
	static bool ready;
private:
	static unsigned char of[256];
};
#endif
