/*
 * Replaces CODE/2KEYFBUF.ASM: Buffer_Frame_To_Page, the game's shape (unit / building / effect frame)
 * drawer. (Buffer_Frame_To_LogicPage after the asm's END is never assembled.)
 *
 * Buffer_Frame_To_Page(x, y, w, h, shape, view, flags, ...) draws an uncompressed w x h frame into a
 * view port. Extra arguments follow flags, read in this order when the flag is set:
 *   SHAPE_GHOST (0x1000):    IsTranslucent table (256 bytes; 0xFF = opaque), followed in memory by the
 *                            Translucent tables (256 bytes per IsTranslucent value): a ghost pixel c
 *                            over d becomes Translucent[IsTranslucent[c] * 256 + d]
 *   SHAPE_FADING (0x100):    fading table and a count (& 0x3F): the pixel goes through the table count times
 *   SHAPE_PREDATOR (0x200):  a frame number: "cloaked" shimmer that copies a pixel from a small offset
 *   SHAPE_PARTIAL (0x4000):  predator density (& 0xFF; default 0x100 = every pixel)
 * SHAPE_CENTER (0x20) centers the frame on (x, y); SHAPE_TRANS (0x40) makes color 0 transparent.
 *
 * Two drawing systems exist in the asm and both are reproduced, because they do not always give the
 * same pixels:
 *   - The "new system" is used when UseBigShapeBuffer is set, UseOldShapeDraw is not, the frame needs no
 *     clipping and its header was built for the same flags (or is built now, draw_flags == -1). The
 *     shape pointer is then a 12-byte ShapeHeaderType (draw_flags, shape_data offset, shape_buffer)
 *     followed by one "line type" byte per row (Setup_Shape_Header); the pixel data lives in the big
 *     (or theater) shape buffer. Each row is drawn by a Single_Line_* routine picked from a jump table
 *     (16 blocks of 32 entries, one block per flag combination, the last block doubling as
 *     AllFlagsJumpTable). Entries 4 and 5 of the block in use are patched on every call with
 *     SHAPE_FADING (single fade or multi fade routine), and the patch stays in the table like in the asm.
 *   - Otherwise the "old" BF_* routines draw the (clipped) rectangle, chosen by the flag combination.
 * Predator state (BFPredOffset, BFPartialCount, BFPartialPred) and the predator offset tables are global
 * and persist between calls as in the asm. The "negative" predator offset (frame number with bit 30 set
 * after the shift) indexes 256 bytes before BFPredTable, i.e. the second half of BFPredNegTable, which
 * is filled with (negative table value + row stride) on every predator call.
 *
 * Quirks of the original that are reproduced on purpose:
 *   - BF_Predator_Trans (old) stores the source pixel when the predator step is not taken; the new
 *     Single_Line_Predator_Trans leaves the destination alone.
 *   - Single_Line_Predator_Fading(_Trans) (new) advance the predator offset with "and byte, 2" instead of
 *     "add byte, 2".
 *   - Single_Line_Predator_Ghost_Fading(_Trans) (new) clear the pixel before fading ("xor eax,eax"), so
 *     they always write FadingTable^count[0].
 *   - Single_Line_Predator_Ghost(_Trans) (new) index IsTranslucent with the whole eax, whose upper bits
 *     still hold the predator offset word (see doubts).
 *   - A fading count of 0 (count & 0x3F == 0) loops 2^32 times per pixel, as "dec / jnz" did (the game
 *     always passes 1).
 *
 * Doubts:
 *   - Single_Line_Predator_Ghost(_Trans): at the start of a row the asm's eax holds the jump table
 *     address (upper 24 bits used in the IsTranslucent index when the first pixels take no predator
 *     step). That address cannot be reproduced; here eax starts at 0 on every row. Also, indexes >= 256
 *     read into whatever follows the IsTranslucent table, as in the asm.
 *   - Single_Line_Predator_Ghost_Trans ends with a "pop ecx" without a push, which corrupts the
 *     registers restored for the caller in the original. Not reproduced.
 *   - The return value: the asm preserves eax (USES eax), so the "long" result is garbage; 0 here.
 *   - Width or height <= 0 in the new system (or in Setup_Shape_Header) would loop 2^32 times in the asm;
 *     here those loops draw nothing.
 *   - Extra arguments are read with va_arg as pointer / int in the order above; if a caller passes
 *     fewer than its flags ask for (the asm would read the stack), the values are undefined here too.
 */
