/*
 * Replaces WIN32LIB/DRAWBUFF/REMAP.ASM.
 *
 * Buffer_Remap: replaces every pixel of a rectangle (x, y, width, height) of the view port by
 *   remap[pixel]. The rectangle is clipped to the view port first (outcode clipping, see asm/asmclip.h);
 *   nothing happens without a remap table or when the clipped rectangle is empty.
 *
 * Doubts: none.
 */
#include "gbuffer.h"
#include "asm/asmclip.h"

extern "C" VOID __cdecl Buffer_Remap(void *thisptr, int sx, int sy, int width, int height, void *remap)
{
	if (remap == 0) return;
	GraphicViewPortClass *vp = (GraphicViewPortClass *)thisptr;
	const unsigned char *table = (const unsigned char *)remap;

	int x0 = sx, y0 = sy;
	int x1 = (int)((unsigned)sx + (unsigned)width);
	int y1 = (int)((unsigned)sy + (unsigned)height);
	unsigned c0 = Asm_Outcode(x0, y0, vp->Get_Width(), vp->Get_Height());
	unsigned c1 = Asm_Outcode(x1, y1, vp->Get_Width(), vp->Get_Height());
	if (c0 & c1) return;
	if (c0 | c1) {
		if (c0 & ASM_CLIP_LEFT) x0 = 0;
		if (c0 & ASM_CLIP_TOP) y0 = 0;
		if (c1 & ASM_CLIP_RIGHT) x1 = vp->Get_Width();
		if (c1 & ASM_CLIP_BOTTOM) y1 = vp->Get_Height();
	}

	int stride = vp->Get_XAdd() + vp->Get_Width() + vp->Get_Pitch();
	int w = x1 - x0;
	if (w <= 0) return;
	int h = y1 - y0;
	if (h <= 0) return;
	unsigned char *dst = (unsigned char *)vp->Get_Offset() + x0 + (unsigned)stride * (unsigned)y0;
	for (; h > 0; h--) {
		for (int i = 0; i < w; i++) dst[i] = table[dst[i]];
		dst += stride;
	}
}
