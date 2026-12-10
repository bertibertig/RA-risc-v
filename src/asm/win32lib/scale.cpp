/*
 * Replaces WIN32LIB/DRAWBUFF/SCALE.ASM.
 *
 * Linear_Scale_To_Linear: scales the rectangle (src_x, src_y, src_width, src_height) of one view port
 *   to (dst_x, dst_y, dst_width, dst_height) of another, optionally skipping color 0 (trans != 0) and/or
 *   passing every pixel through a remap table.
 *   - Clipping (outcode clipping, see asm/asmclip.h), first against the source view port, then against
 *     the destination. A clipped edge on one side recomputes the other side's coordinate with 64-bit
 *     multiply / truncating divide (imul / idiv), e.g. dst_x0 = (0 - src_x) * dst_width / src_width + dst_x.
 *   - Stepping: horizontally a 16.16 fixed point step (src_width << 16) / dst_width; the fraction is kept
 *     in a 16-bit accumulator that starts at 0 on every row, a carry out of it advances one more source
 *     pixel. Vertically an integer step src_height / dst_height rows plus a Bresenham accumulator that
 *     starts at -dst_height and adds the remainder; when it becomes > 0 one more row is skipped and
 *     dst_height is subtracted. Both steps use the UNclipped sizes; the accumulators always start fresh
 *     at the clipped corner (quirks kept).
 *   - Nothing is drawn if any of the four sizes is 0.
 *
 * Doubts: the dividends are built like the asm (edx = 0, so src_width << 16 and src_height are taken as
 *   unsigned 32-bit numbers); negative sizes would differ from a "natural" C version but behave like the
 *   original. An idiv overflow (#DE on x86) is not reproduced. The BOOL result is not set by the asm
 *   (eax is preserved); this version returns 0.
 */
#include "gbuffer.h"
#include "asm/asmclip.h"

/* (a * b) / c with a 64-bit product and truncation toward zero, like imul + idiv */
static int Mul_Div(int a, int b, int c)
{
	int64_t p = (int64_t)a * (int64_t)b;
	return (int)(p / (int64_t)c);
}

