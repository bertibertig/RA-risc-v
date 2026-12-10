/*
 * Replaces CODE/WINASM.ASM (only the routines the game links: Stop_Execution, ModeX_Blit,
 * Set_Palette_Register and the three Asm_Interpolate* routines; the modem/IPX stubs and
 * Asm_Create_Palette_Interpolation_Table are not referenced).
 *
 * Stop_Execution: debugger hook, does nothing ("nop / ret").
 * ModeX_Blit: copied a 320x200 GraphicBuffer to the planar VGA Mode X screen at 0xA0000 with port
 *   writes to the sequencer. There is no VGA here; GScreenClass::Blit_Display only calls it when
 *   SeenBuff is 320 pixels wide, which the port never sets up. Empty.
 * Set_Palette_Register(number, red, green, blue): debug helper (Colour_Debug in WINSTUB.CPP) that wrote
 *   one color (each component & 63) straight into the VGA DAC through ports 0x3C8/0x3C9 (Watcom register
 *   call: eax, edx, ebx, ecx). There is no VGA DAC here and the game's palette is not touched by it, so
 *   it does nothing; the platform layer could hook it if the debug colors are ever wanted.
 * Asm_Interpolate: doubles every source line horizontally: for each pair of neighbouring pixels a, b it
 *   writes a, T(a,b) where T(a,b) = PaletteInterpolationTable[b][a] (byte a + 256 * b of the table);
 *   every line ends with a, T(a,b), b, 0 for its last two pixels. Lines are dest_width apart.
 * Asm_Interpolate_Line_Double: same, but writes every interpolated line twice (the second copy
 *   dest_width / 2 bytes below the first).
 * Asm_Interpolate_Line_Interpolate: same horizontal doubling, and between two lines a line of
 *   T(upper, lower) per pixel.
 *
 * Doubts:
 *   - The source pointer just keeps running from one line to the next (source_width bytes per line).
 *   - Asm_Interpolate_Line_Interpolate, as in the asm, never writes the last source line: after the
 *     loop it interpolates the line *after* the last one (reading past the source) and writes that
 *     instead. Kept.
 *   - All loops are "dec / jnz": a width < 4 or a height of 0 would run 2^32 times in the asm; such
 *     calls do not happen (the game uses 320x200 sources).
 */
#include <gbuffer.h>

extern "C" unsigned char PaletteInterpolationTable[256][256];

static unsigned char LineBuffer[640 * 4];
static unsigned char TopLine[640 * 4];
static unsigned char BottomLine[640 * 4];

static inline unsigned char Interp(unsigned char a, unsigned char b)
{
	return (&PaletteInterpolationTable[0][0])[(unsigned)a + 256u * (unsigned)b];
}

/* the common inner loop: one source line of source_width pixels -> 2 * source_width bytes */
static const unsigned char *Interpolate_Line(const unsigned char *src, unsigned char *dst, unsigned char *copy,
	int source_width)
{
	uint32_t count = (uint32_t)(source_width - 2) >> 1;
	do {
		unsigned char s0 = src[0], s1 = src[1], s2 = src[2];
		src += 2;
		dst[0] = s0;
		dst[1] = Interp(s0, s1);
		dst[2] = s1;
		dst[3] = Interp(s1, s2);
		if (copy) {
			copy[0] = dst[0]; copy[1] = dst[1]; copy[2] = dst[2]; copy[3] = dst[3];
			copy += 4;
		}
		dst += 4;
	} while (--count);
	unsigned char a = src[0], b = src[1];
	src += 2;
	dst[0] = a;
	dst[1] = Interp(a, b);
	dst[2] = b;
	dst[3] = 0;
	if (copy) {
		copy[0] = a; copy[1] = dst[1]; copy[2] = b; copy[3] = 0;
	}
	return src;
}

extern "C" void __cdecl Stop_Execution(void)
{
}

extern "C" void ModeX_Blit(GraphicBufferClass *source)
{
	(void)source;
}

extern "C" void Set_Palette_Register(int number, int red, int green, int blue)
{
	(void)number;
	(void)red;
	(void)green;
	(void)blue;
}

extern "C" void __cdecl Asm_Interpolate(unsigned char *src_ptr, unsigned char *dest_ptr, int lines, int src_width,
	int dest_width)
{
	const unsigned char *src = src_ptr;
	unsigned char *old_dest = dest_ptr;
	uint32_t height = (uint32_t)lines;
	do {
		src = Interpolate_Line(src, old_dest, 0, src_width);
		old_dest += dest_width;
	} while (--height);
}

extern "C" void __cdecl Asm_Interpolate_Line_Double(unsigned char *src_ptr, unsigned char *dest_ptr, int lines,
	int src_width, int dest_width)
{
	const unsigned char *src = src_ptr;
	unsigned char *old_dest = dest_ptr;
	uint32_t height = (uint32_t)lines;
	int half = (int)((uint32_t)dest_width >> 1);
	do {
		src = Interpolate_Line(src, old_dest, LineBuffer, src_width);
		old_dest += half;
		uint32_t dwords = (uint32_t)src_width >> 1;
		memcpy(old_dest, LineBuffer, dwords * 4);
		old_dest += half;
	} while (--height);
}

/* Interpolate_Single_Line: like Interpolate_Line, without the copy */
static void Interpolate_Single_Line(const unsigned char *source, unsigned char *dest, int source_width)
{
	Interpolate_Line(source, dest, 0, source_width);
}

/* Interpolate_Between_Lines: 2 * source_width pixels of T(upper, lower) */
static void Interpolate_Between_Lines(const unsigned char *source1, const unsigned char *source2, unsigned char *dest,
	int source_width)
{
	uint32_t count = (uint32_t)source_width + (uint32_t)source_width;
	do {
		*dest++ = Interp(*source1++, *source2++);
	} while (--count);
}

extern "C" void __cdecl Asm_Interpolate_Line_Interpolate(unsigned char *src_ptr, unsigned char *dest_ptr, int lines,
	int src_width, int dest_width)
{
	unsigned char *old_dest = dest_ptr;
	unsigned char *next_line = TopLine;
	unsigned char *last_line = BottomLine;
	unsigned char *t;
	uint32_t pixel_count = (uint32_t)src_width >> 1;   /* in dwords */
	int half = (int)((uint32_t)dest_width >> 1);
	uint32_t source_lines = (uint32_t)lines;

	Interpolate_Single_Line(src_ptr, next_line, src_width);
	t = next_line; next_line = last_line; last_line = t;
	src_ptr += src_width;
	source_lines--;
	do {
		Interpolate_Single_Line(src_ptr, next_line, src_width);
		Interpolate_Between_Lines(last_line, next_line, LineBuffer, src_width);
		memcpy(old_dest, last_line, pixel_count * 4);
		old_dest += half;
		memcpy(old_dest, LineBuffer, pixel_count * 4);
		old_dest += half;
		src_ptr += src_width;
		t = next_line; next_line = last_line; last_line = t;
	} while (--source_lines);
	Interpolate_Single_Line(src_ptr, next_line, src_width);
	memcpy(old_dest, next_line, pixel_count * 4);
}
