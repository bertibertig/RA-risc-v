/*
 * Replaces WIN32LIB/DRAWBUFF/PUTPIX.ASM.
 *
 * Buffer_Put_Pixel: writes one color at (x, y) if the point lies inside the view port
 *   (unsigned compare, so negative coordinates are rejected).
 *
 * Doubts: none.
 */
#include "gbuffer.h"

extern "C" void __cdecl Buffer_Put_Pixel(void *thisptr, int x, int y, unsigned char color)
{
	GraphicViewPortClass *vp = (GraphicViewPortClass *)thisptr;
	if ((unsigned)x >= (unsigned)vp->Get_Width()) return;
	if ((unsigned)y >= (unsigned)vp->Get_Height()) return;
	unsigned stride = (unsigned)(vp->Get_Width() + vp->Get_XAdd() + vp->Get_Pitch());
	unsigned char *p = (unsigned char *)vp->Get_Offset() + x + (unsigned)y * stride;
	*p = color;
}
