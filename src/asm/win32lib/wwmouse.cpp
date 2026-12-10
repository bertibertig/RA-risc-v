/*
 * Replaces WIN32LIB/KEYBOARD/WWMOUSE.ASM (Mouse_Shadow_Buffer, Draw_Mouse, ASM_Set_Mouse_Cursor; the
 * LCW_Uncompress copy in that file is provided elsewhere).
 *
 * "thisptr" is a WWMouseClass. Its data members are private and the class has no accessors for them,
 * so they are reached through member pointers obtained with the standard explicit-instantiation trick
 * below (the class layout comes from the real header, not from MOUSE.INC offsets).
 *
 * Mouse_Shadow_Buffer: saves (store == 1) or restores (anything else) the background under the mouse
 *   cursor: the CursorWidth x CursorHeight rectangle at (x - hotx, y - hoty), clipped to the view port
 *   (outcode clipping, see asm/asmclip.h). The buffer always has the unclipped layout (rows of
 *   CursorWidth bytes); clipped left/top parts are skipped in it.
 * Draw_Mouse: draws the current cursor (MouseCursor, CursorWidth x CursorHeight, color 0 transparent)
 *   at (x - MouseXHot, y - MouseYHot), clipped the same way. The asm counts columns in AH and rows in CL,
 *   i.e. modulo 256 (a count of 256 would act like 0 -> 256 again); kept.
 * ASM_Set_Mouse_Cursor: makes "cursor" (a shape) the current mouse cursor if it fits into MaxWidth x
 *   MaxHeight: an LCW-compressed shape is first expanded into _ShapeBuffer (10-byte header, + 16-byte
 *   color table for 16-color shapes, then the data), then the shape's simple RLE (0, count = count
 *   transparent pixels) is expanded into MouseCursor; 16-color shapes go through their color table.
 *   Then hot spot and size are stored. In every case PrevCursor becomes "cursor" and the old PrevCursor
 *   is returned.
 *
 * Doubts: none.
 */
#include "gbuffer.h"
#include "mouse.h"
#include "shape.h"
#include "iff.h"
#include "asm/asmclip.h"

/* --- access to the private members of WWMouseClass (legal: explicit instantiation ignores access) --- */
namespace {
template <typename Tag, typename Tag::type M>
struct Rob {
	friend typename Tag::type Get(Tag) { return M; }
};
#define MOUSE_MEMBER(name, mtype)                                       \
	struct Tag_##name { typedef mtype WWMouseClass::*type; friend type Get(Tag_##name); }; \
	template struct Rob<Tag_##name, &WWMouseClass::name>;
MOUSE_MEMBER(MouseCursor, char *)
MOUSE_MEMBER(MouseXHot, int)
MOUSE_MEMBER(MouseYHot, int)
MOUSE_MEMBER(CursorWidth, int)
MOUSE_MEMBER(CursorHeight, int)
MOUSE_MEMBER(MaxWidth, int)
MOUSE_MEMBER(MaxHeight, int)
MOUSE_MEMBER(PrevCursor, char *)
#undef MOUSE_MEMBER
#define M(obj, name) ((obj)->*Get(Tag_##name()))
}

extern "C" void __cdecl Mouse_Shadow_Buffer(void *thisptr, GraphicViewPortClass *srcdst, void *buffer, int x, int y,
	int hotx, int hoty, int store)
{
	WWMouseClass *mouse = (WWMouseClass *)thisptr;
	int cw = M(mouse, CursorWidth);
	int x0 = x - hotx;
	int y0 = y - hoty;
	int x1 = (int)((unsigned)x0 + (unsigned)cw);
	int y1 = (int)((unsigned)y0 + (unsigned)M(mouse, CursorHeight));
	int buffx0 = 0;
	unsigned char *buffy0 = (unsigned char *)buffer;

	unsigned c0 = Asm_Outcode(x0, y0, srcdst->Get_Width(), srcdst->Get_Height());
	unsigned c1 = Asm_Outcode(x1, y1, srcdst->Get_Width(), srcdst->Get_Height());
	if (c0 & c1) return;
	if (c0 | c1) {
		if (c0 & ASM_CLIP_LEFT) { buffx0 = -x0; x0 = 0; }
		if (c0 & ASM_CLIP_TOP) { buffy0 += (int)((unsigned)(-y0) * (unsigned)cw); y0 = 0; }
		if (c1 & ASM_CLIP_RIGHT) x1 = srcdst->Get_Width();
		if (c1 & ASM_CLIP_BOTTOM) y1 = srcdst->Get_Height();
	}

	int stride = srcdst->Get_Width() + srcdst->Get_XAdd() + srcdst->Get_Pitch();
	unsigned char *screen = (unsigned char *)srcdst->Get_Offset() + (int)((unsigned)y0 * (unsigned)stride) + x0;
	unsigned char *buf = buffy0 + buffx0;
	int w = x1 - x0;
	if (w <= 0) return;
	int h = y1 - y0;
	if (h <= 0) return;

	if (store == 1) {
		for (; h > 0; h--) {
			for (int i = 0; i < w; i++) buf[i] = screen[i];
			screen += stride;
			buf += cw;
		}
	} else {
		for (; h > 0; h--) {
			for (int i = 0; i < w; i++) screen[i] = buf[i];
			screen += stride;
			buf += cw;
		}
	}
}

