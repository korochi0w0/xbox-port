#ifndef NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__
#define NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__

#include <vector>
#include <string>
#include "../../../raknet/BitStream.h"


class RegionFile
{
public:
	/// Each file holds 32 x 32 chunks; rx, rz say which
	RegionFile(const std::string& basePath, int rx = 0, int rz = 0);
	virtual ~RegionFile();

	bool open();
	bool readChunk(int x, int z, RakNet::BitStream** destChunkData);
	/// Overwrites a few bytes of a stored chunk in place
	void patch(int x, int z, int at, const void* bytes, int count);
	bool writeChunk(int x, int z, RakNet::BitStream& chunkData);
	/// Makes what was written since the last time count. The chunks have to be on the disk before
	/// the table that points at them: the console may be switched off at any moment.
	void commit();
	/// Chunks the table has but the file doesn't
	int lost;
private:
	bool write(int sector, RakNet::BitStream& chunkData);
	void close();

	FILE* file;
	std::string	filename;
	int* offsets;
	int* emptyChunk;
	std::vector<char> sectorFree;
	std::vector<int> replaced; // places the table on the disk still points at
	bool dirty;
};


#endif /*NET_MINECRAFT_WORLD_LEVEL_STORAGE__RegionFile_H__*/
