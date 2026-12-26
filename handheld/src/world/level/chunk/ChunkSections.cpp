#include "ChunkSections.h"
#include <cstdlib>
#include "../../../platform/log.h"

unsigned char SectionPool::s_shared[16 * CELL];
SectionPool::Free* SectionPool::s_free = NULL;
int SectionPool::s_used = 0, SectionPool::s_slabs = 0;
bool SectionPool::s_ready = false;

unsigned char* SectionPool::take() {
	if (!s_ready) {
		s_ready = true;
		for (int n = 0; n < 16; ++n) memset(shared(n), n * 17, CELL);
	}
	if (!s_free) {
		unsigned char* slab = (unsigned char*)malloc(SLAB_CELLS * CELL);
		if (!slab) { LOGE("no memory for chunks, %d KB in use\n", s_used * 2); abort(); }
		++s_slabs;
		for (int i = SLAB_CELLS - 1; i >= 0; --i) { Free* f = (Free*)(slab + i * CELL); f->next = s_free; s_free = f; }
	}
	Free* f = s_free;
	s_free = f->next;
	++s_used;
	return (unsigned char*)f;
}

void SectionPool::give(unsigned char* cell) {
	Free* f = (Free*)cell;
	f->next = s_free;
	s_free = f;
	--s_used;
}

/// Whether all n bytes (a multiple of 4) are the same
static bool allSame(const unsigned char* p, int n) {
	const unsigned* w = (const unsigned*)p;
	const unsigned first = p[0] * 0x01010101u;
	for (int i = 0; i < n / 4; ++i) if (w[i] != first) return false;
	return true;
}

//
// Nibbles. A column of 16 is 8 bytes here and in the flat layout.
//
void NibbleSections::compact() {
	for (int s = 0; s < 8; ++s) {
		unsigned char* c = cell[s];
		if (SectionPool::isShared(c) || (c[0] >> 4) != (c[0] & 15) || !allSame(c, SectionPool::CELL)) continue;
		cell[s] = SectionPool::shared(c[0] & 15);
		SectionPool::give(c);
	}
}

void NibbleSections::copyOut(unsigned char* flat) const {
	for (int col = 0; col < 256; ++col)
		for (int s = 0; s < 8; ++s) memcpy(flat + col * 64 + s * 8, cell[s] + col * 8, 8);
}

void NibbleSections::copyIn(const unsigned char* flat) {
	for (int s = 0; s < 8; ++s) {
		if (SectionPool::isShared(cell[s])) cell[s] = SectionPool::take();
		for (int col = 0; col < 256; ++col) memcpy(cell[s] + col * 8, flat + col * 64 + s * 8, 8);
	}
	compact();
}

//
// Block ids
//
void BlockSections::widen(Section& s) {
	unsigned char *a = SectionPool::take(), *b = SectionPool::take();
	for (int i = 0; i < 4096; ++i)
		(i < SectionPool::CELL ? a : b)[i & (SectionPool::CELL - 1)] = s.palette[(s.a[i >> 1] >> ((i & 1) << 2)) & 15];
	if (!SectionPool::isShared(s.a)) SectionPool::give(s.a);
	s.a = a;
	s.b = b;
}

void BlockSections::set(int pos, int id) {
	Section& s = sec[SectionIndex::section(pos)];
	const int i = SectionIndex::within(pos);
	if (!s.b) {
		int n = 0;
		while (n <= s.count && s.palette[n] != id) ++n;
		if (n > s.count) {
			if (n == 16) widen(s);
			else { s.palette[n] = (unsigned char)id; s.count = n; }
		}
		if (!s.b) {
			const int shift = (i & 1) << 2;
			const unsigned char old = s.a[i >> 1], now = (unsigned char)((old & ~(15 << shift)) | (n << shift));
			if (old == now) return;
			if (SectionPool::isShared(s.a)) {
				unsigned char* own = SectionPool::take();
				memcpy(own, s.a, SectionPool::CELL);
				s.a = own;
			}
			s.a[i >> 1] = now;
			return;
		}
	}
	(i < SectionPool::CELL ? s.a : s.b)[i & (SectionPool::CELL - 1)] = (unsigned char)id;
}

void BlockSections::copyOut(unsigned char* flat) const {
	for (int sn = 0; sn < 8; ++sn) {
		const Section& s = sec[sn];
		for (int col = 0; col < 256; ++col) {
			unsigned char* out = flat + (col << 7) + (sn << 4);
			if (s.b) memcpy(out, (col < 128 ? s.a : s.b) + ((col & 127) << 4), 16);
			else {
				const unsigned char* in = s.a + col * 8;
				for (int y = 0; y < 8; ++y) { out[y * 2] = s.palette[in[y] & 15]; out[y * 2 + 1] = s.palette[in[y] >> 4]; }
			}
		}
	}
}

void BlockSections::copyIn(const unsigned char* flat) {
	for (int sn = 0; sn < 8; ++sn) {
		Section& s = sec[sn];
		drop(s);
		s.b = NULL;
		s.count = -1;
		// which ids are there, and where in the palette they go
		signed char at[256];
		memset(at, -1, sizeof(at));
		bool fits = true;
		for (int col = 0; col < 256 && fits; ++col) {
			const unsigned char* in = flat + (col << 7) + (sn << 4);
			for (int y = 0; y < 16; ++y) if (at[in[y]] < 0) {
				if (s.count == 15) { fits = false; break; }
				at[in[y]] = (signed char)++s.count;
				s.palette[s.count] = in[y];
			}
		}
		if (fits && s.count == 0) { s.a = SectionPool::shared(0); continue; }
		s.a = SectionPool::take();
		if (!fits) s.b = SectionPool::take();
		for (int col = 0; col < 256; ++col) {
			const unsigned char* in = flat + (col << 7) + (sn << 4);
			if (s.b) memcpy((col < 128 ? s.a : s.b) + ((col & 127) << 4), in, 16);
			else for (int y = 0; y < 8; ++y) s.a[col * 8 + y] = (unsigned char)(at[in[y * 2]] | at[in[y * 2 + 1]] << 4);
		}
	}
}