#include <gbuffer.h>
#include <stdarg.h>
#include <string.h>
#include "asm/asmclip.h"

extern "C" {
extern char *BigShapeBufferStart;
extern char *TheaterShapeBufferStart;
extern BOOL UseBigShapeBuffer;
extern bool UseOldShapeDraw;
long __cdecl Buffer_Frame_To_Page(int x, int y, int w, int h, void *Buffer, GraphicViewPortClass &view, int flags, ...);
}

/* flag values of the asm (CODE's own SHAPE_* values) */
enum {
	BF_SHAPE_CENTER = 0x0020,
	BF_SHAPE_TRANS = 0x0040,
	BF_SHAPE_FADING = 0x0100,
	BF_SHAPE_PREDATOR = 0x0200,
	BF_SHAPE_GHOST = 0x1000,
	BF_SHAPE_PARTIAL = 0x4000,

	FLAG_TRANS = 1,
	FLAG_GHOST = 2,
	FLAG_FADING = 4,
	FLAG_PREDATOR = 8,
	FLAG_MASK = 0x0F,

	PRED_MASK = 0x0E,

	BLIT_TRANSPARENT = 1,
	BLIT_GHOST = 2,
	BLIT_FADING = 4,
	BLIT_PREDATOR = 8,
	BLIT_SKIP = 16,
	BLIT_ALL = 0x1F,

	SHAPE_HEADER_SIZE = 12   /* size ShapeHeaderType */
};

/* ---------------------------------------------------------------------------------------------- */
/* global data of the asm                                                                          */
/* ---------------------------------------------------------------------------------------------- */

/* BFPredNegTable: 8 negative offsets, then 8 words filled with (offset + row stride) per call */
static unsigned short BFPredNegTable[16] = {
	0xFFFF, 0xFFFD, 0xFFFE, 0xFFFB, 0xFFFE, 0xFFFC, 0xFFFD, 0xFFFF,
	0, 0, 0, 0, 0, 0, 0, 0
};
static const unsigned short BFPredTable[8] = { 1, 3, 2, 5, 2, 3, 4, 1 };
static uint32_t BFPredOffset = 0;
static uint32_t BFPartialPred = 0;
static uint32_t BFPartialCount = 0;

/*
 * "[BFPredTable + offset]" with a byte offset. In the asm's data segment BFPredTable sits 272 bytes after
 * BFPredNegTable, so an offset of 0xFFFFFF00 | m (negative predator) lands on BFPredNegTable word 8 + m/2.
 * Offsets are always even and the low byte is masked with PRED_MASK, so these two cases are all there is.
 */
static unsigned Pred_Word(uint32_t offset)
{
	int32_t o = (int32_t)offset;
	if (o >= 0 && o < 16) return BFPredTable[o >> 1];
	if (o >= -256 && o < -256 + 16) return BFPredNegTable[8 + ((o + 256) >> 1)];
	return 0;   /* cannot happen (see above) */
}

/*
 * One predator step: BFPartialCount += BFPartialPred; when bits 8..15 of the sum are set they are cleared
 * and the pixel takes a predator offset (returned in *word): the next table entry.
 * and_bug: the new Single_Line_Predator_Fading(_Trans) do "and byte [BFPredOffset], 2" instead of "add".
 */
static bool Pred_Step(unsigned *word, bool and_bug = false)
{
	uint32_t ebx = BFPartialCount + BFPartialPred;
	if (((ebx >> 8) & 0xFF) == 0) {
		BFPartialCount = ebx;
		return false;
	}
	ebx &= ~0xFF00u;
	uint32_t off = BFPredOffset;
	BFPartialCount = ebx;
	uint32_t low = BFPredOffset & 0xFF;
	low = and_bug ? (low & 2) : ((low + 2) & 0xFF);
	*word = Pred_Word(off) & 0xFFFF;
	low &= PRED_MASK;
	BFPredOffset = (BFPredOffset & ~0xFFu) | low;
	return true;
}

