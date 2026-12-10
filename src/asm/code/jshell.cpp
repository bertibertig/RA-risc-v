/*
 * Replaces the Watcom inline assembly (#pragma aux) in CODE/JSHELL.H and the out-of-line Bound() it
 * declares. The C++ declarations in JSHELL.H are what callers use.
 *
 * Set_Bit(array, bit, value)   clears bit number `bit` of a bit array, then sets it if value != 0
 * Get_Bit(array, bit)          returns that bit as 0 or 1
 * First_False_Bit(array)       index of the first 0 bit (scans 32 bits at a time, no length limit)
 * Bound(int, int, int)         clamps a value to min..max - see below
 * Fixed_To_Cardinal(base, fixed)  base * fixed / 256, rounded; results >= 0xFFFF00 saturate to 0xFFFF
 * Cardinal_To_Fixed(base, cardinal)  cardinal * 256 / base (truncated); returns cardinal if base is 0
 * outportb(port, data)         x86 port output: nothing to do on the port's targets
 *
 * The bit arrays are arrays of little-endian 32-bit words in the asm (bt/bts on [esi+ebx*4]); on a
 * little-endian machine bit n is bit (n & 7) of byte n / 8, so plain byte access gives the same bits
 * without alignment requirements. The bit number is used unsigned (shr), as in the asm.
 *
 * Bound: the asm version in JSHELL.H is under #ifdef OBSOLETE (it swapped min and max if given in the
 * wrong order). Watcom instantiated the declaration "int Bound(signed int, signed int, signed int)" from
 * the template above it, so the template's semantics are used: below min -> min, above max -> max.
 *
 * Fixed_To_Cardinal: the product is 32-bit (mul keeps edx:eax, only eax is used), so huge products wrap
 * exactly as on x86. Cardinal_To_Fixed: cardinal << 8 is also 32-bit before the divide.
 */
#include <stdint.h>

/* The declarations from CODE/JSHELL.H. That header needs most of the game's headers (FUNCTION.H) before
   it, so they are repeated here; the C++ linkage and types must stay identical to JSHELL.H. */
void Set_Bit(void *array, int bit, int value);
int Get_Bit(void const *array, int bit);
int First_False_Bit(void const *array);
int Bound(signed int, signed int, signed int);
unsigned Fixed_To_Cardinal(unsigned base, unsigned fixed);
unsigned Cardinal_To_Fixed(unsigned base, unsigned cardinal);
extern void outportb(int port, unsigned char data);

void Set_Bit(void *array, int bit, int value)
{
	unsigned char *p = (unsigned char *)array + ((unsigned int)bit >> 3);
	unsigned char mask = (unsigned char)(1 << (bit & 7));
	*p &= (unsigned char)~mask;
	if (value) *p |= mask;
}

int Get_Bit(void const *array, int bit)
{
	const unsigned char *p = (const unsigned char *)array + ((unsigned int)bit >> 3);
	return (*p >> (bit & 7)) & 1;
}

int First_False_Bit(void const *array)
{
	const unsigned char *p = (const unsigned char *)array;
	int base = 0;
	for (;;) {
		uint32_t word = (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
		word = ~word;
		if (word != 0) {
			int bit = 0;
			while (!(word & 1)) { word >>= 1; bit++; }	// bsf
			return base + bit;
		}
		base += 32;
		p += 4;
	}
}

int Bound(signed int original, signed int minval, signed int maxval)
{
	if (original < minval) return minval;
	if (original > maxval) return maxval;
	return original;
}

unsigned Fixed_To_Cardinal(unsigned base, unsigned fixed)
{
	uint32_t value = (uint32_t)base * (uint32_t)fixed + 0x80U;
	if (value & 0xFF000000U) value = 0x00FFFFFFU;
	return value >> 8;
}

unsigned Cardinal_To_Fixed(unsigned base, unsigned cardinal)
{
	if (base == 0) return cardinal;
	return (uint32_t)((uint32_t)cardinal << 8) / (uint32_t)base;
}

void outportb(int port, unsigned char data)
{
	(void)port;
	(void)data;
}
