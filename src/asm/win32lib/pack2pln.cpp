/*
 * Replaces WIN32LIB/IFF/PACK2PLN.ASM (declared extern "C" in WIN32LIB/INCLUDE/IFF.H).
 *
 * Pack_2_Plane(buffer, pageptr, planebit)
 *   Builds one bit plane of a 320-pixel line for ILBM files: for each of the 320 source bytes, sets the
 *   next bit (most significant bit first) of the 40-byte buffer if (source byte & planebit) is non-zero.
 *
 * Doubt: the asm takes planebit as a 16-bit argument and uses only its low byte (al); that is kept here.
 */
#include <iff.h>

extern "C" void __cdecl Pack_2_Plane(void *buffer, void *pageptr, int planebit)
{
	unsigned char *dst = (unsigned char *)buffer;
	const unsigned char *src = (const unsigned char *)pageptr;
	const unsigned char mask = (unsigned char)planebit;

	for (int column = 0; column < 320; column++) {
		unsigned char bit = (unsigned char)(0x80 >> (column & 7));
		if (bit == 0x80) dst[column >> 3] = 0;
		if (mask & src[column]) dst[column >> 3] |= bit;
	}
}
