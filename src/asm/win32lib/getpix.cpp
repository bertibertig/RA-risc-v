/*
 * Replaces WIN32LIB/DRAWBUFF/GETPIX.ASM.
 *
 * Buffer_Get_Pixel: returns the color at (x, y) of the view port. The coordinates are compared
 *   unsigned, so negative values count as outside.
 *   Quirk kept from the asm: outside the view port the routine returns the register it was comparing,
 *   i.e. x when x is out of range, otherwise y (when y is out of range) - not 0.
 *
 * Doubts: none.
 */
#include "gbuffer.h"

extern "C" int __cdecl Buffer_Get_Pixel(void *thisptr, int x, int y)
{
	GraphicViewPortClass *vp = (GraphicViewPortClass *)thisptr;
	if ((unsigned)x >= (unsigned)vp->Get_Width()) return x;
	if ((unsigned)y >= (unsigned)vp->Get_Height()) return y;
	unsigned stride = (unsigned)(vp->Get_Width() + vp->Get_XAdd() + vp->Get_Pitch());
	unsigned char *p = (unsigned char *)vp->Get_Offset() + x + (unsigned)y * stride;
	return *p;
}
