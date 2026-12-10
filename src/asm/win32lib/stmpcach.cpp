/*
 * Replaces WIN32LIB/DRAWBUFF/STMPCACH.ASM (Cache_Copy_Icon and Is_Icon_Cached; the other names the asm
 * declares global live in ICONCACH.CPP or are not referenced).
 *
 * These two were Watcom register-convention routines (Cache_Copy_Icon_ / Is_Icon_Cached_, arguments in
 * eax, edx, ebx); the header declares them extern "C" without __cdecl, which here is plain C linkage.
 *
 * Cache_Copy_Icon: copies one 24x24 icon (576 bytes, rows of 24) into a surface with the given pitch.
 * Is_Icon_Cached: looks an icon up in the video-memory icon cache. Returns its cache slot, or -1 when
 *   the set is not registered, the icon number is out of range or caching fails; caches it on the fly
 *   when a free slot exists (returning the negative value of Get_Free_Cache_Slot when there is none).
 *   The icon number goes through the icon map like in STAMP.ASM (low byte replaced). IconListOffset is
 *   a byte offset into IconCacheLookup (shorts).
 *
 * Doubts: the "not registered" path returns the -1 that Is_Stamp_Registered_ left in eax; the
 *   "out of range" compare is signed (jl), as in the asm.
 */
#include "gbuffer.h"
#include "iconcach.h"
#include "asm/win32lib/stamp_state.h"
#include <string.h>

using namespace AsmStamp;

extern "C" {
extern IconSetType IconSetList[];
extern short IconCacheLookup[];
}

#define ICON_WIDTH 24
#define ICON_HEIGHT 24

extern "C" void Cache_Copy_Icon(void const *icon_ptr, void *dest, int pitch)
{
	const unsigned char *src = (const unsigned char *)icon_ptr;
	unsigned char *dst = (unsigned char *)dest;
	for (int line = 0; line < ICON_HEIGHT; line++) {
		memcpy(dst, src, ICON_WIDTH);
		src += ICON_WIDTH;
		dst += pitch;
	}
}

extern "C" int Is_Icon_Cached(void const *icon_data, int icon)
{
	if (icon_data == 0) return -1;
	if (LastIconset != icon_data) Init_Stamps(icon_data);
	unsigned num = (unsigned)icon;
	if (MapPtr != 0) num = (num & ~0xFFu) | MapPtr[num];
	if (!((int)num < (int)IconCount)) return -1;

	/* Is_Stamp_Registered_ */
	IconSetType *set = 0;
	for (int i = 0; i < MAX_ICON_SETS; i++) {
		if ((void const *)IconSetList[i].IconSetPtr == icon_data) {
			set = &IconSetList[i];
			break;
		}
	}
	if (set == 0) return -1;

	int entry = set->IconListOffset + (int)num * 2;   /* byte offset into IconCacheLookup */
	short *slot = (short *)((char *)IconCacheLookup + entry);
	if (*slot != -1) return (unsigned short)*slot;

	int free_slot = Get_Free_Cache_Slot();
	if (free_slot < 0) return free_slot;
	void *icon_ptr = (void *)(StampPtr + num * IconSize);
	if (!Cache_New_Icon(free_slot, icon_ptr)) return -1;
	*slot = (short)free_slot;
	return free_slot & 0xFFFF;
}
