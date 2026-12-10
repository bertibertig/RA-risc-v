/*
 * Replaces WIN32LIB/DRAWBUFF/TOPAGE.ASM.
 *
 * Buffer_To_Page: copies a linear buffer holding a w x h picture (rows of w bytes) into the view port
 *   at (x, y); the opposite of Buffer_To_Buffer. The target rectangle is clipped to the view port
 *   (outcode clipping, see asm/asmclip.h); clipping the left/top edge skips the matching part of the
 *   source. Color 0 is copied like any other color (the transparent variant is disabled in the asm by
 *   "TRANSP equ 0").
 *
 * Doubts: the asm preserves eax (USES eax), so the "long" result is whatever the caller had in eax.
 *   No caller uses it; this version returns 0.
 */
#include "gbuffer.h"
#include "asm/asmclip.h"

extern "C" long __cdecl Buffer_To_Page(int x, int y, int w, int h, void *Buffer, void *view)
{
	if (Buffer == 0) return 0;
	GraphicViewPortClass *vp = (GraphicViewPortClass *)view;
	int scr_x = 0, scr_y = 0;
	int x1 = (int)((unsigned)x + (unsigned)w);
	int y1 = (int)((unsigned)y + (unsigned)h);
	unsigned c0 = Asm_Outcode(x, y, vp->Get_Width(), vp->Get_Height());
	unsigned c1 = Asm_Outcode(x1, y1, vp->Get_Width(), vp->Get_Height());
	if (c0 & c1) return 0;
	if (c0 | c1) {
		if (c0 & ASM_CLIP_LEFT) { scr_x = -x; x = 0; }
		if (c0 & ASM_CLIP_TOP) { scr_y = -y; y = 0; }
		if (c1 & ASM_CLIP_RIGHT) x1 = vp->Get_Width();
		if (c1 & ASM_CLIP_BOTTOM) y1 = vp->Get_Height();
	}

	int stride = vp->Get_XAdd() + vp->Get_Width() + vp->Get_Pitch();
	unsigned char *dst = (unsigned char *)vp->Get_Offset() + x + (unsigned)stride * (unsigned)y;
	int dest_adjust = stride + x - x1;
	int scr_adjust = w - x1 + x;
	unsigned char *src = (unsigned char *)Buffer + (unsigned)scr_y * (unsigned)w + scr_x;

	int rows = y1 - y;
	if (rows <= 0) return 0;
	int cols = x1 - x;
	if (cols <= 0) return 0;

	for (; rows > 0; rows--) {
		for (int i = 0; i < cols; i++) dst[i] = src[i];
		src += cols + scr_adjust;
		dst += cols + dest_adjust;
	}
	return 0;
}
