/*
 * Replaces CODE/2TXTPRNT.ASM (the game's Buffer_Print; it supersedes WIN32LIB/DRAWBUFF/TXTPRNT.ASM and
 * WIN32LIB/FONT/TEXTPRNT.ASM). Get_Font_Palette_Ptr from the same file is not referenced.
 *
 * ColorXlat: the font color translation table. Font pixels are 4 bit; the low nibble indexes
 *   ColorXlat[0..15], the high nibble ColorXlat[nibble * 16]. Initial contents as in the asm (241 bytes,
 *   padded to 256 with zeros). Set_Font_Palette_Range (setfpal.cpp) writes into it.
 * Buffer_Print: draws a string with the current font (FontPtr) into the view port at (x, y).
 *   - Sets ColorXlat[1] = ColorXlat[16] = fcolor and ColorXlat[0] = bcolor (these stay set).
 *   - Font header (little-endian 16-bit offsets): +4 info block (byte 4 = max height), +6 offset block
 *     (16-bit offset of each character's data), +8 width block (1 byte per char), +12 height block
 *     (2 bytes per char: blank rows on top, data rows).
 *   - Each character: blank rows on top and at the bottom (max height - top - data) are filled with
 *     ColorXlat[0] unless that is 0; data rows hold 2 pixels per byte (low nibble first, odd widths
 *     waste the high nibble); a translated color 0 is transparent. Row/column counters are bytes
 *     (counts are modulo 256, a width of 0 draws 256 columns) as in the asm.
 *   - A character that would end past the right edge (x + width + FontXSpacing > view port width)
 *     forces a line feed and is drawn again on the next line. '\n' starts the next line at x = 0, '\r'
 *     (and a forced line feed) at the original x. Text whose next line would end below the view port
 *     stops (returns 0); the first line is checked before anything is drawn.
 *   - Returns the address where the next character would have been drawn, or 0 (no font / overflow).
 *
 * Doubts: none known.
 */
#include <gbuffer.h>
#include <font.h>

extern "C" {
unsigned char ColorXlat[256] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
	0x01, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x02, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x03, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x04, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x06, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x07, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x08, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x09, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x0A, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x0B, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x0C, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x0D, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x0E, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0x0F
};
}

/* FONTINFOBLOCK (4), FONTOFFSETBLOCK (6), FONTWIDTHBLOCK (8), FONTHEIGHTBLOCK (12) and
   FONTINFOMAXHEIGHT (4) come from font.h with the same values as in the asm */

static unsigned Read16(const unsigned char *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8); }

extern "C" LONG __cdecl Buffer_Print(void *thisptr, const char *str, int x, int y, int fcolor, int bcolor)
{
	GraphicViewPortClass *vp = (GraphicViewPortClass *)thisptr;
	int vpheight = vp->Get_Height();
	int vpwidth = vp->Get_Width();
	int bufferwidth = vpwidth + vp->Get_XAdd() + vp->Get_Pitch();
	unsigned char *curline = (unsigned char *)vp->Get_Offset() + (int)((unsigned)bufferwidth * (unsigned)y);
	unsigned char *startdraw = curline + x;
	int original_x = x;
	int x_pixel = x;
	int y_pixel = y;
	const unsigned char *string = (const unsigned char *)str;

	const unsigned char *font = (const unsigned char *)FontPtr;
	if (font == 0) return 0;
	const unsigned char *offsetblock = font + Read16(font + FONTOFFSETBLOCK);
	const unsigned char *infoblock = font + Read16(font + FONTINFOBLOCK);
	const unsigned char *widthblock = font + Read16(font + FONTWIDTHBLOCK);
	const unsigned char *heightblock = font + Read16(font + FONTHEIGHTBLOCK);
	unsigned char maxheight = infoblock[FONTINFOMAXHEIGHT];
	if ((int)maxheight + y_pixel > vpheight) return 0;
	y_pixel += maxheight;   /* from here on y_pixel is the bottom of the current text line */

	ColorXlat[1] = (unsigned char)fcolor;
	ColorXlat[16] = (unsigned char)fcolor;
	ColorXlat[0] = (unsigned char)bcolor;

	for (;;) {
		unsigned char ch = *string++;
		if (ch == 0) return (LONG)startdraw;
		unsigned char *dst = startdraw;
		unsigned char linefeed;

		if (ch == 10 || ch == 13) {
			linefeed = ch;
		} else {
			unsigned w = widthblock[ch];
			int newx = x_pixel + (int)w + FontXSpacing;
			startdraw += (int)w + FontXSpacing;
			if (newx > vpwidth) {
				string--;          /* draw this character again on the next line */
				linefeed = 0;
			} else {
				x_pixel = newx;
				int nextdraw = bufferwidth - (int)w;
				const unsigned char *data = font + Read16(offsetblock + ch * 2);
				unsigned char topblank = heightblock[ch * 2];
				unsigned char charheight = heightblock[ch * 2 + 1];
				unsigned char bottomblank = (unsigned char)(maxheight - (unsigned char)(charheight + topblank));
				unsigned char dl = (unsigned char)w;
				unsigned char dh;

				if (topblank != 0) {
					unsigned char bg = ColorXlat[0];
					if (bg != 0) {
						unsigned char rows = topblank;
						do {
							dh = dl;
							do { *dst++ = bg; } while (--dh);
							dst += nextdraw;
						} while (--rows);
					} else {
						dst += (int)((unsigned)topblank * (unsigned)bufferwidth);
					}
				}

				if (charheight == 0) continue;     /* note: the bottom blank rows are skipped as well */
				unsigned rows = charheight;
				dh = dl;
				for (;;) {
					unsigned char b = *data++;
					unsigned char c = ColorXlat[b & 0x0F];
					if (c) *dst = c;
					dst++;
					if (--dh != 0) {
						c = ColorXlat[b & 0xF0];
						if (c) *dst = c;
						dst++;
						if (--dh != 0) continue;
					}
					/* ??nextrow */
					dst += nextdraw;
					dh = dl;
					if (--rows == 0) break;
				}

				if (bottomblank != 0) {
					unsigned char bg = ColorXlat[0];
					if (bg != 0) {
						unsigned char rowsb = bottomblank;
						do {
							dh = dl;
							do { *dst++ = bg; } while (--dh);
							dst += nextdraw;
						} while (--rowsb);
					}
				}
				continue;
			}
		}

		/* ??line_feed */
		int lineheight = (int)maxheight + FontYSpacing;
		if (y_pixel + lineheight > vpheight) return 0;
		curline += (int)((unsigned)bufferwidth * (unsigned)lineheight);
		y_pixel += lineheight;
		x_pixel = (linefeed == 10) ? 0 : original_x;
		startdraw = curline + x_pixel;
	}
}
