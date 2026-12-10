/*
 * Replaces WIN32LIB/DRAWBUFF/TOBUFF.ASM.
 *
 * Buffer_To_Buffer: copies a rectangle (x, y, w, h) of the view port into a linear buffer whose rows
 *   are w bytes long. The rectangle is clipped to the view port (outcode clipping, see asm/asmclip.h);
 *   when the left/top edge is clipped, the data lands at the matching offset inside the buffer, so the
 *   buffer always has the layout of the unclipped rectangle. Nothing is copied when w * (clipped height)
 *   exceeds buffer_size.
 *
 * Doubts: the asm leaves eax unchanged on some exits and does not set a meaningful return value
 *   (eax holds the clipped width after a copy, garbage otherwise). No caller uses it; this version
 *   returns the clipped width after a copy and 0 otherwise.
 */
#include "gbuffer.h"
#include "asm/asmclip.h"

extern "C" long __cdecl Buffer_To_Buffer(void *thisptr, int x, int y, int w, int h, void *buff, long size)
{
	GraphicViewPortClass *vp = (GraphicViewPortClass *)thisptr;
	int dest_x1 = 0, dest_y1 = 0;
	int x1 = (int)((unsigned)x + (unsigned)w);
	int y1 = (int)((unsigned)y + (unsigned)h);
	unsigned c0 = Asm_Outcode(x, y, vp->Get_Width(), vp->Get_Height());
	unsigned c1 = Asm_Outcode(x1, y1, vp->Get_Width(), vp->Get_Height());
	if (c0 & c1) return 0;
	if (c0 | c1) {
		if (c0 & ASM_CLIP_LEFT) { dest_x1 = -x; x = 0; }
		if (c0 & ASM_CLIP_TOP) { dest_y1 = -y; y = 0; }
		if (c1 & ASM_CLIP_RIGHT) x1 = vp->Get_Width();
		if (c1 & ASM_CLIP_BOTTOM) y1 = vp->Get_Height();
	}

	int stride = vp->Get_XAdd() + vp->Get_Width() + vp->Get_Pitch();
	unsigned char *src = (unsigned char *)vp->Get_Offset() + x + (unsigned)stride * (unsigned)y;
	int scr_adjust = stride + x - x1;
	int dest_adjust = w - x1 + x;
	unsigned char *dst = (unsigned char *)buff + (unsigned)dest_y1 * (unsigned)w + dest_x1;

	int rows = y1 - y;
	if (rows <= 0) return 0;
	int cols = x1 - x;
	if (cols <= 0) return 0;
	if ((int)((unsigned)w * (unsigned)rows) > (int)size) return 0;   /* "imul / cmp / jg": signed compare */

	for (; rows > 0; rows--) {
		for (int i = 0; i < cols; i++) dst[i] = src[i];
		src += cols + scr_adjust;
		dst += cols + dest_adjust;
	}
	return cols;
}
