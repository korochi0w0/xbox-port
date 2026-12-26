#ifdef NXDK
#include "xbox_fs.h"
#include <windows.h>
#include <string.h>
#include <xboxkrnl/xboxkrnl.h>
#include <pdclib/_PDCLIB_int.h>
// The Makefile force-includes xbox_fs.h, so its renames are already active here.
// Without this xbox_fopen calls itself and the compiler drops its body.
#undef fopen
#undef rename

void xbox_fixpath(char* dst, int size, const char* src) {
	int n = 0;
	// relative paths are game data, next to the xbe
	if (!(src[0] && src[1] == ':')) { dst[n++] = 'D'; dst[n++] = ':'; dst[n++] = '\\'; }
	char last = n ? '\\' : 0;
	for (; *src && n < size - 1; ++src) {
		char c = *src == '/' ? '\\' : *src;
		if (c == '\\' && last == '\\') continue;
		dst[n++] = last = c;
	}
	dst[n] = 0;
}

#define FIX(name, src) char name[300]; xbox_fixpath(name, sizeof(name), src)

FILE* xbox_fopen(const char* path, const char* mode) {
	FIX(p, path);
	if (mode[0] == 'w' && strchr(mode, '+')) {
		// nxdk's C library asks for a kind of opening that doesn't exist here and always fails:
		// make the file first, then open it for both
		FILE* f = fopen(p, "wb");
		if (!f) return NULL;
		fclose(f);
		mode = "r+b";
	}
	FILE* f = fopen(p, mode);
	if (f && strchr(mode, '+')) {
		// "r+" starts out as reading only there: a move to where it already is lets it write too.
		fseek(f, 0, SEEK_SET);
		// (4096: a size the library has to get memory for, with a smaller one it loses its buffer)
		setvbuf(f, NULL, _IOFBF, 4096);
	}
	return f;
}
extern "C" void xboxLog(const char* fmt, ...);

// The drive keeps what it's told in its own memory for a while. xemu does too: what it knows about
// newly used parts of its disk file is only written out when the drive is told to flush, and closing
// the window before that turns all of them into zeros.
void xbox_syncDisk(void) {
	static HANDLE disk = NULL;
	static int state = 0;
	IO_STATUS_BLOCK io;
	if (!state) {
		ANSI_STRING name;
		OBJECT_ATTRIBUTES at;
		RtlInitAnsiString(&name, "\\Device\\Harddisk0\\Partition0");
		InitializeObjectAttributes(&at, &name, OBJ_CASE_INSENSITIVE, NULL, NULL);
		const NTSTATUS s = NtOpenFile(&disk, GENERIC_READ | GENERIC_WRITE | SYNCHRONIZE, &at, &io, FILE_SHARE_READ | FILE_SHARE_WRITE, FILE_SYNCHRONOUS_IO_NONALERT);
		state = NT_SUCCESS(s) ? 1 : -1;
		if (state < 0) xboxLog("the disk can't be flushed: %08x", (unsigned)s);
	}
	if (state < 0) return;
	const NTSTATUS a = NtFlushBuffersFile(disk, &io);
	// and in the drive's own words, in case the kernel only thinks of its own buffers
	struct { unsigned char features, count, sector, cylLow, cylHigh, head, command, sends; ULONG size; void* data; } ata;
	memset(&ata, 0, sizeof(ata));
	ata.head = 0xA0;
	ata.command = 0xE7; // FLUSH CACHE
	const NTSTATUS b = NtDeviceIoControlFile(disk, NULL, NULL, NULL, &io, 0x4D028 /* IDE pass through */, &ata, sizeof(ata), &ata, sizeof(ata));
	if (state == 1) { state = 2; xboxLog("disk flush: %08x %08x", (unsigned)a, (unsigned)b); }
}
void xbox_sync(FILE* f) {
	fflush(f);
	IO_STATUS_BLOCK io;
	NtFlushBuffersFile(((struct _PDCLIB_file_t*)f)->handle, &io);
	xbox_syncDisk();
}
int xbox_remove(const char* path) { FIX(p, path); return DeleteFileA(p) ? 0 : -1; }
int xbox_rename(const char* a, const char* b) { FIX(x, a); FIX(y, b); return MoveFileA(x, y) ? 0 : -1; }
int xbox_mkdir(const char* path) { FIX(p, path); return CreateDirectoryA(p, NULL) ? 0 : -1; }
int xbox_access(const char* path) {
	FIX(p, path);
	return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES ? 0 : -1;
}

bool xboxDeleteDirectory(const std::string& dir) {
	FIX(base, dir.c_str());
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA((std::string(base) + "\\*").c_str(), &fd);
	if (h != INVALID_HANDLE_VALUE) {
		do {
			if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
			std::string f = std::string(base) + "\\" + fd.cFileName;
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) xboxDeleteDirectory(f);
			else DeleteFileA(f.c_str());
		} while (FindNextFileA(h, &fd));
		FindClose(h);
	}
	return RemoveDirectoryA(base) != 0;
}
#endif
