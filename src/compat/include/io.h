/* Stub for the DOS/Windows-only header <io.h> (Red Alert on GCC); declarations added as needed. */
#pragma once
#include "windows.h"
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
#ifndef O_TEXT
#define O_TEXT 0
#endif
#define _A_SUBDIR 0x10
struct _finddata_t { unsigned attrib; long time_create, time_access, time_write; unsigned long size; char name[260]; };
#ifdef __cplusplus
extern "C" {
#endif
long _findfirst(const char *, struct _finddata_t *);
int _findnext(long, struct _finddata_t *);
int _findclose(long);
#ifdef __cplusplus
}
#endif
