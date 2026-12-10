/*
 * Replaces CODE/LCWCOMP.ASM (LCW_Comp, declared extern "C" in CODE/LCW.H). WIN32LIB/IFF/LCWCOMP.ASM is the
 * same code under the name LCW_Compress; nothing in the game calls that one, so it is not provided.
 *
 * LCW_Comp(source, dest, length)
 *   Packs `length` bytes into Westwood "LCW" (format 80) data, the inverse of LCW_Uncompress, and returns the
 *   packed size. Greedy: at each position it first looks for a run of 65+ equal bytes (fill command 0xFE),
 *   then searches the whole input before the current position for the longest earlier match (a later match
 *   of equal length wins, as in the asm), and emits a short (relative), medium or long (absolute) copy, or
 *   adds the byte to the current literal block. Ends with 0x80.
 *
 * This is a straight translation of the asm, quirks included, so packed files are byte-identical:
 *   - a run that reaches the end of the input is counted one byte short (repe scasb + dec edi)
 *   - the fill count and long-copy count/offset are stored as 16 bits even if larger (asm stosw)
 *   - medium/long offsets are 16 bits (inputs over 64 KB are not packed correctly; LCWPipe uses small blocks)
 *   - the first byte is always a one-byte literal block (0x81, byte)
 *   - the run test compares with the byte 64 ahead even past the end of the input; such a run can never be
 *     long enough (65+) to be used, so here the test is simply skipped near the end (no out-of-bounds read)
 *
 * Doubts: length 0 and 1. The asm writes 0x81 and source[0] unconditionally and then runs its main loop once
 * without checking for the end, reading bytes past the input (for length 1 it normally appends one more
 * literal byte from beyond the input, for length 0 it reads garbage). That cannot be reproduced; here
 * length 0 gives just the end code (0x80) and length 1 gives 0x81, byte, 0x80. LCWPipe::Flush can pass a
 * small final block; the result unpacks to the same data.
 */
#include "lcw.h"

extern "C" int __cdecl LCW_Comp(void const *source, void *dest, int length)
{
	const unsigned char *const a1stsrc = (const unsigned char *)source;
	unsigned char *const a1stdest = (unsigned char *)dest;
	const unsigned char *const end = a1stsrc + length;
	const unsigned char *s = a1stsrc;
	unsigned char *d = a1stdest;

	if (length <= 0) {			// see "Doubts" above
		*d++ = 0x80;
		return (int)(d - a1stdest);
	}

	/* the first byte is always a literal block of one */
	unsigned char *lenoff = d;		// count byte of the current literal block
	int inlen = 1;				// inside a literal block?
	*d++ = 0x81;
	*d++ = *s++;

	if (s >= end) {				// see "Doubts" above (length 1)
		*d++ = 0x80;
		return (int)(d - a1stdest);
	}

	for (;;) {
		/* ??loop */
		unsigned long count = 1;		// longest match found so far
		const unsigned char *matchoff = 0;
		const unsigned char *search = a1stsrc;	// where the backward search continues

		for (;;) {
			/* ??searchloop: a run of 65 or more equal bytes becomes a fill command */
			unsigned char al = *s;
			if (s + 64 < end && al == s[64]) {
				const unsigned char *e = s;
				while (e < end && *e == al) e++;
				unsigned long run = (unsigned long)(e - s);
				if (e == end) run--;		// asm quirk: a run up to the end counts one less
				if (run >= 65) {
					inlen = 0;
					s += run;
					*d++ = 0xFE;
					*d++ = (unsigned char)run;
					*d++ = (unsigned char)(run >> 8);
					*d++ = al;
					continue;		// asm: jmp ??searchloop (count and search position kept)
				}
			}

			/* ??oploop: find the next earlier occurrence of the current byte */
			const unsigned char *p = 0;
			while (search < s) {
				const unsigned char *q = search;
				while (q < s && *q != al) q++;
				if (q == s) { search = s; break; }	// not found: search done
				search = q + 1;
				if (s[count - 1] != q[count - 1]) continue;	// quick reject on the last byte
				p = q;
				break;
			}
			if (p == 0) break;			// ??searchdone

			/* length of the match at p (may overlap the current position) */
			unsigned long maxl = (unsigned long)(end - s);
			unsigned long m = 0;
			while (m < maxl && s[m] == p[m]) m++;
			if (m >= count) {
				count = m;
				matchoff = p;
			}
			/* back to ??searchloop: its run test gives the same answer as before at the same position */
		}

		/* ??searchdone */
		if (count <= 2) {
			/* ??lenin: add the byte to the current literal block (at most 63 bytes per block) */
			if (!inlen || *lenoff == 0xBF) {
				lenoff = d;
				*d++ = 0x80;
			}
			(*lenoff)++;
			*d++ = *s++;
			inlen = 1;
		} else {
			unsigned long dist = (unsigned long)(s - matchoff);
			if (count <= 10 && dist <= 0xFFF) {
				/* short copy, relative: 0cccpppp pppppppp */
				*d++ = (unsigned char)(((count - 3) << 4) + (dist >> 8));
				*d++ = (unsigned char)dist;
			} else {
				if (count <= 64) {
					/* medium copy: 11cccccc */
					*d++ = (unsigned char)((count - 3) | 0xC0);
				} else {
					/* long copy: 0xFF cccc */
					*d++ = 0xFF;
					*d++ = (unsigned char)count;
					*d++ = (unsigned char)(count >> 8);
				}
				unsigned long off = (unsigned long)(matchoff - a1stsrc);
				*d++ = (unsigned char)off;
				*d++ = (unsigned char)(off >> 8);
			}
			s += count;
			inlen = 0;
		}

		if (s >= end) break;
	}

	*d++ = 0x80;
	return (int)(d - a1stdest);
}
