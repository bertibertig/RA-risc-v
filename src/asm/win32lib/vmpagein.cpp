/*
 * Replaces WIN32LIB/MEM/VMPAGEIN.ASM (declared extern "C" in WIN32LIB/INCLUDE/MEMFLAG.H).
 *
 * Force_VM_Page_In(buffer, length)
 *   Under Windows 95 this touched one byte in every 4 KB page of the buffer (add [edi],0) so the pages were
 *   swapped in before time-critical use (e.g. sound). There is no virtual memory on the port's targets;
 *   the loop is kept as a harmless read of each page (a volatile read, not a read-modify-write, so it can
 *   never race with an audio thread writing the same buffer on the host).
 */
#include <wwstd.h>
#include <memflag.h>

extern "C" void __cdecl Force_VM_Page_In(void *buffer, int length)
{
	volatile const unsigned char *p = (volatile const unsigned char *)buffer;
	if (length == 0) return;
	do {
		(void)*p;
		p += 4096;
		length -= 4096;
	} while (length > 0);
}
