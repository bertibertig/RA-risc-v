/*
 * Replaces WIN32LIB/DRAWBUFF/FILLRECT.ASM.
 *
 * Buffer_Fill_Rect: fills the rectangle between the corners (x1,y1) and (x2,y2) (both inclusive, any
 *   order) with one color, clipped to the view port.
 *   The asm declares the coordinates as WORD arguments and sign-extends them (movsx), so only the low
 *   16 bits of each int count.
 *   Clipping, exactly as in the asm: after sorting, a start coordinate >= the view port size rejects the
 *   rectangle; a negative start is moved to 0 (shortening the size); a size that runs past the right or
 *   bottom edge is shortened; a resulting size of 0 or larger than the view port (also: negative, as the
 *   compare is unsigned) rejects it.
 *
 * Doubts: none (the dword/byte split of the asm only affects speed).
 */
#include "gbuffer.h"

extern "C" void __cdecl Buffer_Fill_Rect(void *thisptr, int sx, int sy, int dx, int dy, unsigned char color)
{
	GraphicViewPortClass *vp = (GraphicViewPortClass *)thisptr;
	int vpwidth = vp->Get_Width();
	int vpheight = vp->Get_Height();
	int vpxadd = vp->Get_XAdd() + vp->Get_Pitch();
	int bpr = vpwidth + vpxadd;

	int x = (short)sx, y = (short)sy;
	int x2 = (short)dx, y2 = (short)dy;
	int t;
	if (!(x < x2)) { t = x; x = x2; x2 = t; }
	int w = x2 - x;
	if (!(y < y2)) { t = y; y = y2; y2 = t; }
	int h = y2 - y;
	w++;
	h++;

	if (x >= vpwidth) return;                       /* signed "jge" */
	if (!((unsigned)x < (unsigned)vpwidth)) {        /* "jb" failed: x is negative */
		w += x;
		x = 0;
	}
	if (y >= vpheight) return;
	if (!((unsigned)y < (unsigned)vpheight)) {
		h += y;
		y = 0;
	}
	t = vpwidth - x - w;
	if (t < 0) w += t;
	t = vpheight - y - h;
	if (t < 0) h += t;

	if (w == 0 || h == 0) return;
	if ((unsigned)w > (unsigned)vpwidth) return;
	if ((unsigned)h > (unsigned)vpheight) return;

	unsigned char *dst = (unsigned char *)vp->Get_Offset() + (unsigned)y * (unsigned)bpr + x;
	int skip = vpxadd - (w - vpwidth);   /* = bytes from the end of one filled row to the next */
	for (; h > 0; h--) {
		for (int i = 0; i < w; i++) dst[i] = color;
		dst += w + skip;
	}
}