/* line routines of the new system (the asm labels) */
enum LineType {
	L_COPY,      /* Short_Single_Line_Copy (-> Long_Single_Line_Copy) */
	L_SKIP,      /* Single_Line_Skip */
	L_TRANS,     /* Single_Line_Trans */
	L_GHOST,     /* Single_Line_Ghost */
	L_GHOST_T,   /* Single_Line_Ghost_Trans */
	L_FADE,      /* Single_Line_Fading */
	L_FADE_T,    /* Single_Line_Fading_Trans */
	L_SFADE,     /* Single_Line_Single_Fade */
	L_SFADE_T,   /* Single_Line_Single_Fade_Trans */
	L_GFADE,     /* Single_Line_Ghost_Fading */
	L_GFADE_T,   /* Single_Line_Ghost_Fading_Trans */
	L_PRED,      /* Single_Line_Predator */
	L_PRED_T,    /* Single_Line_Predator_Trans */
	L_PGHOST,    /* Single_Line_Predator_Ghost */
	L_PGHOST_T,  /* Single_Line_Predator_Ghost_Trans */
	L_PFADE,     /* Single_Line_Predator_Fading */
	L_PFADE_T,   /* Single_Line_Predator_Fading_Trans */
	L_PGFADE,    /* Single_Line_Predator_Ghost_Fading */
	L_PGFADE_T   /* Single_Line_Predator_Ghost_Fading_Trans */
};

/*
 * NewShapeJumpTable: block b (b = BLIT_* bits of the call's flags) holds 32 entries indexed by a line's
 * BLIT_* bits. Block 15 is also AllFlagsJumpTable. Entries 4 and 5 of a block get patched (see above).
 * Transcribed from the asm.
 */
static unsigned char NewShapeJumpTable[16 * 32] = {
	/* block  0 */ L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block  1 */ L_COPY, L_TRANS, L_COPY, L_TRANS, L_COPY, L_TRANS, L_COPY, L_TRANS, L_COPY, L_TRANS, L_COPY, L_TRANS, L_COPY, L_TRANS, L_COPY, L_TRANS,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block  2 */ L_COPY, L_COPY, L_GHOST, L_GHOST, L_COPY, L_COPY, L_GHOST, L_GHOST, L_COPY, L_COPY, L_GHOST, L_GHOST, L_COPY, L_COPY, L_GHOST, L_GHOST,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block  3 */ L_COPY, L_TRANS, L_GHOST, L_GHOST_T, L_COPY, L_TRANS, L_GHOST, L_GHOST_T, L_COPY, L_TRANS, L_GHOST, L_GHOST_T, L_COPY, L_TRANS, L_GHOST, L_GHOST_T,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block  4 */ L_COPY, L_COPY, L_COPY, L_COPY, L_SFADE, L_SFADE, L_FADE, L_FADE, L_COPY, L_COPY, L_COPY, L_COPY, L_FADE, L_FADE, L_FADE, L_FADE,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block  5 */ L_COPY, L_TRANS, L_COPY, L_TRANS, L_SFADE, L_SFADE_T, L_FADE, L_FADE_T, L_COPY, L_TRANS, L_COPY, L_TRANS, L_FADE, L_FADE_T, L_FADE, L_FADE_T,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block  6 */ L_COPY, L_COPY, L_GHOST, L_GHOST, L_SFADE, L_SFADE, L_GFADE, L_GFADE, L_COPY, L_COPY, L_GHOST, L_GHOST, L_FADE, L_FADE, L_GFADE, L_GFADE,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block  7 */ L_COPY, L_TRANS, L_GHOST, L_GHOST_T, L_SFADE, L_SFADE_T, L_GFADE, L_GFADE_T, L_COPY, L_TRANS, L_GHOST, L_GHOST_T, L_FADE, L_FADE_T, L_GFADE, L_GFADE_T,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block  8 */ L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_COPY, L_PRED, L_PRED, L_PRED, L_PRED, L_PRED, L_PRED, L_PRED, L_PRED,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block  9 */ L_COPY, L_TRANS, L_COPY, L_TRANS, L_COPY, L_TRANS, L_COPY, L_TRANS, L_PRED, L_PRED_T, L_PRED, L_PRED_T, L_PRED, L_PRED_T, L_PRED, L_PRED_T,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block 10 */ L_COPY, L_COPY, L_GHOST, L_GHOST, L_COPY, L_COPY, L_GHOST, L_GHOST, L_PRED, L_PRED, L_PGHOST, L_PGHOST, L_PRED, L_PRED, L_PGHOST, L_PGHOST,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block 11 */ L_COPY, L_TRANS, L_GHOST, L_GHOST_T, L_COPY, L_TRANS, L_GHOST, L_GHOST_T, L_PRED, L_PRED_T, L_PGHOST, L_PGHOST_T, L_PRED, L_PRED_T, L_PGHOST, L_PGHOST_T,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block 12 */ L_COPY, L_COPY, L_COPY, L_COPY, L_SFADE, L_SFADE, L_FADE, L_FADE, L_PRED, L_PRED, L_PRED, L_PRED, L_PFADE, L_PFADE, L_PFADE, L_PFADE,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block 13 */ L_COPY, L_TRANS, L_COPY, L_TRANS, L_SFADE, L_SFADE_T, L_FADE, L_FADE_T, L_PRED, L_PRED_T, L_PRED, L_PRED_T, L_PFADE, L_PFADE_T, L_PFADE, L_PFADE_T,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block 14 */ L_COPY, L_COPY, L_GHOST, L_GHOST, L_SFADE, L_SFADE, L_GFADE, L_GFADE, L_PRED, L_PRED, L_PGHOST, L_PGHOST, L_PFADE, L_PFADE, L_PGFADE, L_PGFADE,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,
	/* block 15 */ L_COPY, L_TRANS, L_GHOST, L_GHOST_T, L_SFADE, L_SFADE_T, L_GFADE, L_GFADE_T, L_PRED, L_PRED_T, L_PGHOST, L_PGHOST_T, L_PFADE, L_PFADE_T, L_PGFADE, L_PGFADE_T,
		L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP, L_SKIP,};

