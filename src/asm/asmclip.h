/*
 * Shared helper for the C++ replacements of the WIN32LIB / CODE assembly routines (src/asm/).
 *
 * Many of the 1996 blitters clip a rectangle against a view port with the same "shld" trick:
 * for each corner they collect four sign bits into an outcode
 *     bit 3 = x < 0           bit 2 = x > width     (computed as: (x - (width + 1)) is not negative)
 *     bit 1 = y < 0           bit 0 = y > height
 * (the asm builds bits 2 and 0 as "x - (width+1) < 0" and then flips them with "xor cl,5").
 * The subtraction wraps like the 32-bit register arithmetic of the original, so huge values behave
 * exactly like on the x86.
 */
#ifndef RA_ASM_ASMCLIP_H
#define RA_ASM_ASMCLIP_H

#include <stdint.h>

/* sign bit of a 32-bit value, as "shld reg, value, 1" shifts it in */
static inline unsigned Asm_Sign(uint32_t v) { return (v >> 31) & 1u; }

/* Outcode of one corner (x, y) against a view port of width w and height h (see above). */
static inline unsigned Asm_Outcode(int x, int y, int w, int h)
{
	unsigned code = 0;
	code = (code << 1) | Asm_Sign((uint32_t)x);
	code = (code << 1) | Asm_Sign((uint32_t)x - ((uint32_t)w + 1u));
	code = (code << 1) | Asm_Sign((uint32_t)y);
	code = (code << 1) | Asm_Sign((uint32_t)y - ((uint32_t)h + 1u));
	return code ^ 5u;
}

enum {
	ASM_CLIP_LEFT = 8,   /* x < 0 */
	ASM_CLIP_RIGHT = 4,  /* x > width */
	ASM_CLIP_TOP = 2,    /* y < 0 */
	ASM_CLIP_BOTTOM = 1  /* y > height */
};

#endif
