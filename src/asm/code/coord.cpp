/*
 * Replaces the Watcom inline assembly (#pragma aux) for calcx / calcy in CODE/COORD.CPP
 * (declared there as "extern int calcx(signed short, short distance)", same for calcy).
 *
 * calcx(value, distance)  (value * distance) / 128 for Move_Point: the 32-bit product of the two 16-bit
 *                         numbers is doubled and bits 8..23 are taken (imul bx; shl ax,1; rcl dx,1;
 *                         mov al,ah; mov ah,dl), i.e. 16 bits of product >> 7
 * calcy(value, distance)  the same, negated (the sine table is upside down)
 *
 * The asm only computes AX (cwd fills DX, not the top of EAX), so the upper 16 bits of its int result
 * were whatever was in EAX. Here the 16-bit result is sign-extended. Doubt: only the low 16 bits are
 * meaningful; both callers (Move_Point) add the result to a short, where the two are identical.
 */

extern int calcx(signed short, short distance);
extern int calcy(signed short, short distance);

static inline unsigned short Calc_Word(signed short value, short distance)
{
	unsigned int product = (unsigned int)((int)value * (int)distance);
	return (unsigned short)((product << 1) >> 8);
}

int calcx(signed short value, short distance)
{
	return (int)(short)Calc_Word(value, distance);
}

int calcy(signed short value, short distance)
{
	return (int)(short)(unsigned short)(0U - Calc_Word(value, distance));
}