/* ---------------------------------------------------------------------------------------------- */
/* per-call data (the asm's LOCALs)                                                                */
/* ---------------------------------------------------------------------------------------------- */

struct FrameContext {
	const unsigned char *IsTranslucent;
	const unsigned char *Translucent;     /* IsTranslucent + 0x100 */
	const unsigned char *FadingTable;
	uint32_t FadingNum;
};

/* "mov al,[ebx+eax] / dec ecx / jnz": the table applied FadingNum times (0 means 2^32 times) */
static inline unsigned char Fade(const FrameContext &ctx, unsigned char c)
{
	uint32_t n = ctx.FadingNum;
	do {
		c = ctx.FadingTable[c];
	} while (--n);
	return c;
}

/* ghost: opaque if IsTranslucent[c] == 0xFF, else blended with the destination pixel d */
static inline unsigned char Ghost(const FrameContext &ctx, unsigned char c, unsigned char d)
{
	unsigned char t = ctx.IsTranslucent[c];
	if (t == 0xFF) return c;
	return ctx.Translucent[(unsigned)t * 256u + d];
}

/* ---------------------------------------------------------------------------------------------- */
/* new system: one row of "width" pixels; src and dst advance by width                             */
/* ---------------------------------------------------------------------------------------------- */

static void Single_Line(unsigned type, const FrameContext &ctx, const unsigned char *src, unsigned char *dst, int width)
{
	if (width <= 0) return;   /* the asm would loop 2^32 times (see doubts) */
	int i;
	unsigned word;

	switch (type) {
		case L_COPY:
			memcpy(dst, src, (size_t)width);
			break;

		case L_SKIP:
			break;

		case L_TRANS:
			for (i = 0; i < width; i++) if (src[i]) dst[i] = src[i];
			break;

		case L_GHOST:
			for (i = 0; i < width; i++) dst[i] = Ghost(ctx, src[i], dst[i]);
			break;

		case L_GHOST_T:
			for (i = 0; i < width; i++) if (src[i]) dst[i] = Ghost(ctx, src[i], dst[i]);
			break;

		case L_FADE:
			for (i = 0; i < width; i++) dst[i] = Fade(ctx, src[i]);
			break;

		case L_FADE_T:
			for (i = 0; i < width; i++) if (src[i]) dst[i] = Fade(ctx, src[i]);
			break;

		case L_SFADE:
			for (i = 0; i < width; i++) dst[i] = ctx.FadingTable[src[i]];
			break;

		case L_SFADE_T:
			for (i = 0; i < width; i++) if (src[i]) dst[i] = ctx.FadingTable[src[i]];
			break;

		case L_GFADE:
			for (i = 0; i < width; i++) dst[i] = Fade(ctx, Ghost(ctx, src[i], dst[i]));
			break;

		case L_GFADE_T:
			for (i = 0; i < width; i++) if (src[i]) dst[i] = Fade(ctx, Ghost(ctx, src[i], dst[i]));
			break;

		case L_PRED:
			for (i = 0; i < width; i++) {
				if (Pred_Step(&word)) dst[i] = dst[i + word];
			}
			break;

		case L_PRED_T:
			for (i = 0; i < width; i++) {
				if (src[i] == 0) continue;
				if (Pred_Step(&word)) dst[i] = dst[i + word];
			}
			break;

		case L_PGHOST:
		case L_PGHOST_T: {
			/* eax is followed exactly: after a predator step its upper bits hold the offset word */
			uint32_t eax = 0;   /* doubt: the asm starts with the jump table address here */
			for (i = 0; i < width; i++) {
				eax = (eax & ~0xFFu) | src[i];
				if (type == L_PGHOST_T && src[i] == 0) continue;
				if (Pred_Step(&word)) {
					eax = word;
					eax = (eax & ~0xFFu) | dst[i + word];
				}
				unsigned char t = ctx.IsTranslucent[eax];
				if (t != 0xFF) {
					eax = dst[i];
					eax = ctx.Translucent[(unsigned)t * 256u + eax];
				}
				dst[i] = (unsigned char)eax;
			}
			break;
		}

		case L_PFADE:
		case L_PFADE_T:
			for (i = 0; i < width; i++) {
				unsigned char c = src[i];
				if (type == L_PFADE_T && c == 0) continue;
				if (Pred_Step(&word, true)) c = dst[i + word];
				dst[i] = Fade(ctx, c);
			}
			break;

		case L_PGFADE:
		case L_PGFADE_T:
			for (i = 0; i < width; i++) {
				if (type == L_PGFADE_T && src[i] == 0) continue;
				Pred_Step(&word);
				dst[i] = Fade(ctx, 0);   /* "xor eax,eax" before the fade loop */
			}
			break;
	}
}

