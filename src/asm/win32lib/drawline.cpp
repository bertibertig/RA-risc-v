/*
 * Replaces WIN32LIB/DRAWBUFF/DRAWLINE.ASM.
 *
 * Buffer_Draw_Line: draws a one-pixel line from (x1,y1) to (x2,y2) in the view port.
 *   - Clipping: Cohen-Sutherland against 0..Width-1 / 0..Height-1. Outcodes: 1 = above, 2 = below,
 *     4 = left, 8 = right. The asm keeps the two end points in register pairs and swaps them on every
 *     clipping round; the swaps decide which end the line is drawn from, and that changes which pixels
 *     a Bresenham line sets. This version repeats the same swaps step by step. A clipped point is moved
 *     with a 64-bit multiply and truncating divide (imul / idiv), like the asm; the "below" and "right"
 *     cases negate the coordinates around the call exactly like the asm does.
 *   - Drawing: horizontal and vertical lines are plain runs. Otherwise the line is drawn from the upper
 *     point down; the error term starts at (major delta) >> 1, the minor delta is subtracted every pixel
 *     and when it goes negative the major delta is added back and the pixel steps along the minor axis.
 *
 * Doubts: none known; the clipping loop ends only when both points are accepted or rejected, as in the asm.
 */
#include "gbuffer.h"

namespace {

struct LineClip {
	int min_x, max_x, min_y, max_y;
	/* the asm's registers: point A in (eax, ebx), point B in (ecx, edx) */
	int ax, ay, bx, by;

	unsigned Set_Bits(int x, int y) const
	{
		unsigned code = 0;
		if (y < min_y) code |= 1;
		if (y > max_y) code |= 2;
		if (x < min_x) code |= 4;
		if (x > max_x) code |= 8;
		return code;
	}

	/* ??clip_vert: move A onto the horizontal line y = bound, B is the other end */
	void Clip_Vert(int bound)
	{
		int clip_var = (int)((unsigned)by - (unsigned)ay);
		int dx = (int)((unsigned)bx - (unsigned)ax);
		int dy = (int)((unsigned)bound - (unsigned)ay);
		int64_t p = (int64_t)dx * (int64_t)dy;
		int q = (int)(p / (int64_t)clip_var);
		ax = (int)((unsigned)q + (unsigned)ax);
		ay = bound;
	}

	/* ??clip_horiz: move A onto the vertical line x = bound */
	void Clip_Horiz(int bound)
	{
		int clip_var = (int)((unsigned)bx - (unsigned)ax);
		int dy = (int)((unsigned)by - (unsigned)ay);
		int dx = (int)((unsigned)bound - (unsigned)ax);
		int64_t p = (int64_t)dx * (int64_t)dy;
		int q = (int)(p / (int64_t)clip_var);
		ay = (int)((unsigned)ay + (unsigned)q);
		ax = bound;
	}

	/* the asm's ??clip_tbl: returns true ("stc") when A was moved */
	bool Clip_Point(unsigned code)
	{
		switch (code) {
			case 1: case 9:          /* ??a_up */
				Clip_Vert(min_y);
				return true;
			case 2: case 6:          /* ??a_dwn */
				ay = -ay; by = -by;
				Clip_Vert(-max_y);
				ay = -ay; by = -by;
				return true;
			case 4: case 5:          /* ??a_lft */
				Clip_Horiz(min_x);
				return true;
			case 8: case 10:         /* ??a_rgt */
				ax = -ax; bx = -bx;
				Clip_Horiz(-max_x);
				ax = -ax; bx = -bx;
				return true;
			default:                 /* ??nada */
				return false;
		}
	}

	void Swap()
	{
		int t;
		t = ax; ax = bx; bx = t;
		t = ay; ay = by; by = t;
	}
};

}

extern "C" VOID __cdecl Buffer_Draw_Line(void *thisptr, int sx, int sy, int dx, int dy, unsigned char color)
{
	GraphicViewPortClass *vp = (GraphicViewPortClass *)thisptr;
	LineClip c;
	c.min_x = 0;
	c.min_y = 0;
	c.max_x = vp->Get_Width() - 1;
	c.max_y = vp->Get_Height() - 1;
	int bpr = vp->Get_Width() + vp->Get_XAdd() + vp->Get_Pitch();
	c.ax = sx; c.ay = sy; c.bx = dx; c.by = dy;

	bool on_screen = c.ax >= c.min_x && c.ax <= c.max_x && c.ay >= c.min_y && c.ay <= c.max_y &&
		c.bx >= c.min_x && c.bx <= c.max_x && c.by >= c.min_y && c.by <= c.max_y;
	if (!on_screen) {
		for (;;) {
			unsigned code_a = c.Set_Bits(c.ax, c.ay);     /* edi after the swap */
			c.Swap();
			unsigned code_b = c.Set_Bits(c.ax, c.ay);     /* esi: the point now in A */
			if ((code_a | code_b) == 0) break;            /* on screen */
			if (code_a & code_b) return;                  /* off screen */
			if (c.Clip_Point(code_b)) continue;
			c.Swap();
			c.Clip_Point(code_a);
		}
	}

	/* ??draw_it: A = (eax, ebx), B = (ecx, edx) */
	int x1 = c.ax, y1 = c.ay, x2 = c.bx, y2 = c.by;
	unsigned char *base = (unsigned char *)vp->Get_Offset();
	int ddy = y2 - y1;
	if (ddy == 0) {
		/* ??hline */
		if (!(x1 < x2)) { int t = x1; x1 = x2; x2 = t; }
		int count = x2 - x1 + 1;
		unsigned char *p = base + (unsigned)bpr * (unsigned)y1 + x1;
		for (int i = 0; i < count; i++) p[i] = color;
		return;
	}
	if (ddy < 0) {
		ddy = -ddy;
		int t = x1; x1 = x2; x2 = t;
		y1 -= ddy;
	}
	unsigned char *p = base + (unsigned)bpr * (unsigned)y1;
	int step = 1;
	int ddx = x2 - x1;
	if (ddx == 0) {
		/* ??vline */
		p += x1;
		for (int n = ddy + 1; n > 0; n--) {
			*p = color;
			p += bpr;
		}
		return;
	}
	if (ddx < 0) {
		ddx = -ddx;
		step = -1;
	}
	p += x1;
	if (ddx >= ddy) {
		/* ??horiz: x is the major axis */
		int count = ddx;
		int accum = (int)((unsigned)ddx >> 1);
		for (;;) {
			*p = color;
			if (--count < 0) return;
			p += step;
			accum -= ddy;
			if (accum < 0) {
				accum += ddx;
				p += bpr;
			}
		}
	} else {
		/* ??vert: y is the major axis */
		int count = ddy;
		int accum = (int)((unsigned)ddy >> 1);
		for (;;) {
			*p = color;
			if (--count < 0) return;
			p += bpr;
			accum -= ddx;
			if (accum < 0) {
				accum += ddy;
				p += step;
			}
		}
	}
}
