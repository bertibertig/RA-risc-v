/*
 * Replaces WIN32LIB/MISC/FADING.ASM.
 *
 * Build_Fading_Table: builds a 256-byte remap table that moves every color a fraction "frac"/256 of
 *   the way toward palette color "color" (6-bit VGA palette, 3 bytes per color). Entry 0 stays 0.
 *   For each color 1..255 the ideal RGB is computed with the asm's byte arithmetic:
 *     diff = (signed char)(c - target); ideal = c - high byte of (diff * (frac/2) * 2)   (all mod 256)
 *   and then the palette color 1..255 (never 0, never the color itself) with the smallest sum of
 *   squared (signed byte) differences is chosen; on equal distance the LATER color wins, an exact match
 *   stops the search. frac >= 256 (unsigned) is treated as 255. Returns dest.
 *
 * Doubts: none.
 */
#include "gbuffer.h"
#include "misc.h"

static unsigned char Ideal(unsigned char c, unsigned char target, unsigned char half)
{
	signed char diff = (signed char)(unsigned char)(c - target);
	short prod = (short)((int)diff * (int)(signed char)half);   /* imul dl: ax = al * dl */
	unsigned short twice = (unsigned short)((unsigned short)prod << 1);
	return (unsigned char)(c - (unsigned char)(twice >> 8));
}

static unsigned Square(unsigned char a, unsigned char b)
{
	signed char d = (signed char)(unsigned char)(a - b);
	return (unsigned)((int)d * (int)d);   /* imul ah: ax = al * ah, upper half of eax is 0 */
}

void * __cdecl Build_Fading_Table(void const *palette, void const *dest, long int color, long int frac)
{
	if (palette == 0 || dest == 0) return (void *)dest;
	const unsigned char *pal = (const unsigned char *)palette;
	unsigned char *out = (unsigned char *)dest;
	if ((unsigned long)frac >= 0x100) frac = 0xFF;

	const unsigned char *t = pal + (unsigned)color * 3;
	unsigned char targetred = t[0], targetgreen = t[1], targetblue = t[2];
	unsigned char half = (unsigned char)((unsigned)frac >> 1);

	out[0] = 0;
	for (unsigned index = 1; index <= 255; index++) {
		const unsigned char *p = pal + index * 3;
		unsigned char idealred = Ideal(p[0], targetred, half);
		unsigned char idealgreen = Ideal(p[1], targetgreen, half);
		unsigned char idealblue = Ideal(p[2], targetblue, half);

		unsigned char matchcolor = (unsigned char)color;
		unsigned matchvalue = 0xFFFFFFFFu;
		for (unsigned cand = 1; cand <= 255; cand++) {
			if (cand == index) continue;
			const unsigned char *q = pal + cand * 3;
			unsigned dist = Square(q[0], idealred) + Square(q[1], idealgreen) + Square(q[2], idealblue);
			if (dist == 0) {
				matchcolor = (unsigned char)cand;
				break;
			}
			if (dist <= matchvalue) {
				matchvalue = dist;
				matchcolor = (unsigned char)cand;
			}
		}
		out[index] = matchcolor;
	}
	return (void *)dest;
}
