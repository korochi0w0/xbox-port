#ifndef _MINECRAFT_WORLD_LEVELCONSTANTS_H_
#define _MINECRAFT_WORLD_LEVELCONSTANTS_H_


const int LEVEL_HEIGHT = 128;
/// Chunks held in memory, per side. The world itself may be wider: the rest waits on disk.
const int CHUNK_SLOTS = 16;
/// Width of a new overworld (864 blocks); older saves and the other dimensions are 16
const int BIG_WORLD_CHUNKS = 54;
/// Its Nether, half as wide each way, and its End with the outer islands. A Nether or End that exists keeps its size
const int BIG_NETHER_CHUNKS = 27;
const int BIG_END_CHUNKS = 54;

// Size of the world being played, see setWorldChunks()
extern int CHUNK_CACHE_WIDTH; // in chunks
extern int LEVEL_WIDTH;       // in blocks
extern int LEVEL_DEPTH;
void setWorldChunks(int chunks);

const int CHUNK_WIDTH = 16; // in blocks
const int CHUNK_DEPTH = 16;
const int CHUNK_COLUMNS = CHUNK_WIDTH * CHUNK_DEPTH;
const int CHUNK_BLOCK_COUNT = CHUNK_COLUMNS * LEVEL_HEIGHT;

#endif