/*
 * Setup_Shape_Header: stores the call's flags (TRANS | FADING | PREDATOR | GHOST) in the header and
 * classifies every row: BLIT_SKIP if all pixels are transparent, else BLIT_TRANSPARENT if some are, plus
 * BLIT_PREDATOR / BLIT_FADING if the flag is set and a non-transparent pixel exists, BLIT_GHOST if a
 * non-transparent pixel has IsTranslucent != 0xFF.
 */
static void Setup_Shape_Header(int pixel_width, int pixel_height, const unsigned char *src, unsigned char *headers,
	int flags, const unsigned char *IsTranslucent)
{
	uint32_t draw_flags = (uint32_t)flags & (BF_SHAPE_TRANS | BF_SHAPE_FADING | BF_SHAPE_PREDATOR | BF_SHAPE_GHOST);
	memcpy(headers, &draw_flags, 4);   /* little-endian on both targets, like the asm's dword store */
	unsigned char *out = headers + SHAPE_HEADER_SIZE;
	if (pixel_width <= 0 || pixel_height <= 0) return;   /* see doubts */

	for (int row = 0; row < pixel_height; row++) {
		unsigned char bl = 0;
		int trans_count = 0;
		for (int i = 0; i < pixel_width; i++) {
			unsigned char c = *src++;
			if (c == 0 && (flags & BF_SHAPE_TRANS)) {
				bl |= BLIT_TRANSPARENT;
				trans_count++;
				continue;
			}
			if (flags & BF_SHAPE_PREDATOR) bl |= BLIT_PREDATOR;
			if ((flags & BF_SHAPE_GHOST) && IsTranslucent[c] != 0xFF) bl |= BLIT_GHOST;
			if (flags & BF_SHAPE_FADING) bl |= BLIT_FADING;
		}
		unsigned char bh = 0;
		if (bl & BLIT_TRANSPARENT) {
			bh |= BLIT_TRANSPARENT;
			if (pixel_width == trans_count) {
				*out++ = BLIT_SKIP;
				continue;
			}
		}
		bh |= bl & BLIT_PREDATOR;
		bh |= bl & BLIT_GHOST;
		bh |= bl & BLIT_FADING;
		*out++ = bh;
	}
}

