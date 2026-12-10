/*
 * Replaces WIN32LIB/MEM/MEM_COPY.ASM (declared extern "C" in WIN32LIB/INCLUDE/MEMFLAG.H).
 *
 * Mem_Copy(source, dest, bytes)
 *   Copies `bytes` bytes; overlapping areas are handled like memmove (the asm copies forwards when the
 *   source lies above the destination, backwards otherwise). Does nothing if source == dest or either
 *   pointer is NULL.
 *
 * Doubt: the asm compares the two pointers and the small-count test (< 14) as signed numbers. That only
 * changes the copy direction for areas that cannot overlap, or for "negative" (>= 2 GB) counts, which
 * would crash the asm anyway; memmove gives the same bytes in every case that works there.
 */
#include <string.h>
#include <wwstd.h>
#include <memflag.h>

extern "C" void __cdecl Mem_Copy(void const *source, void *dest, unsigned long bytes_to_copy)
{
	if (source == dest || source == NULL || dest == NULL) return;
	memmove(dest, source, bytes_to_copy);
}