extern "C" BOOL __cdecl Linear_Scale_To_Linear(void *thisptr, void *dest, int src_x, int src_y, int dst_x, int dst_y,
	int src_width, int src_height, int dst_width, int dst_height, BOOL trans, char *remap)
{
	if (dst_width == 0 || dst_height == 0 || src_width == 0 || src_height == 0) return 0;
	GraphicViewPortClass *svp = (GraphicViewPortClass *)thisptr;
	GraphicViewPortClass *dvp = (GraphicViewPortClass *)dest;

	int src_x0 = src_x, src_y0 = src_y;
	int src_x1 = (int)((unsigned)src_x + (unsigned)src_width);
	int src_y1 = (int)((unsigned)src_y + (unsigned)src_height);
	int dst_x0 = dst_x, dst_y0 = dst_y;
	int dst_x1 = (int)((unsigned)dst_x + (unsigned)dst_width);
	int dst_y1 = (int)((unsigned)dst_y + (unsigned)dst_height);

	/* clip against the source view port */
	unsigned c0 = Asm_Outcode(src_x0, src_y0, svp->Get_Width(), svp->Get_Height());
	unsigned c1 = Asm_Outcode(src_x1, src_y1, svp->Get_Width(), svp->Get_Height());
	if (c0 & c1) return 0;
	if (c0 | c1) {
		if (c0 & ASM_CLIP_LEFT) {
			src_x0 = 0;
			dst_x0 = Mul_Div(-src_x, dst_width, src_width) + dst_x;
		}
		if (c0 & ASM_CLIP_TOP) {
			src_y0 = 0;
			dst_y0 = Mul_Div(-src_y, dst_height, src_height) + dst_y;
		}
		if (c1 & ASM_CLIP_RIGHT) {
			src_x1 = svp->Get_Width();
			dst_x1 = Mul_Div(src_x1 - src_x, dst_width, src_width) + dst_x;
		}
		if (c1 & ASM_CLIP_BOTTOM) {
			src_y1 = svp->Get_Height();
			dst_y1 = Mul_Div(src_y1 - src_y, dst_height, src_height) + dst_y;
		}
	}

	/* clip against the destination view port */
	c0 = Asm_Outcode(dst_x0, dst_y0, dvp->Get_Width(), dvp->Get_Height());
	c1 = Asm_Outcode(dst_x1, dst_y1, dvp->Get_Width(), dvp->Get_Height());
	if (c0 & c1) return 0;
	if (c0 | c1) {
		if (c0 & ASM_CLIP_LEFT) {
			dst_x0 = 0;
			src_x0 = Mul_Div(-dst_x, src_width, dst_width) + src_x;
		}
		if (c0 & ASM_CLIP_TOP) {
			dst_y0 = 0;
			src_y0 = Mul_Div(-dst_y, src_height, dst_height) + src_y;
		}
		if (c1 & ASM_CLIP_RIGHT) {
			dst_x1 = dvp->Get_Width();
			src_x1 = Mul_Div(dst_x1 - dst_x, src_width, dst_width) + src_x;
		}
		if (c1 & ASM_CLIP_BOTTOM) {
			dst_y1 = dvp->Get_Height();
			src_y1 = Mul_Div(dst_y1 - dst_y, src_height, dst_height) + src_y;
		}
	}
	(void)src_x1;
	(void)src_y1;

	int src_win_width = svp->Get_XAdd() + svp->Get_Width() + svp->Get_Pitch();
	unsigned char *src = (unsigned char *)svp->Get_Offset() + (unsigned)src_win_width * (unsigned)src_y0 + src_x0;
	int dst_win_width = dvp->Get_XAdd() + dvp->Get_Width() + dvp->Get_Pitch();
	unsigned char *dst = (unsigned char *)dvp->Get_Offset() + (unsigned)dst_win_width * (unsigned)dst_y0 + dst_x0;

	/* vertical step: whole rows + Bresenham remainder (dividend zero-extended, signed divide) */
	int64_t yq = (int64_t)(uint32_t)src_height / (int64_t)dst_height;
	int64_t yr = (int64_t)(uint32_t)src_height % (int64_t)dst_height;
	int dy_intr = (int)((unsigned)(int)yq * (unsigned)src_win_width);
	int dy_frac = (int)yr;
	int dy_acc = -dst_height;

	/* horizontal step: 16.16 fixed point */
	int64_t xq = (int64_t)(uint32_t)((unsigned)src_width << 16) / (int64_t)dst_width;
	uint32_t q = (uint32_t)xq;
	uint32_t x_int = q >> 16;          /* edx */
	uint32_t x_frac = q << 16;         /* eax: fraction in the upper 16 bits */

	int counter_y = dst_y1 - dst_y0;
	if (counter_y <= 0) return 0;
	int counter_x = dst_x1 - dst_x0;
	if (counter_x <= 0) return 0;

	const unsigned char *table = (const unsigned char *)remap;
	bool transparent = (trans != 0);

	for (;;) {
		const unsigned char *s = src;
		unsigned char *d = dst;
		uint32_t acc = 0;
		for (int i = 0; i < counter_x; i++) {
			unsigned char c = *s;
			if (!transparent) {
				*d = table ? table[c] : c;
			} else if (c != 0) {
				*d = table ? table[c] : c;
			}
			uint32_t sum = acc + x_frac;
			uint32_t carry = (sum < acc) ? 1u : 0u;
			acc = sum;
			s += x_int + carry;
			d++;
		}
		dst += dst_win_width;
		src += dy_intr;
		int ebx = (int)((unsigned)dy_acc + (unsigned)dy_frac);
		if (ebx > 0) {
			src += src_win_width;
			ebx -= dst_height;
		}
		dy_acc = ebx;
		if (--counter_y == 0) break;
	}
	return 0;
}