/* ---------------------------------------------------------------------------------------------- */
/* old system: BF_* routines over the clipped rectangle                                            */
/* ---------------------------------------------------------------------------------------------- */

static void BF_Draw(unsigned jflags, const FrameContext &ctx, const unsigned char *src, unsigned char *dst,
	int width, int height, int scr_adjust, int dest_adjust)
{
	bool trans = (jflags & FLAG_TRANS) != 0;
	bool ghost = (jflags & FLAG_GHOST) != 0;
	bool fading = (jflags & FLAG_FADING) != 0;
	bool pred = (jflags & FLAG_PREDATOR) != 0;
	unsigned word;

	for (; height > 0; height--) {
		for (int i = 0; i < width; i++) {
			unsigned char c = src[i];
			if (trans && c == 0) continue;
			if (!pred) {
				/* BF_Copy, BF_Trans, BF_Ghost(_Trans), BF_Fading(_Trans), BF_Ghost_Fading(_Trans) */
				if (ghost) c = Ghost(ctx, c, dst[i]);
				if (fading) c = Fade(ctx, c);
				dst[i] = c;
				continue;
			}
			if (!ghost && !fading && !trans) {
				/* BF_Predator: only pixels that take a predator step change */
				if (Pred_Step(&word)) dst[i] = dst[i + word];
				continue;
			}
			/* BF_Predator_Trans / _Ghost(_Trans) / _Fading(_Trans) / _Ghost_Fading(_Trans):
			   the source pixel, or the shifted destination pixel after a predator step */
			if (Pred_Step(&word)) c = dst[i + word];
			if (ghost) c = Ghost(ctx, c, dst[i]);
			if (fading) c = Fade(ctx, c);
			dst[i] = c;
		}
		src += width + scr_adjust;
		dst += width + dest_adjust;
	}
}

/* ---------------------------------------------------------------------------------------------- */

