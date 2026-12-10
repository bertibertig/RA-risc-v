/*
 * Watcom C++ 10.6 -> GCC compatibility, force-included (-include) before every Red Alert source file.
 *
 * The 1996 code was built with Watcom (wpp386 /zp1 /j /5r ...) for Win95. This header supplies what GCC
 * and newlib/glibc lack, without changing the original files:
 *   - calling-convention and segment keywords that mean nothing on a flat 32-bit target
 *   - the Watcom/MS C library extras the code calls (strupr, _makepath, _rotl, filelength ...)
 *   - "bool" was "typedef int bool" in 1996 (WATCOM.H, WWSTD.H, BUFF.H ...): it stays an int here (see the
 *     end of this file), so signatures, structure sizes and arithmetic on flags behave as in the original
 * Structure packing (/zp1) and signed char (/j) are compiler flags: -fsigned-char, packing per header
 * (see docs/results/m1-compile-trial.md).
 * Implementations that are not inline live in src/compat/watcom_gcc.cpp (M2).
 */
#ifndef RA_WATCOM_GCC_H
#define RA_WATCOM_GCC_H

/* the 1996 "enum {false=0,true=1}; typedef int bool;" (WATCOM.H, WWSTD.H, BUFF.H ...) is replaced by the
   #define at the end of this file: skip those typedefs */
#define TRUE_FALSE_DEFINED 1

/* Every C/C++ library header the game uses, included now: "bool" becomes "int" at the end of this file
   and must not reach the library's own headers. */
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
/* <math.h> declares Bessel functions y0/y1/j0/j1/jn/yn; the game has variables with those names (FUNCTION.H) */
#define y0 libm_y0
#define y1 libm_y1
#define yn libm_yn
#define j0 libm_j0
#define j1 libm_j1
#define jn libm_jn
#include <math.h>
#undef y0
#undef y1
#undef yn
#undef j0
#undef j1
#undef jn
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <new>
#include <type_traits>
#ifdef RA_OWN_CODE
/* the port's own code (src/) may use the C++ library; it must be read before bool becomes int */
#include <deque>
#include <string>
#include <vector>
#endif
#include <sys/types.h>
#include <sys/stat.h>
#ifndef __riscv
#include <sys/timeb.h>
#include <malloc.h>
#include <memory.h>
#include <unistd.h>
#endif

/* calling conventions and 16-bit segment keywords: no meaning on a flat 32-bit target */
#define __cdecl
#define _cdecl
#define cdecl
#define __stdcall
#define _stdcall
#define __pascal
#define _pascal
#undef __fastcall
#define __fastcall
#define __near
#define _near
#define near
#define __far
#define _far
#define far
#define __huge
#define _huge
#define huge
#define __interrupt
#define _interrupt
#define __loadds
#define _loadds
#define __saveregs
#define __export
#define _export
#define __declspec(x)
#define WINAPI
#define CALLBACK
#define APIENTRY
#define PASCAL
#define FAR
#define NEAR

