// PC test build only: counts the game's own heap use (not the GL driver's).
#include <stdlib.h>
#include <malloc.h>
#include <new>
long g_heapNow = 0, g_heapPeak = 0, g_heapCount = 0;
extern "C" {
void* __real_malloc(size_t); void* __real_calloc(size_t, size_t); void* __real_realloc(void*, size_t); void __real_free(void*);
static void* add(void* p) { if (p) { long n = __sync_add_and_fetch(&g_heapNow, malloc_usable_size(p) + 8); __sync_add_and_fetch(&g_heapCount, 1); if (n > g_heapPeak) g_heapPeak = n; } return p; }
static void sub(void* p) { if (p) { __sync_sub_and_fetch(&g_heapNow, malloc_usable_size(p) + 8); __sync_sub_and_fetch(&g_heapCount, 1); } }
void* __wrap_malloc(size_t n) { return add(__real_malloc(n)); }
void* __wrap_calloc(size_t a, size_t b) { return add(__real_calloc(a, b)); }
void* __wrap_realloc(void* p, size_t n) { sub(p); return add(__real_realloc(p, n)); }
void __wrap_free(void* p) { sub(p); __real_free(p); }
}
void* operator new(size_t n) { return malloc(n ? n : 1); }
void* operator new[](size_t n) { return malloc(n ? n : 1); }
void operator delete(void* p) noexcept { free(p); }
void operator delete[](void* p) noexcept { free(p); }
void operator delete(void* p, size_t) noexcept { free(p); }
void operator delete[](void* p, size_t) noexcept { free(p); }
