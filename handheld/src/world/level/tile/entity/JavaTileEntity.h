#ifndef JAVA_TILE_ENTITY_H__
#define JAVA_TILE_ENTITY_H__
#include "ChestTileEntity.h"

/**
 * What the newer blocks remember. One class for all of them: which block it stands in says what the
 * four numbers and the slots mean.
 *   spawner    v0 mob, v1 ticks to go           jukebox   v0 record
 *   brewing    v0 ticks to go, v1 fuel          skull     v0 kind, v1 sixteenths of a turn
 *   note       v0 pitch                         pot       v0 item, v1 data
 *   comparator v0 strength                      observer  v0 what it saw last
 *   beacon     v0 levels, v1 effect             hopper    v0 ticks to go
 *   banner     v0 colour, v1 sixteenths of a turn
 *   command    v0 powered, v1 how it went, v2 always on
 *   structure  v0, v1, v2 size
 *   shulker    v0 which way it opens (0 up, 1 down, then as Facing)
 */
class JavaTileEntity: public ChestTileEntity
{
public:
	JavaTileEntity(int tile = 0);
	bool shouldSave() { return true; }
	void load(CompoundTag* tag);
	bool save(CompoundTag* tag);
	void tick();
	void startOpen();
	void stopOpen();
	/// Which way a shulker box opens
	int face() const { return v[0] == 0 ? 1 : v[0] == 1 ? 0 : v[0]; }
	void setTile(int tile);
	bool holdsItems() const;
	int v[4];
	unsigned short words; // ItemInstance::words: a banner's patterns, a command, a structure's name
	int block;
	float spin, oSpin;
private:
	void spawner();
	void brewing();
	void hopper();
	void beacon();
	void lid();
};

namespace JavaBoxes {
	/// The slots of whatever stands there (chests, dispensers, hoppers, shulker boxes), or NULL
	ChestTileEntity* at(Level* level, int x, int y, int z);
	/// Puts in what fits, into both halves of a joined chest
	bool push(ChestTileEntity* box, ItemInstance& item);
	JavaTileEntity* java(Level* level, int x, int y, int z);
	/// Opens (or closes) the lid of the chest or box there, or of the ender chest these things are seen through
	void lid(Level* level, const ChestTileEntity* box, bool open);
	/// Runs the command block there and the chain it points at
	void command(Level* level, int x, int y, int z);
	/// 0 to 15, as a comparator sees it; -1 when it has no slots
	int fullness(Level* level, int x, int y, int z);
}
#endif