#ifdef __cplusplus
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <strings.h>
extern "C" {
#else
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>
#endif

/* Watcom/MS C library extras */
static inline int stricmp(const char *a, const char *b) { return strcasecmp(a, b); }
static inline int strcmpi(const char *a, const char *b) { return strcasecmp(a, b); }
static inline int strnicmp(const char *a, const char *b, size_t n) { return strncasecmp(a, b, n); }
static inline int _stricmp(const char *a, const char *b) { return strcasecmp(a, b); }
static inline int _strnicmp(const char *a, const char *b, size_t n) { return strncasecmp(a, b, n); }
static inline int memicmp(const void *a, const void *b, size_t n) {
	const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
	for (size_t i = 0; i < n; i++) {
		int d = toupper(x[i]) - toupper(y[i]);
		if (d) return d;
	}
	return 0;
}
#ifndef __NEWLIB__ /* newlib has strupr/strlwr */
static inline char *strupr(char *s) { for (char *p = s; *p; p++) *p = (char)toupper((unsigned char)*p); return s; }
static inline char *strlwr(char *s) { for (char *p = s; *p; p++) *p = (char)tolower((unsigned char)*p); return s; }
#endif
static inline char *strrev(char *s) {
	size_t n = strlen(s);
	for (size_t i = 0; i < n / 2; i++) { char t = s[i]; s[i] = s[n - 1 - i]; s[n - 1 - i] = t; }
	return s;
}
static inline unsigned int _rotl(unsigned int v, int n) { n &= 31; return n ? (v << n) | (v >> (32 - n)) : v; }
static inline unsigned int _rotr(unsigned int v, int n) { n &= 31; return n ? (v >> n) | (v << (32 - n)) : v; }
static inline unsigned long _lrotl(unsigned long v, int n) { return _rotl((unsigned int)v, n); }
static inline unsigned long _lrotr(unsigned long v, int n) { return _rotr((unsigned int)v, n); }
char *itoa(int value, char *buf, int radix);
char *ltoa(long value, char *buf, int radix);
char *ultoa(unsigned long value, char *buf, int radix);
long filelength(int fd);
void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext);
void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext);
#define _MAX_PATH 260
#define _MAX_DRIVE 3
#define _MAX_DIR 256
#define _MAX_FNAME 256
#define _MAX_EXT 256
#define MAX_PATH 260

#ifdef __cplusplus
}
#endif

/* The C library's <endian.h> defines BIG_ENDIAN as a number; Red Alert tests "#ifdef BIG_ENDIAN" to pick
 * the big-endian layout of its bit fields (DEFINES.H). Both targets are little endian: remove it. The
 * system header is already included here (include guard), so it cannot come back. */
#include <sys/types.h>
#undef BIG_ENDIAN

/* Westwood's "unsigned long random(unsigned long mod)" (WIN32LIB/MISC) clashes with the C library's
 * "long random(void)": rename Westwood's everywhere. */
#define random ww_random

/* Watcom's min/max are macros in <stdlib.h>, used ~440 times, often with mixed types (min((long)x, 60)).
 * Macros would break the C++ standard headers (numeric_limits<T>::max()), so templates with the usual
 * arithmetic conversions of ?: instead. */
#ifdef __cplusplus
#include <type_traits>
template <class A, class B> static inline typename std::common_type<A, B>::type min(A a, B b) { return a < b ? a : b; }
template <class A, class B> static inline typename std::common_type<A, B>::type max(A a, B b) { return a > b ? a : b; }
#else
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
#endif

/* Watcom names for the file access modes used by WIN32LIB/INCLUDE/WWFILE.H (same values as FILE.H) */
#define _READ 1
#define _WRITE 2
#define _strlwr strlwr
#define _strupr strupr

/* Watcom accepted a temporary as argument for a non-const reference: Load(FileStraw(file)). This returns the
   temporary as a reference; it lives until the end of the full expression, exactly as in the original.
   Used by patch 0006. */
template <class T> inline T & Watcom_Temporary(T && temporary) { return temporary; }

/* Watcom 10.6 had no built-in bool: the game's headers declared "typedef int bool" (4 bytes, any value).
   Keeping that is what makes the 1996 code correct as written: declarations that say "bool" in the header
   and "int" in the source match, "--" on a flag counts down, structures keep their size. (true/false stay
   the C++ keywords; they convert to 1/0 like the 1996 enum.) Compiled with -funsigned-bitfields so that
   "bool IsX:1" holds 0/1. Code that includes no game header (src/plat/host) does not include this file. */
#ifndef RA_NO_INT_BOOL
#define bool int
#endif

/* Watcom /zp1: every structure of the game is packed to 1 byte. Set here, after all library headers above,
   so that only the game's own structures are affected (tools/check-packing.py verifies that no library header
   is read after this point). File formats read straight into structures (MIX header: 6 bytes) depend on it. */
#ifndef RA_NO_PACK
#pragma pack(push, 1)
#endif

#endif /* RA_WATCOM_GCC_H */
