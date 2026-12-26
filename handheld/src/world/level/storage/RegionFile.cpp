#include "RegionFile.h"
#include "../../../platform/log.h"

#ifdef NXDK
#define SYNC(f) xbox_sync(f)
#else
#define SYNC(f) fflush(f)
#endif

const int SECTOR_BYTES = 4096;
const int SECTOR_INTS = SECTOR_BYTES / 4;
const int SECTOR_COLS = 32;

static const char* const REGION_DAT_NAME = "chunks.dat";

static int slotOf(int x, int z) { return (x & (SECTOR_COLS - 1)) + (z & (SECTOR_COLS - 1)) * SECTOR_COLS; }

static void logAssert(int actual, int expected) {
	if (actual != expected) {
		LOGE("ERROR: I/O operation failed (%d vs %d)\n", actual, expected);
	}
}

RegionFile::RegionFile(const std::string& basePath, int rx, int rz)
:	lost(0), file(NULL), dirty(false)
{
	filename = basePath;
	filename += "/";
	if (rx || rz) {
		char name[32];
		sprintf(name, "chunks.%d.%d.dat", rx, rz);
		filename += name;
	} else filename += REGION_DAT_NAME;

	offsets = new int[SECTOR_INTS];

	emptyChunk = new int[SECTOR_INTS];
	memset(emptyChunk, 0, SECTOR_INTS * sizeof(int));
}

RegionFile::~RegionFile()
{
	close();
	delete [] offsets;
	delete [] emptyChunk;
}

bool RegionFile::open()
{
	close();

	memset(offsets, 0, SECTOR_INTS * sizeof(int));
	sectorFree.clear();

	// attempt to open file
	file = fopen(filename.c_str(), "r+b");
	if (file)
	{
		// read offset table
		if (fread(offsets, sizeof(int), SECTOR_INTS, file) != (size_t)SECTOR_INTS) {
			// never finished: start it again
			memset(offsets, 0, SECTOR_INTS * sizeof(int));
			fseek(file, 0, SEEK_SET);
			logAssert(fwrite(offsets, sizeof(int), SECTOR_INTS, file), SECTOR_INTS);
		}

		// mark initial sector as blocked
		fseek(file, 0, SEEK_END);
		const int sectors = (ftell(file) + SECTOR_BYTES - 1) / SECTOR_BYTES;
		sectorFree.assign(sectors > 0 ? sectors : 1, true);
		sectorFree[0] = false;

		// setup blocked sectors
		for (int sector = 0; sector < SECTOR_INTS; sector++)
		{
			int offset = offsets[sector];
			if (offset)
			{
				int base = offset >> 8;
				int count = offset & 0xff;

				// a place that isn't in the file, or that another chunk has
				bool good = base > 0 && count > 0 && base + count <= sectors;
				for (int i = 0; good && i < count; i++) good = sectorFree[base + i] != 0;
				if (!good) {
					LOGE("chunk %d, %d is not in the file, making it again\n", sector % SECTOR_COLS, sector / SECTOR_COLS);
					offsets[sector] = 0;
					++lost;
					continue;
				}
				for (int i = 0; i < count; i++) sectorFree[base + i] = false;
			}
		}
	}
	else
	{
		// new world
		file = fopen(filename.c_str(), "w+b");
		if (!file)
		{
			LOGE("Failed to create chunk file %s\n", filename.c_str());
			return false;
		}

		// write sector header (all zeroes)
		logAssert(fwrite(offsets, sizeof(int), SECTOR_INTS, file), SECTOR_INTS);

		// mark initial sector as blocked
		sectorFree.assign(1, false);
	}

	return file != NULL;
}

void RegionFile::close()
{
	if (file)
	{
		commit();
		fclose(file);
		file = NULL;
	}
}

