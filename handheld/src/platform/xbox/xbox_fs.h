#ifndef XBOX_FS_H__
#define XBOX_FS_H__
// Force-included on the console. The Xbox kernel wants backslashes and has no
// current directory, while the game builds paths with '/', so every path is
// normalised on its way in.
#ifdef NXDK
#include <stdio.h>
#ifdef __cplusplus
#include <cstdio>
extern "C" {
#endif
FILE* xbox_fopen(const char* path, const char* mode);
/// Everything written so far is really on the disk when this returns
void  xbox_sync(FILE* f);
/// The same for everything, files closed already too
void  xbox_syncDisk(void);
int   xbox_remove(const char* path);
int   xbox_rename(const char* from, const char* to);
int   xbox_mkdir(const char* path);
int   xbox_access(const char* path);
void  xbox_fixpath(char* dst, int size, const char* src);
#ifdef __cplusplus
}
#include <string>
bool xboxDeleteDirectory(const std::string& dir);
#endif
#define fopen  xbox_fopen
#define rename xbox_rename
#endif
#endif
