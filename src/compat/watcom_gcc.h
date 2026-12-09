/*
 * Watcom C++ 10.6 -> GCC compatibility, force-included (-include) before every Red Alert source file.
 *
 * The 1996 code was built with Watcom (wpp386 /zp1 /j /5r ...) for Win95. This header supplies what GCC
 * and newlib/glibc lack, without changing the original files:
 *   - calling-convention and segment keywords that mean nothing on a flat 32-bit target
 *   - the Watcom/MS C library extras the code calls (strupr, _makepath, _rotl, filelength ...)
 *   - "bool" was a typedef in 1996 (WATCOM.H, WWSTD.H); C++ has it built in, so those typedefs are skipped
 * Structure packing (/zp1) and signed char (/j) are compiler flags: -fsigned-char, packing per header
 * (see docs/results/m1-compile-trial.md).
 * Implementations that are not inline live in src/compat/watcom_gcc.cpp (M2).
 */
#ifndef RA_WATCOM_GCC_H
#define RA_WATCOM_GCC_H

/* built-in bool/true/false: skip the 1996 typedefs in WATCOM.H and WWSTD.H */
#define TRUE_FALSE_DEFINED 1

/* calling conventions and 16-bit segment keywords: no meaning on a flat 32-bit target */
#define __cdecl
#define _cdecl
#define cdecl
#define __stdcall
#define _stdcall
#define __pascal
#define _pascal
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
static inline char *strupr(char *s) { for (char *p = s; *p; p++) *p = (char)toupper((unsigned char)*p); return s; }
static inline char *strlwr(char *s) { for (char *p = s; *p; p++) *p = (char)tolower((unsigned char)*p); return s; }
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

#endif /* RA_WATCOM_GCC_H */
