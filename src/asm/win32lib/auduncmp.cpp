/*
 * Replaces WIN32LIB/AUDIO/AUDUNCMP.ASM (declared extern "C" in WIN32LIB/INCLUDE/SOUNDINT.H as
 * "long Decompress_Frame(void *, void *, long)"; FUNCTION.H's C++ "short" variant is not used).
 *
 * Decompress_Frame(source, dest, count)
 *   Unpacks Westwood's old 8-bit delta audio ("WS snd" compression) until at least `count` output bytes
 *   are written. Returns the number of source bytes consumed (0 if a pointer or count is 0).
 *   Each code byte: top 2 bits = mode, low 6 bits = n. The running sample starts at 0x80.
 *     mode 0: n+1 bytes follow, each four 2-bit deltas (-2,-1,0,1; low bits first), clamped to 0..255
 *     mode 1: n+1 bytes follow, each two 4-bit deltas (table, low nibble first), clamped to 0..255
 *     mode 2: bit 5 set:   one sample = previous + 5-bit signed delta (wraps, no clamp)
 *             bit 5 clear: n+1 raw bytes copied (last one becomes the running sample)
 *     mode 3: n+1 copies of the running sample
 *
 * As in the asm, a code is always unpacked completely, so the last code may write past `count`
 * bytes (the rest of that code's output); the loop stops once count is <= 0.
 * Doubts: none known.
 */
#include <wwstd.h>
#include <soundint.h>

static const signed char _2bitdecode[4] = {-2, -1, 0, 1};
static const signed char _4bitdecode[16] = {-9, -8, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 8};

/* previous + delta with the asm's carry-based clamp: equals clamping the sum to 0..255 */
static inline unsigned char Add_Clamped(unsigned char previous, int delta)
{
	int v = previous + delta;
	if (v < 0) return 0;
	if (v > 255) return 255;
	return (unsigned char)v;
}

extern "C" long __cdecl Decompress_Frame(void *source, void *dest, long size)
{
	long incount = 0;
	if (source == 0 || dest == 0 || size == 0) return incount;

	const unsigned char *src = (const unsigned char *)source;
	unsigned char *dst = (unsigned char *)dest;
	long count = size;
	unsigned char previous = 0x80;

	while (count > 0) {
		unsigned char code = *src++;
		incount++;
		unsigned int mode = code >> 6;
		unsigned int n = code & 0x3F;

		if (mode == 2) {
			if (n & 0x20) {
				/* 5-bit signed delta, no clamp */
				int delta = (int)(n & 0x1F);
				if (delta & 0x10) delta -= 0x20;
				previous = (unsigned char)(previous + delta);
				*dst++ = previous;
				count--;
			} else {
				/* raw bytes */
				unsigned int len = n + 1;
				for (unsigned int i = 0; i < len; i++) *dst++ = *src++;
				incount += len;
				count -= len;
				previous = dst[-1];
			}
			continue;
		}

		unsigned int loops = n + 1;
		if (mode == 1) {
			do {
				unsigned char b = *src++;
				incount++;
				unsigned char s1 = Add_Clamped(previous, _4bitdecode[b & 0x0F]);
				unsigned char s2 = Add_Clamped(s1, _4bitdecode[b >> 4]);
				dst[0] = s1;
				dst[1] = s2;
				dst += 2;
				count -= 2;
				previous = s2;
			} while (--loops);
		} else if (mode == 0) {
			do {
				unsigned char b = *src++;
				incount++;
				for (int shift = 0; shift < 8; shift += 2) {
					previous = Add_Clamped(previous, _2bitdecode[(b >> shift) & 3]);
					*dst++ = previous;
				}
				count -= 4;
			} while (--loops);
		} else {
			/* mode 3: repeat the running sample */
			for (unsigned int i = 0; i < loops; i++) *dst++ = previous;
			count -= loops;
		}
	}
	return incount;
}