bool RegionFile::readChunk(int x, int z, RakNet::BitStream** destChunkData)
{
	int offset = offsets[slotOf(x, z)];

	if (offset == 0)
	{
		// not written to file yet
		return false;
	}

	int sectorNum = offset >> 8;

	fseek(file, sectorNum * SECTOR_BYTES, SEEK_SET);
	int length = 0;
	const bool got = fread(&length, sizeof(int), 1, file) == 1;
	const int stored = length;
	length -= sizeof(int);
	unsigned char* data = NULL;
	if (got && length > 0 && stored <= (offset & 0xff) * SECTOR_BYTES) {
		data = new unsigned char[length];
		if ((int)fread(data, 1, length, file) != length) { delete[] data; data = NULL; }
	}
	if (!data) {
		// what the table points at never reached the disk
		LOGE("chunk %d, %d has no data (%d), making it again\n", x, z, stored);
		++lost;
		return false;
	}
	*destChunkData = new RakNet::BitStream(data, length, false);
	//delete [] data;

	return true;
}

bool RegionFile::writeChunk(int x, int z, RakNet::BitStream& chunkData)
{
	int size = chunkData.GetNumberOfBytesUsed() + sizeof(int);

	int offset = offsets[slotOf(x, z)];
	int sectorNum = offset >> 8;
	int sectorCount = offset & 0xff;
	int sectorsNeeded = (size / SECTOR_BYTES) + 1;

	if (sectorsNeeded > 255)
	{
		LOGI("ERROR: Chunk is too big to be saved to file\n");
		return false;
	}

	{
		// always a new place: the old one stays whole until the new one is on the disk, so
		// switching the console off in the middle of it loses nothing

		// find an available slot with enough run length
		int slot = 0;
		int runLength = 0;
		bool extendFile = false;
		while (runLength < sectorsNeeded)
		{
			if (slot + runLength >= (int)sectorFree.size())
			{
				extendFile = true;
				break;
			}
			if (sectorFree[slot + runLength] == true)
			{
				runLength++;
			}
			else
			{
				slot = slot + runLength + 1;
				runLength = 0;
			}
		}

		if (extendFile)
		{
			fseek(file, (slot + runLength) * SECTOR_BYTES, SEEK_SET);
			sectorFree.resize(slot + sectorsNeeded, true);
			for (int i = 0; i < (sectorsNeeded - runLength); i++)
			{
				fwrite(emptyChunk, sizeof(int), SECTOR_INTS, file);
			}
		}
		offsets[slotOf(x, z)] = (slot << 8) | sectorsNeeded;
		// mark slots as taken
		for (int i = 0; i < sectorsNeeded; i++)
		{
			sectorFree[slot + i] = false;
		}

		// write!
		write(slot, chunkData);
		// the old place is free once the table on the disk says so too
		if (sectorCount) replaced.push_back(offset);
		dirty = true;
	}


	return true;
}

void RegionFile::commit()
{
	if (!file || !dirty) return;
	SYNC(file);
	fseek(file, 0, SEEK_SET);
	logAssert(fwrite(offsets, sizeof(int), SECTOR_INTS, file), SECTOR_INTS);
	SYNC(file);
	for (unsigned i = 0; i < replaced.size(); ++i)
		for (int k = 0; k < (replaced[i] & 0xff); ++k) sectorFree[(replaced[i] >> 8) + k] = true;
	replaced.clear();
	dirty = false;
}

void RegionFile::patch(int x, int z, int at, const void* bytes, int count)
{
	const int offset = offsets[slotOf(x, z)];
	if (!offset) return;
	fseek(file, (offset >> 8) * SECTOR_BYTES + sizeof(int) + at, SEEK_SET);
	fwrite(bytes, 1, count, file);
}

bool RegionFile::write(int sector, RakNet::BitStream& chunkData)
{
	fseek(file, sector * SECTOR_BYTES, SEEK_SET);
	//LOGI("writing %d B to sector %d\n", chunkData.GetNumberOfBytesUsed(), sector);
	int size = chunkData.GetNumberOfBytesUsed() + sizeof(int);
	logAssert(fwrite(&size, sizeof(int), 1, file), 1);
	logAssert(fwrite(chunkData.GetData(), 1, chunkData.GetNumberOfBytesUsed(), file), chunkData.GetNumberOfBytesUsed());

	return true;
}
