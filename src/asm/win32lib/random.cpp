/*
 * Replaces WIN32LIB/MISC/RANDOM.ASM (declared extern "C" in WIN32LIB/INCLUDE/MISC.H; RandNumb is declared
 * "extern long RandNumb" in CODE/INIT.CPP, which seeds it).
 *
 * RandNumb          the generator state, 0x12349876 at start (asm DATASEG)
 * Random()          the old Westwood 8-bit shift-register generator: shifts and mixes the low three bytes
 *                   of RandNumb exactly as the asm's shr/rcl/sbb/rcr sequence and returns byte0 ^ byte1
 * Get_Random_Mask() the smallest all-ones bit mask (2^n - 1) covering maxval; 1 for maxval 0
 *
 * RandNumb is handled as bytes in memory order (little-endian on both targets, as on x86).
 * Doubt: Get_Random_Mask for maxval with bit 31 set: the asm shifts by 32, which x86 treats as a shift by 0,
 * giving 1 - 1 = 0. Kept. (The C library random() is not involved: Westwood's random() lives in
 * WIN32LIB/MISC/IRANDOM.CPP and watcom_gcc.h renames it to ww_random.)
 */
#include <wwstd.h>
#include <misc.h>

extern "C" {
long RandNumb = 0x12349876;
}

extern "C" unsigned char __cdecl Random(void)
{
	unsigned char *b = (unsigned char *)&RandNumb;
	unsigned int carry, t;
	unsigned char al = b[0];

	al >>= 1;				// shr al,1
	carry = al & 1;				// shr al,1 (carry = bit shifted out)
	al >>= 1;
	t = b[2];				// rcl [esi+2],1
	b[2] = (unsigned char)((t << 1) | carry);
	carry = t >> 7;
	t = b[1];				// rcl [esi+1],1
	b[1] = (unsigned char)((t << 1) | carry);
	carry = t >> 7;
	carry ^= 1;				// cmc
	t = (unsigned int)al - b[0] - carry;	// sbb al,[esi]
	al = (unsigned char)t;
	carry = al & 1;				// shr al,1
	b[0] = (unsigned char)((b[0] >> 1) | (carry << 7));	// rcr [esi],1
	return (unsigned char)(b[0] ^ b[1]);
}

extern "C" int __cdecl Get_Random_Mask(int maxval)
{
	unsigned int v = (unsigned int)maxval;
	if (v == 0) return 1;
	int bit = 31;
	while (!(v & 0x80000000U)) { v <<= 1; bit--; }	// bsr
	int shift = (bit + 1) & 31;			// x86 masks the shift count to 5 bits
	return (int)((1U << shift) - 1U);
}
