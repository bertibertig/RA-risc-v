/*
 * Replaces WIN32LIB/DRAWBUFF/CLEAR.ASM.
 *
 * Buffer_Clear: fills the whole view port (Width x Height pixels) with one color, row by row; the
 *   step from one row to the next is Width + XAdd + Pitch. (The asm splits each row into bytes and
 *   dwords for speed; the result is the same as filling Width bytes.)
 *
 * Doubts: the asm loops with "dec edx / jnz", so a view port of height 0 would run 2^32 rows and crash;
 *   here a height <= 0 simply draws nothing.
 */
#include "gbuffer.h"

extern "C" void __cdecl Buffer_Clear(void *thisptr, unsigned char color)
{
	GraphicViewPortClass *vp = (GraphicViewPortClass *)thisptr;
	unsigned char *dst = (unsigned char *)vp->Get_Offset();
	int height = vp->Get_Height();
	int width = vp->Get_Width();
	int next = vp->Get_XAdd() + vp->Get_Pitch();

	for (; height > 0; height--) {
		for (int i = 0; i < width; i++) dst[i] = color;
		dst += width + next;
	}
}
