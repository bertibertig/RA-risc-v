/*
 * Replaces WIN32LIB/MISC/REVERSE.ASM (declared extern "C" in WIN32LIB/INCLUDE/MISC.H).
 *
 * Reverse_Long(number)   byte order of a 32-bit value reversed (Motorola <-> Intel, used for IFF files)
 * Reverse_Short(number)  the two bytes of a 16-bit value swapped
 * Swap_Long(number)      the two 16-bit halves of a 32-bit value swapped (ror eax,16)
 */
#include <wwstd.h>
#include <misc.h>

extern "C" long __cdecl Reverse_Long(long number)
{
	unsigned long v = (unsigned long)number & 0xFFFFFFFFUL;
	return (long)(((v & 0x000000FFUL) << 24) | ((v & 0x0000FF00UL) << 8) |
	              ((v & 0x00FF0000UL) >> 8)  | ((v & 0xFF000000UL) >> 24));
}

extern "C" short __cdecl Reverse_Short(short number)
{
	unsigned short v = (unsigned short)number;
	return (short)(unsigned short)((v << 8) | (v >> 8));
}

extern "C" long __cdecl Swap_Long(long number)
{
	unsigned long v = (unsigned long)number & 0xFFFFFFFFUL;
	return (long)((v << 16) | (v >> 16));
}