extern "C" void __cdecl Draw_Mouse(void *thisptr, GraphicViewPortClass *srcdst, int x, int y)
{
	WWMouseClass *mouse = (WWMouseClass *)thisptr;
	int cw = M(mouse, CursorWidth);
	int x0 = x - M(mouse, MouseXHot);
	int y0 = y - M(mouse, MouseYHot);
	int x1 = (int)((unsigned)x0 + (unsigned)cw);
	int y1 = (int)((unsigned)y0 + (unsigned)M(mouse, CursorHeight));
	int buffx0 = 0;
	unsigned char *buffy0 = (unsigned char *)M(mouse, MouseCursor);

	unsigned c0 = Asm_Outcode(x0, y0, srcdst->Get_Width(), srcdst->Get_Height());
	unsigned c1 = Asm_Outcode(x1, y1, srcdst->Get_Width(), srcdst->Get_Height());
	if (c0 & c1) return;
	if (c0 | c1) {
		if (c0 & ASM_CLIP_LEFT) { buffx0 = -x0; x0 = 0; }
		if (c0 & ASM_CLIP_TOP) { buffy0 += (int)((unsigned)(-y0) * (unsigned)cw); y0 = 0; }
		if (c1 & ASM_CLIP_RIGHT) x1 = srcdst->Get_Width();
		if (c1 & ASM_CLIP_BOTTOM) y1 = srcdst->Get_Height();
	}

	int stride = srcdst->Get_Width() + srcdst->Get_XAdd() + srcdst->Get_Pitch();
	unsigned char *dst = (unsigned char *)srcdst->Get_Offset() + (int)((unsigned)y0 * (unsigned)stride) + x0;
	const unsigned char *src = buffy0 + buffx0;
	int w = x1 - x0;
	if (w <= 0) return;
	int h = y1 - y0;
	if (h <= 0) return;

	unsigned char rows = (unsigned char)h;     /* CL */
	do {
		unsigned char cols = (unsigned char)w;  /* AH */
		do {
			unsigned char c = *src++;
			if (c) *dst = c;
			dst++;
		} while (--cols);
		src += cw - w;
		dst += stride - w;
	} while (--rows);
}

extern "C" void * __cdecl ASM_Set_Mouse_Cursor(void *thisptr, int hotspotx, int hotspoty, VOID *cursor)
{
	WWMouseClass *mouse = (WWMouseClass *)thisptr;
	int datasize = Get_Shape_Uncomp_Size(cursor);
	int swidth = Get_Shape_Width(cursor);
	if (!(swidth > M(mouse, MaxWidth))) {
		int sheight = Get_Shape_Original_Height(cursor);
		if (!(sheight > M(mouse, MaxHeight))) {
			unsigned char *dst = (unsigned char *)M(mouse, MouseCursor);
			const unsigned char *src = (const unsigned char *)cursor;
			unsigned stype = (unsigned)src[0] | ((unsigned)src[1] << 8);

			if (!(stype & MAKESHAPE_NOCOMP)) {
				/* ??comp_shape: header to _ShapeBuffer, then LCW-expand the data behind it */
				unsigned char *sb = (unsigned char *)_ShapeBuffer;
				stype |= MAKESHAPE_NOCOMP;
				sb[0] = (unsigned char)stype;
				sb[1] = (unsigned char)(stype >> 8);
				src += 2;
				unsigned words = (stype & MAKESHAPE_COMPACT) ? 12 : 4;
				for (unsigned i = 0; i < words * 2; i++) sb[2 + i] = src[i];
				src += words * 2;
				LCW_Uncompress((void *)src, sb + 2 + words * 2, (unsigned long)datasize);
				src = sb;
			}

			uint32_t left = (uint32_t)swidth * (uint32_t)sheight;
			if (!(stype & MAKESHAPE_COMPACT)) {
				/* ??normal_copy */
				src += 10;
				for (;;) {
					unsigned char c = *src++;
					if (c) {
						*dst++ = c;
						if (--left == 0) break;
					} else {
						uint32_t n = *src++;
						left -= n;
						for (uint32_t i = 0; i < n; i++) *dst++ = 0;
						if (left == 0) break;
					}
				}
			} else {
				/* ??16_color_copy */
				src += 10;
				const unsigned char *table = src;
				src += 16;
				for (;;) {
					unsigned char c = *src++;
					if (c) {
						*dst++ = table[c];
						if (--left == 0) break;
					} else {
						uint32_t n = *src++;
						left -= n;
						for (uint32_t i = 0; i < n; i++) *dst++ = 0;
						if (left == 0) break;
					}
				}
			}

			M(mouse, MouseXHot) = hotspotx;
			M(mouse, MouseYHot) = hotspoty;
			M(mouse, CursorHeight) = sheight;
			M(mouse, CursorWidth) = swidth;
		}
	}
	char *old = M(mouse, PrevCursor);
	M(mouse, PrevCursor) = (char *)cursor;
	return old;
}
