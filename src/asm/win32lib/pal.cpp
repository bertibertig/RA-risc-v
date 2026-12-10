/*
 * Replaces WIN32LIB/PALETTE/PAL.ASM (declared in WIN32LIB/INCLUDE/PALETTE.H, extern "C").
 *
 * CurrentPalette[768]        copy of the palette last set (asm: 768 bytes of 255)
 * Set_Palette_Range(palette) copies the 768-byte palette into CurrentPalette and hands it to
 *                            Set_DD_Palette (WIN32LIB/MISC/DDRAW.CPP), which passes it on to (emulated)
 *                            DirectDraw - the Win95 path of the asm ("IF 1" branch).
 * PaletteTable and Bump_Color of the same file are not used by the game and are left out.
 */
#include <string.h>
#include <wwstd.h>
#include <misc.h>
#include <palette.h>

extern "C" unsigned char CurrentPalette[768];
unsigned char CurrentPalette[768] = {
#define P16 255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255
#define P256 P16,P16,P16,P16,P16,P16,P16,P16,P16,P16,P16,P16,P16,P16,P16,P16
	P256, P256, P256
#undef P256
#undef P16
};

extern "C" void __cdecl Set_Palette_Range(void *palette)
{
	memcpy(CurrentPalette, palette, 768);
	Set_DD_Palette(palette);
}
