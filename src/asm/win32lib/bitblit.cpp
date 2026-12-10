/*
 * Replaces WIN32LIB/DRAWBUFF/BITBLIT.ASM.
 *
 * Linear_Blit_To_Linear: copies a rectangle (x, y, width, height) from one view port to (dest_x, dest_y)
 *   in another (or the same) view port, optionally skipping color 0 (trans & 1).
 *   Clipping as in the asm (outcode clipping, see asm/asmclip.h):
 *     1. against the source view port: a clipped left/top edge moves the source corner to 0 but does NOT
 *        move the destination corner (quirk kept), right/bottom are cut to the view port size;
 *     2. the destination rectangle is then (dest_x, dest_y) .. (dest_x + x1 - x, dest_y + y1 - y) and is
 *        clipped against the destination view port; here a clipped left/top edge also moves the source
 *        corner and a clipped right/bottom edge shortens the source rectangle.
 *   Overlap: when the source address is above the destination address the rows are copied top to
 *   bottom, left to right; when it is below, bottom to top, right to left (like the asm with "std");
 *   equal addresses copy nothing.
 *
 * Doubts: the asm compares the two addresses signed ("jl"); this version compares them as pointers
 *   (unsigned). They only differ if the buffers straddle the 2 GB line. The BOOL result is not set by the
 *   asm (garbage in eax); this version returns 0.
 */
#include "gbuffer.h"
#include "asm/asmclip.h"

extern "C" BOOL __cdecl Linear_Blit_To_Linear(void *thisptr, void *dest, int x_pixel, int y_pixel, int dest_x0,
	int dest_y0, int pixel_width, int pixel_height, BOOL trans)
{
	GraphicViewPortClass *svp = (GraphicViewPortClass *)thisptr;
	GraphicViewPortClass *dvp = (GraphicViewPortClass *)dest;

	/* clip against the source view port */
	int x1_pixel = (int)((unsigned)x_pixel + (unsigned)pixel_width);
	int y1_pixel = (int)((unsigned)y_pixel + (unsigned)pixel_height);
	unsigned c0 = Asm_Outcode(x_pixel, y_pixel, svp->Get_Width(), svp->Get_Height());
	unsigned c1 = Asm_Outcode(x1_pixel, y1_pixel, svp->Get_Width(), svp->Get_Height());
	if (c0 & c1) return 0;
	if (c0 | c1) {
		if (c0 & ASM_CLIP_LEFT) x_pixel = 0;
		if (c0 & ASM_CLIP_TOP) y_pixel = 0;
		if (c1 & ASM_CLIP_RIGHT) x1_pixel = svp->Get_Width();
		if (c1 & ASM_CLIP_BOTTOM) y1_pixel = svp->Get_Height();
	}

	/* clip against the destination view port */
	int dest_x1 = (int)((unsigned)dest_x0 - (unsigned)x_pixel + (unsigned)x1_pixel);
	int dest_y1 = (int)((unsigned)dest_y0 - (unsigned)y_pixel + (unsigned)y1_pixel);
	c0 = Asm_Outcode(dest_x0, dest_y0, dvp->Get_Width(), dvp->Get_Height());
	c1 = Asm_Outcode(dest_x1, dest_y1, dvp->Get_Width(), dvp->Get_Height());
	if (c0 & c1) return 0;
	if (c0 | c1) {
		if (c0 & ASM_CLIP_LEFT) { x_pixel -= dest_x0; dest_x0 = 0; }
		if (c0 & ASM_CLIP_TOP) { y_pixel -= dest_y0; dest_y0 = 0; }
		if (c1 & ASM_CLIP_RIGHT) { x1_pixel -= dest_x1 - dvp->Get_Width(); dest_x1 = dvp->Get_Width(); }
		if (c1 & ASM_CLIP_BOTTOM) { y1_pixel -= dest_y1 - dvp->Get_Height(); dest_y1 = dvp->Get_Height(); }
	}

	int source_area = svp->Get_XAdd() + svp->Get_Width() + svp->Get_Pitch();
	unsigned char *src = (unsigned char *)svp->Get_Offset() + x_pixel + (unsigned)source_area * (unsigned)y_pixel;
	int dest_area = dvp->Get_XAdd() + dvp->Get_Width() + dvp->Get_Pitch();
	unsigned char *dst = (unsigned char *)dvp->Get_Offset() + dest_x0 + (unsigned)dest_area * (unsigned)dest_y0;

	int width = dest_x1 - dest_x0;
	if (width <= 0) return 0;
	int height = dest_y1 - dest_y0;
	if (height <= 0) return 0;
	/* note: the source rectangle (x1_pixel/y1_pixel) is not used for the size, only the destination one */

	if (src == dst) return 0;
	bool transparent = (trans & 1) != 0;

	if (src > dst) {
		/* forward: rows top to bottom, pixels left to right */
		for (; height > 0; height--) {
			if (transparent) {
				for (int i = 0; i < width; i++) if (src[i]) dst[i] = src[i];
			} else {
				for (int i = 0; i < width; i++) dst[i] = src[i];
			}
			src += source_area;
			dst += dest_area;
		}
	} else {
		/* backward: rows bottom to top, pixels right to left */
		src += (unsigned)source_area * (unsigned)(height - 1);
		dst += (unsigned)dest_area * (unsigned)(height - 1);
		for (; height > 0; height--) {
			if (transparent) {
				for (int i = width - 1; i >= 0; i--) if (src[i]) dst[i] = src[i];
			} else {
				for (int i = width - 1; i >= 0; i--) dst[i] = src[i];
			}
			src -= source_area;
			dst -= dest_area;
		}
	}
	return 0;
}
