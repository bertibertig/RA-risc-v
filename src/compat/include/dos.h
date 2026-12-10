/* Stub for the DOS/Windows-only header <dos.h> (Red Alert on GCC); declarations added as needed. */
#pragma once
#include "windows.h"
struct find_t { char reserved[21]; char attrib; unsigned short wr_time, wr_date; unsigned long size; char name[13]; };
struct diskfree_t { unsigned total_clusters, avail_clusters, sectors_per_cluster, bytes_per_sector; };
struct date { int da_year; char da_day, da_mon; };
#define _A_NORMAL 0x00
#define _A_RDONLY 0x01
#define _A_HIDDEN 0x02
#define _A_SYSTEM 0x04
#define _A_SUBDIR 0x10
#define _A_ARCH 0x20
#ifdef __cplusplus
extern "C" {
#endif
unsigned _dos_findfirst(const char *, unsigned, struct find_t *);
unsigned _dos_findnext(struct find_t *);
unsigned _dos_getdiskfree(unsigned, struct diskfree_t *);
void _dos_getdrive(unsigned *);
void _dos_setdrive(unsigned, unsigned *);
unsigned _dos_open(const char *, unsigned, int *);
unsigned _dos_creat(const char *, unsigned, int *);
unsigned _dos_close(int);
unsigned _dos_read(int, void *, unsigned, unsigned *);
unsigned _dos_write(int, const void *, unsigned, unsigned *);
void delay(unsigned ms);
#ifdef __cplusplus
}
#endif

/* Watcom critical-error handler (CODE/CDFILE.CPP, INIT.CPP): accepted and ignored */
#define _HARDERR_IGNORE 0
#define _HARDERR_RETRY 1
#define _HARDERR_ABORT 2
#define _HARDERR_FAIL 3
static inline void _harderr(int (*)(unsigned, unsigned, unsigned *)) {}