static uint32_t Read32(const unsigned char *p)
{
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

extern "C" long __cdecl Buffer_Frame_To_Page(int x_pixel, int y_pixel, int pixel_width, int pixel_height, void *Buffer,
	GraphicViewPortClass &view, int flags, ...)
{
	const unsigned char *src = (const unsigned char *)Buffer;
	if (src == 0) return 0;

	FrameContext ctx;
	ctx.IsTranslucent = 0;
	ctx.Translucent = 0;
	ctx.FadingTable = 0;
	ctx.FadingNum = 0;

	bool use_old_draw = true;              /* every path below sets it before it matters */
	unsigned char *header_pointer = 0;
	if (UseOldShapeDraw) {
		use_old_draw = true;
	} else if (UseBigShapeBuffer) {
		header_pointer = (unsigned char *)Buffer;
		const char *start = Read32(header_pointer + 8) ? TheaterShapeBufferStart : BigShapeBufferStart;
		src = (const unsigned char *)start + Read32(header_pointer + 4);
		use_old_draw = false;
	}

	va_list args;
	va_start(args, flags);
	unsigned jflags = 0;

	if (flags & BF_SHAPE_CENTER) {
		x_pixel -= pixel_width >> 1;
		y_pixel -= pixel_height >> 1;
	}
	if (flags & BF_SHAPE_TRANS) jflags |= FLAG_TRANS;
	if (flags & BF_SHAPE_GHOST) {
		ctx.IsTranslucent = va_arg(args, const unsigned char *);
		jflags |= FLAG_GHOST;
		ctx.Translucent = ctx.IsTranslucent + 0x100;
	}

	/* choose the jump table block (the pushad block of the asm) */
	unsigned block;
	bool new_shape = !UseBigShapeBuffer || UseOldShapeDraw;
	bool setup = false;
	if (!new_shape) {
		uint32_t draw_flags = Read32(header_pointer);
		if (draw_flags == 0xFFFFFFFFu) {
			setup = true;
		} else if (((uint32_t)flags & (BF_SHAPE_TRANS | BF_SHAPE_FADING | BF_SHAPE_PREDATOR | BF_SHAPE_GHOST)) != draw_flags) {
			new_shape = true;
		}
	}
	if (setup) {
		Setup_Shape_Header(pixel_width, pixel_height, src, header_pointer, flags, ctx.IsTranslucent);
		block = 15;   /* AllFlagsJumpTable */
	} else {
		if (new_shape) use_old_draw = true;
		block = 0;
		if (flags & BF_SHAPE_PREDATOR) block |= BLIT_PREDATOR;
		if (flags & BF_SHAPE_FADING) block |= BLIT_FADING;
		if (flags & BF_SHAPE_TRANS) block |= BLIT_TRANSPARENT;
		if (flags & BF_SHAPE_GHOST) block |= BLIT_GHOST;
	}
	unsigned char *jump_table = NewShapeJumpTable + block * 32;

	if (flags & BF_SHAPE_FADING) {
		ctx.FadingTable = va_arg(args, const unsigned char *);
		uint32_t num = (uint32_t)va_arg(args, int);
		jflags |= FLAG_FADING;
		num &= 0x3F;
		if (num == 0) flags &= ~BF_SHAPE_FADING;
		ctx.FadingNum = num;
		jump_table[4] = L_SFADE;
		jump_table[5] = L_SFADE_T;
		if (num != 1) {
			jump_table[4] = L_FADE;
			jump_table[5] = L_FADE_T;
		}
	}

	if (flags & BF_SHAPE_PREDATOR) {
		uint32_t v = (uint32_t)va_arg(args, int);
		jflags |= FLAG_PREDATOR;
		v <<= 1;
		if ((int32_t)v < 0) {
			v = 0u - v;
			v = 0xFFFFFF00u | (v & PRED_MASK);
		} else {
			v &= PRED_MASK;
		}
		BFPredOffset = v;
		BFPartialCount = 0;
		BFPartialPred = 0x100;
		unsigned stride = (unsigned)(view.Get_Width() + view.Get_XAdd() + view.Get_Pitch());
		for (int i = 7; i >= 0; i--) {
			BFPredNegTable[8 + i] = (unsigned short)(BFPredNegTable[i] + stride);
		}
	}

	if (flags & BF_SHAPE_PARTIAL) {
		BFPartialPred = (uint32_t)va_arg(args, int) & 0xFF;
	}
	va_end(args);

	/* clip against the view port */
	int scr_x = 0, scr_y = 0;
	int x1_pixel = (int)((unsigned)x_pixel + (unsigned)pixel_width);
	int y1_pixel = (int)((unsigned)y_pixel + (unsigned)pixel_height);
	unsigned c0 = Asm_Outcode(x_pixel, y_pixel, view.Get_Width(), view.Get_Height());
	unsigned c1 = Asm_Outcode(x1_pixel, y1_pixel, view.Get_Width(), view.Get_Height());
	if (c0 & c1) return 0;
	if (c0 | c1) {
		use_old_draw = true;
		if (c0 & ASM_CLIP_LEFT) { scr_x = -x_pixel; x_pixel = 0; }
		if (c0 & ASM_CLIP_TOP) { scr_y = -y_pixel; y_pixel = 0; }
		if (c1 & ASM_CLIP_RIGHT) x1_pixel = view.Get_Width();
		if (c1 & ASM_CLIP_BOTTOM) y1_pixel = view.Get_Height();
	}

	int stride = view.Get_XAdd() + view.Get_Pitch() + view.Get_Width();
	unsigned char *dst = (unsigned char *)view.Get_Offset() + (int)((unsigned)stride * (unsigned)y_pixel) + x_pixel;
	int dest_adjust = stride + x_pixel - x1_pixel;
	int scr_adjust = pixel_width - x1_pixel + x_pixel;
	src += (int)((unsigned)scr_y * (unsigned)pixel_width) + scr_x;

	if (!use_old_draw) {
		/* new system: one routine per row, chosen by the row's header byte */
		const unsigned char *line_type = header_pointer + SHAPE_HEADER_SIZE;
		if (pixel_height <= 0) return 0;   /* see doubts */
		for (int row = pixel_height; row > 0; row--) {
			unsigned type = jump_table[*line_type++ & BLIT_ALL];
			Single_Line(type, ctx, src, dst, pixel_width);
			src += pixel_width;
			dst += pixel_width + dest_adjust;
		}
		return 0;
	}

	int height = y1_pixel - y_pixel;
	if (height <= 0) return 0;
	int width = x1_pixel - x_pixel;
	if (width <= 0) return 0;
	BF_Draw(jflags & FLAG_MASK, ctx, src, dst, width, height, scr_adjust, dest_adjust);
	return 0;
}
