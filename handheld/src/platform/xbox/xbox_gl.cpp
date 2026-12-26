// Vertex buffer objects on top of pbgl.
//
// The NV2A reads vertices straight out of physically contiguous memory. The
// kernel only hands that out in 4 KB pages, and a world is ~650 meshes, so one
// block is reserved up front and carved up here.
//
//  * static buffers (chunk meshes, models): best-fit pool with coalescing
//  * dynamic buffers (Tesselator::draw): linear per-frame arena
//
// pbgl_swap_buffers() drains the GPU, so memory released during a frame is
// only recycled after the swap, when nothing can still be reading it.
#ifdef NXDK
#include "xbox_gl.h"
#include "../log.h"
#include <GLES/gl.h>
#include <pbgl.h>
#include <pbkit/pbkit.h>
#include <hal/video.h>
#include <hal/debug.h>
#include <map>
#include <vector>
#include <cstring>

#undef glVertexPointer
#undef glTexCoordPointer
#undef glColorPointer
#undef glDrawArrays

namespace {
	const unsigned ALIGN      = 32;
	const unsigned POOL_BYTES = 10 * 1024 * 1024;
	const unsigned DYN_BYTES  = 1024 * 1024;

	struct Buffer { unsigned char* ptr; unsigned size; bool pooled; };

	unsigned char* pool = 0;
	unsigned poolUsed = 0;
	typedef std::map<unsigned, unsigned> FreeMap; // offset -> size
	FreeMap freeBlocks;

	unsigned char* dyn = 0;
	unsigned dynPos = 0;
	unsigned dynLive = 0; // bytes behind dynPos that the GPU may still have to read

	std::vector<Buffer> buffers;
	std::vector<Buffer> pendingFree;
	GLuint bound = 0;

	inline unsigned alignUp(unsigned v) { return (v + ALIGN - 1) & ~(ALIGN - 1); }

	unsigned char* poolAlloc(unsigned size) {
		size = alignUp(size);
		FreeMap::iterator best = freeBlocks.end();
		for (FreeMap::iterator it = freeBlocks.begin(); it != freeBlocks.end(); ++it)
			if (it->second >= size && (best == freeBlocks.end() || it->second < best->second)) {
				best = it;
				if (it->second == size) break;
			}
		if (best == freeBlocks.end()) return 0;
		const unsigned off = best->first, left = best->second - size;
		freeBlocks.erase(best);
		if (left) freeBlocks[off + size] = left;
		poolUsed += size;
		return pool + off;
	}

	void poolFree(const Buffer& b) {
		unsigned off = b.ptr - pool, size = alignUp(b.size);
		poolUsed -= size;
		FreeMap::iterator next = freeBlocks.lower_bound(off);
		if (next != freeBlocks.end() && off + size == next->first) {
			size += next->second;
			freeBlocks.erase(next++);
		}
		if (next != freeBlocks.begin()) {
			FreeMap::iterator prev = next; --prev;
			if (prev->first + prev->second == off) { prev->second += size; return; }
		}
		freeBlocks[off] = size;
	}

	void release(Buffer& b) {
		if (b.ptr && b.pooled) pendingFree.push_back(b);
		b.ptr = 0; b.size = 0;
	}

	inline const void* resolve(const void* offset) {
		if (bound >= buffers.size() || !buffers[bound].ptr) return 0;
		return buffers[bound].ptr + (unsigned)offset;
	}

	void recycle() {
		for (unsigned i = 0; i < pendingFree.size(); ++i) poolFree(pendingFree[i]);
		pendingFree.clear();
	}
}

bool xboxGlInit(int width, int height) {
	if (!XVideoSetMode(width, height, 32, REFRESH_DEFAULT)) return false;
	pb_size(1024 * 1024); // default 512 KB is tight with a few hundred meshes
	if (pbgl_init(GL_TRUE) != 0) return false;
	pbgl_set_swap_interval(1);
	pool = (unsigned char*)pbgl_alloc(POOL_BYTES);
	dyn  = (unsigned char*)pbgl_alloc(DYN_BYTES);
	if (!pool || !dyn) return false;
	freeBlocks[0] = POOL_BYTES;
	return true;
}

void xboxGlSwap() {
	pbgl_swap_buffers();
	recycle();
	dynLive = 0; // the ring just goes on, so the last frame's data is overwritten as late as possible
}

void xboxGlMemory(int* used, int* total) { *used = poolUsed; *total = POOL_BYTES; }

void xglBindBuffer(GLenum, GLuint id) { bound = id; }

void xglBufferData(GLenum, int bytes, const void* data, GLenum usage) {
	if (bound >= buffers.size()) {
		Buffer none = { 0, 0, false };
		buffers.resize(bound + 256, none);
	}
	Buffer& b = buffers[bound];
	release(b);
	b.ptr = 0; b.size = 0;
	if (bytes <= 0) return;
	if (usage == GL_DYNAMIC_DRAW) {
		const unsigned need = alignUp(bytes);
		if (need > DYN_BYTES) { LOGE("draw too large (%d)\n", bytes); return; }
		if (dynPos + need > DYN_BYTES) { dynLive += DYN_BYTES - dynPos; dynPos = 0; }
		if (dynLive + need > DYN_BYTES) {
			// A busy frame filled the ring. Wait for the GPU: dropping the draw instead
			// would lose whatever comes last, which is the HUD and the menus.
			while (pb_busy());
			dynLive = 0;
		}
		dynLive += need;
		b.ptr = dyn + dynPos; b.pooled = false;
		dynPos += need;
	} else {
		b.ptr = poolAlloc(bytes); b.pooled = true;
		if (!b.ptr && !pendingFree.empty()) {
			// Out of room but blocks are waiting on the GPU: wait for it now
			while (pb_busy());
			recycle();
			b.ptr = poolAlloc(bytes);
		}
		if (!b.ptr) { LOGE("vertex pool full (%d wanted)\n", bytes); return; }
	}
	b.size = bytes;
	memcpy(b.ptr, data, bytes);
}

void xglDeleteBuffers(GLsizei n, const GLuint* ids) {
	for (int i = 0; i < n; ++i)
		if (ids[i] < buffers.size()) release(buffers[ids[i]]);
}

void xglVertexPointer(GLint s, GLenum t, GLsizei st, const void* o)   { ::glVertexPointer(s, t, st, resolve(o)); }
void xglTexCoordPointer(GLint s, GLenum t, GLsizei st, const void* o) { ::glTexCoordPointer(s, t, st, resolve(o)); }
void xglColorPointer(GLint s, GLenum t, GLsizei st, const void* o)    { ::glColorPointer(s, t, st, resolve(o)); }

void xglDrawArrays(GLenum mode, GLint first, GLsizei count) {
	if (bound >= buffers.size() || !buffers[bound].ptr) return; // upload failed: skip
	::glDrawArrays(mode, first, count);
}
#endif
