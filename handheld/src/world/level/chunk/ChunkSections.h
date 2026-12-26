#ifndef NET_MINECRAFT_WORLD_LEVEL_CHUNK__ChunkSections_H__
#define NET_MINECRAFT_WORLD_LEVEL_CHUNK__ChunkSections_H__
#include <cstring>
#include <vector>

/**
 * Chunk storage in 16x16x16 sections, after FerriteCore: equal data is shared, the rest
 * is packed. Everything is made of 2 KB cells from one pool, so a world that streams for
 * hours can't break up the heap. One thread at a time owns the chunks; there is no lock.
 *
 * Callers still use the game's own index: x << 11 | z << 7 | y.
 */
class SectionPool
{
public:
	static const int CELL = 2048;             // 4096 nibbles, one section
	static unsigned char* take();
	static void give(unsigned char* cell);
	/// Sixteen read-only cells: every nibble 0, every nibble 1, ...
	static unsigned char* shared(int nibble) { return s_shared + nibble * CELL; }
	static bool isShared(const unsigned char* cell) { return cell >= s_shared && cell < s_shared + sizeof(s_shared); }
	static int cellsUsed() { return s_used; }
	static int bytesReserved() { return s_slabs * SLAB_CELLS * CELL; }
private:
	static const int SLAB_CELLS = 64;         // the pool grows 128 KB at a time and is reused, never freed
	struct Free { Free* next; };
	static unsigned char s_shared[16 * CELL];
	static Free* s_free;
	static int s_used, s_slabs;
	static bool s_ready;
};

namespace SectionIndex {
	inline int section(int pos) { return (pos >> 4) & 7; }
	inline int within(int pos) { return ((pos >> 7) << 4) | (pos & 15); }
}

/// 4 bits per block: block data or light. Reading is one table step and never branches.
class NibbleSections
{
public:
	NibbleSections() { for (int s = 0; s < 8; ++s) cell[s] = SectionPool::shared(0); }
	~NibbleSections() { for (int s = 0; s < 8; ++s) drop(s); }

	int get(int pos) const {
		const int i = SectionIndex::within(pos);
		return (cell[SectionIndex::section(pos)][i >> 1] >> ((i & 1) << 2)) & 15;
	}
	void set(int pos, int val) {
		const int s = SectionIndex::section(pos), i = SectionIndex::within(pos), shift = (i & 1) << 2;
		const unsigned char old = cell[s][i >> 1], now = (unsigned char)((old & ~(15 << shift)) | ((val & 15) << shift));
		if (old == now) return;
		if (SectionPool::isShared(cell[s])) {   // copy on write
			unsigned char* own = SectionPool::take();
			memcpy(own, cell[s], SectionPool::CELL);
			cell[s] = own;
		}
		cell[s][i >> 1] = now;
	}
	int get(int x, int y, int z) const { return get(x << 11 | z << 7 | y); }
	void set(int x, int y, int z, int val) { set(x << 11 | z << 7 | y, val); }

	/// Gives back sections that hold one value only (open sky, solid rock)
	void compact();
	/// To and from the flat 16 KB layout of saves and packets
	void copyOut(unsigned char* flat) const;
	void copyIn(const unsigned char* flat);
private:
	NibbleSections(const NibbleSections&);
	void operator=(const NibbleSections&);
	void drop(int s) { if (!SectionPool::isShared(cell[s])) SectionPool::give(cell[s]); }
	unsigned char* cell[8];
};

/// Block ids: one id for the whole section, 4 bits through a palette, or 8 bits.
class BlockSections
{
public:
	BlockSections() { memset(sec, 0, sizeof(sec)); for (int s = 0; s < 8; ++s) sec[s].a = SectionPool::shared(0); }
	~BlockSections() { for (int s = 0; s < 8; ++s) drop(sec[s]); }

	int get(int pos) const {
		const Section& s = sec[SectionIndex::section(pos)];
		const int i = SectionIndex::within(pos);
		if (s.b) return (i < SectionPool::CELL ? s.a : s.b)[i & (SectionPool::CELL - 1)];
		return s.palette[(s.a[i >> 1] >> ((i & 1) << 2)) & 15];
	}
	void set(int pos, int id);
	void copyOut(unsigned char* flat) const;
	void copyIn(const unsigned char* flat);
	/// 0, 4 or 8 bits per block
	int bits(int section) const { return sec[section].b ? 8 : SectionPool::isShared(sec[section].a) ? 0 : 4; }
private:
	BlockSections(const BlockSections&);
	void operator=(const BlockSections&);
	struct Section {
		unsigned char *a, *b;        // b is only used with 8 bits
		unsigned char palette[16];
		int count;                   // palette entries in use, less one
	};
	static void drop(Section& s) { if (!SectionPool::isShared(s.a)) SectionPool::give(s.a); if (s.b) SectionPool::give(s.b); }
	static void widen(Section& s);
	Section sec[8];
};
#endif
