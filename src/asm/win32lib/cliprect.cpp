/*
 * Replaces WIN32LIB/MISC/CLIPRECT.ASM.
 *
 * Clip_Rect: clips the rectangle (*x, *y, *w, *h) to 0..width / 0..height in place (outcode clipping, see
 *   asm/asmclip.h). Returns -1 when the rectangle is completely outside (or the clipped size becomes
 *   <= 0 on the right/bottom edge), 0 when nothing had to be clipped and 1 when it was clipped.
 *   A clipped left/top edge sets the coordinate to 0 and adds its old (negative) value to the size; a
 *   clipped right/bottom edge sets the size to width - x / height - y.
 * Confine_Rect: moves (*x, *y) so that a w x h rectangle lies inside width x height. Returns 1 if a
 *   coordinate was changed - and also when x or y is exactly 0 (quirk kept: the asm's "inside" test
 *   needs x > 0 and x + w <= width) - else 0. A rectangle that is too big ends up at x = 0 or shifted
 *   left, depending on the sign tests below.
 *
 * Doubts: none.
 */
#include "gbuffer.h"
#include "misc.h"
#include "asm/asmclip.h"

int __cdecl Clip_Rect(int *x, int *y, int *dw, int *dh, int width, int height)
{
	int x0 = *x, y0 = *y;
	int x1 = (int)((unsigned)x0 + (unsigned)*dw);
	int y1 = (int)((unsigned)y0 + (unsigned)*dh);
	unsigned c0 = Asm_Outcode(x0, y0, width, height);
	unsigned c1 = Asm_Outcode(x1, y1, width, height);
	if (c0 & c1) return -1;
	if ((c0 | c1) == 0) return 0;
	if (c0 & ASM_CLIP_LEFT) {
		int old = *x;
		*x = 0;
		*dw += old;
	}
	if (c0 & ASM_CLIP_TOP) {
		int old = *y;
		*y = 0;
		*dh += old;
	}
	if (c1 & ASM_CLIP_RIGHT) {
		int v = (int)((unsigned)width - (unsigned)*x);
		*dw = v;
		if (v <= 0) return -1;
	}
	if (c1 & ASM_CLIP_BOTTOM) {
		int v = (int)((unsigned)height - (unsigned)*y);
		*dh = v;
		if (v <= 0) return -1;
	}
	return 1;
}

int __cdecl Confine_Rect(int *x, int *y, int dw, int dh, int width, int height)
{
	int result = 0;
	int neg = (int)(0u - (unsigned)*x);
	int over = (int)((unsigned)*x + (unsigned)dw - (unsigned)width - 1u);
	if (!((neg & over) < 0)) {
		result = 1;
		if (neg < 0) {
			*x -= over + 1;
		} else {
			*x = 0;
		}
	}
	neg = (int)(0u - (unsigned)*y);
	over = (int)((unsigned)*y + (unsigned)dh - (unsigned)height - 1u);
	if (!((neg & over) < 0)) {
		result = 1;
		if (neg < 0) {
			*y -= over + 1;
		} else {
			*y = 0;
		}
	}
	return result;
}
