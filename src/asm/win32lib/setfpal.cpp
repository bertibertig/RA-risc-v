/*
 * Replaces WIN32LIB/FONT/SETFPAL.ASM.
 *
 * Set_Font_Palette_Range: copies the colors palette[0 .. end-start] into the font color translation
 *   table ColorXlat (defined in src/asm/code/2txtprnt.cpp): entry start+i for the low nibble and
 *   entry (start+i)*16 for the high nibble of the 4-bit font pixels. start and end are masked to 0..15;
 *   nothing happens when end < start.
 *
 * Doubts: none.
 */
#include "gbuffer.h"
#include "font.h"

extern "C" unsigned char ColorXlat[];

void __cdecl Set_Font_Palette_Range(void const *palette, INT start_idx, INT end_idx)
{
	const unsigned char *pal = (const unsigned char *)palette;
	int start = start_idx & 0x0F;
	int end = end_idx & 0x0F;
	if (end < start) return;
	for (int i = 0; i <= end - start; i++) {
		unsigned char c = pal[i];
		ColorXlat[start + i] = c;
		ColorXlat[(start + i) << 4] = c;
	}
}
