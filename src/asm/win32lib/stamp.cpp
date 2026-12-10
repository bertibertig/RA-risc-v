/*
 * Replaces WIN32LIB/DRAWBUFF/STAMP.ASM (only what the game links: Init_Stamps and Buffer_Draw_Stamp_Clip;
 * Buffer_Draw_Stamp is not referenced).
 *
 * Init_Stamps: remembers an icon set and reads its header (IControl_Type, little-endian, packed):
 *   Width, Height, Count (16 bit at offsets 0, 2, 4), Icons (+16), TransFlag (+28) and Map (+36) offsets.
 *   Like the asm, MapPtr = icondata + Map is never 0 once a set is loaded, so the map is always used.
 * Buffer_Draw_Stamp_Clip: draws icon number "icon" of an icon set at (x, y) relative to the clip window
 *   (min_x, min_y, max_x, max_y given as window x/y/width/height), clipped to that window.
 *   - the icon number goes through the icon map, but only its low byte is replaced ("mov bl,[edi+ebx]");
 *     numbers >= IconCount (unsigned) draw nothing;
 *   - with a remap table every pixel is remapped first and the result 0 is transparent (whatever the
 *     icon's transparency flag says);
 *   - without remap, icons whose TransFlag byte is 0 are copied as a whole, others skip color 0.
 *
 * Doubts: none.
 */
#include "gbuffer.h"
#include "asm/win32lib/stamp_state.h"
#include <string.h>

namespace AsmStamp {
const unsigned char *LastIconset = 0;
const unsigned char *StampPtr = 0;
const unsigned char *IsTrans = 0;
const unsigned char *MapPtr = 0;
unsigned IconWidth = 0;
unsigned IconHeight = 0;
unsigned IconSize = 0;
unsigned IconCount = 0;

static unsigned Read16(const unsigned char *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8); }
static unsigned Read32(const unsigned char *p)
{
	return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}

void Init_Stamps(const void *icondata)
{
	const unsigned char *set = (const unsigned char *)icondata;
	if (set == 0) return;
	if (LastIconset == set) return;
	LastIconset = set;
	IconCount = Read16(set + 4);
	IconWidth = Read16(set + 0);
	IconHeight = Read16(set + 2);
	IconSize = IconWidth * IconHeight;
	MapPtr = set + Read32(set + 36);
	StampPtr = set + Read32(set + 16);
	IsTrans = set + Read32(set + 28);
}
}

using namespace AsmStamp;

extern "C" void __cdecl Buffer_Draw_Stamp_Clip(void const *thisptr, void const *icondata, int icon, int x_pixel, int y_pixel,
	void const *remap, int min_x, int min_y, int max_x, int max_y)
{
	if (icondata == 0) return;
	if (LastIconset != icondata) Init_Stamps(icondata);

	unsigned num = (unsigned)icon;
	if (MapPtr != 0) num = (num & ~0xFFu) | MapPtr[num];
	if (num >= IconCount) return;

	int rows = (int)IconHeight;
	int iwidth = (int)IconWidth;
	const unsigned char *src = StampPtr + num * IconSize;

	/* window-relative -> absolute */
	max_x += min_x;
	x_pixel += min_x;
	max_y += min_y;
	y_pixel += min_y;

	if (x_pixel >= max_x) return;
	if (y_pixel >= max_y) return;
	if (y_pixel + (int)IconHeight <= min_y) return;
	if (x_pixel + (int)IconWidth <= min_x) return;

	if (x_pixel < min_x) {
		int cut = min_x - x_pixel;
		src += cut;
		iwidth -= cut;
		x_pixel = min_x;
	}
	int skip = (int)IconWidth - iwidth;
	if (x_pixel + iwidth > max_x) {
		int old = iwidth;
		iwidth = max_x - x_pixel;
		skip += old - iwidth;
	}
	if (min_y > y_pixel) {
		int cut = min_y - y_pixel;
		rows -= cut;
		src += (unsigned)cut * IconWidth;
		y_pixel = min_y;
	}
	if (y_pixel + rows > max_y) rows = max_y - y_pixel;

	GraphicViewPortClass *vp = (GraphicViewPortClass *)thisptr;
	int stride = vp->Get_Width() + vp->Get_XAdd() + vp->Get_Pitch();
	unsigned char *dst = (unsigned char *)vp->Get_Offset() + (unsigned)stride * (unsigned)y_pixel + x_pixel;
	int modulo = stride - iwidth;

	if (remap != 0) {
		const unsigned char *table = (const unsigned char *)remap;
		for (; rows > 0; rows--) {
			for (int i = 0; i < iwidth; i++) {
				unsigned char c = table[src[i]];
				if (c) dst[i] = c;
			}
			src += iwidth + skip;
			dst += iwidth + modulo;
		}
		return;
	}
	if (IsTrans[num] == 0) {
		for (; rows > 0; rows--) {
			memcpy(dst, src, (size_t)iwidth);
			src += iwidth + skip;
			dst += iwidth + modulo;
		}
		return;
	}
	for (; rows > 0; rows--) {
		for (int i = 0; i < iwidth; i++) {
			if (src[i]) dst[i] = src[i];
		}
		src += iwidth + skip;
		dst += iwidth + modulo;
	}
}
