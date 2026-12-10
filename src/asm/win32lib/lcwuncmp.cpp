/*
 * Replaces WIN32LIB/IFF/LCWUNCMP.ASM (declared in WIN32LIB/INCLUDE/IFF.H, extern "C").
 *
 * LCW_Uncompress(source, dest, length)
 *   Unpacks Westwood "LCW" (format 80) data into dest until `length` bytes are written or the end code
 *   (0x80) is read. Returns the number of bytes written. Commands:
 *     0cccpppp pppppppp      copy (c+3) bytes from (dest position - p)           "short copy, relative"
 *     10cccccc               copy c literal bytes from the source (0x80 = end)
 *     11cccccc pppp          copy (c+3) bytes from dest start + p (16-bit p)     "medium copy, absolute"
 *     0xFE cccc vv           fill cccc bytes with vv
 *     0xFF cccc pppp         copy cccc bytes from dest start + p                  "long copy, absolute"
 *   Every count is clipped to the space left in dest. All copies from dest are forward byte copies: the asm's
 *   dword fast paths only run when they give the same bytes (source at least 4 bytes behind), so overlapping
 *   copies repeat the pattern exactly as here.
 *
 * Doubts: none for well-formed data. Like the asm there are no checks on the source size or on offsets that
 * point outside the written part of dest (corrupt data reads wherever the offset points).
 */
#include <iff.h>

extern "C" unsigned long __cdecl LCW_Uncompress(void *source, void *dest, unsigned long length)
{
	const unsigned char *src = (const unsigned char *)source;
	unsigned char *const first = (unsigned char *)dest;
	unsigned char *dst = first;
	unsigned char *const lastbyte = first + length;

	for (;;) {
		unsigned long maxlen = (unsigned long)(lastbyte - dst);	// bytes still to write
		if (maxlen == 0) break;

		unsigned char code = *src++;
		unsigned long count;

		if (!(code & 0x80)) {
			/* 0cccpppp pppppppp: copy from dest, relative offset */
			count = (code >> 4) + 3;
			if (count > maxlen) count = maxlen;
			unsigned long offset = ((unsigned long)(code & 0x0F) << 8) | *src++;
			const unsigned char *from = dst - offset;
			while (count--) *dst++ = *from++;
			continue;
		}

		if (!(code & 0x40)) {
			/* 10cccccc: literal bytes, 0x80 is the end code */
			if (code == 0x80) break;
			count = code & 0x3F;
			if (count > maxlen) count = maxlen;
			while (count--) *dst++ = *src++;
			continue;
		}

		if (code == 0xFE) {
			/* 0xFE cccc vv: fill */
			count = (unsigned long)src[0] | ((unsigned long)src[1] << 8);
			unsigned char value = src[2];
			src += 3;
			if (count > maxlen) count = maxlen;
			while (count--) *dst++ = value;
			continue;
		}

		if (code == 0xFF) {
			/* 0xFF cccc pppp: long copy, absolute offset */
			count = (unsigned long)src[0] | ((unsigned long)src[1] << 8);
			src += 2;
		} else {
			/* 11cccccc pppp: medium copy, absolute offset */
			count = (code & 0x3F) + 3;
		}
		unsigned long offset = (unsigned long)src[0] | ((unsigned long)src[1] << 8);
		src += 2;
		if (count > maxlen) count = maxlen;
		const unsigned char *from = first + offset;
		while (count--) *dst++ = *from++;
	}
	return (unsigned long)(dst - first);
}
