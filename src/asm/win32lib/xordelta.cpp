/*
 * Replaces WIN32LIB/WSA/XORDELTA.ASM.
 *
 * Both routines decode the WSA "XOR delta" format. Commands (one byte, then data):
 *   0x01..0x7F n      : the next n bytes are XORed (or copied) to the target
 *   0x00 n v          : n (1..255) times the value v
 *   0x81..0xFF        : skip (cmd - 0x80) target bytes
 *   0x80 w (16 bit LE): w == 0 ends the stream; w = 1..0x7FFF skips w bytes;
 *                       w & 0x4000 (after removing 0x8000): run of (w - 0xC000) times the next byte,
 *                       else dump of (w - 0x8000) bytes
 *   Counts of 0 are not special-cased: like the asm ("dec / jnz") they mean 2^32.
 * Apply_XOR_Delta: applies the delta (always XOR) to a linear buffer. Returns 0 (eax is 0 at the end
 *   marker).
 * Apply_XOR_Delta_To_Page_Or_Viewport: same, but the target is a rectangle "width" pixels wide whose
 *   rows are "nextrow" bytes apart; copy == 0 XORs, anything else copies (DO_COPY).
 *
 * Doubts: none.
 */
#include "gbuffer.h"
#include "wsa.h"

static unsigned Read16(const unsigned char *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8); }

unsigned int __cdecl Apply_XOR_Delta(char *source_ptr, char *delta_ptr)
{
	unsigned char *dst = (unsigned char *)source_ptr;
	const unsigned char *src = (const unsigned char *)delta_ptr;
	for (;;) {
		uint32_t cmd = *src++;
		uint32_t count;
		if (cmd == 0) {
			count = *src++;
			goto do_run;
		}
		if (!(cmd & 0x80)) {
			count = cmd;
			goto dump;
		}
		cmd -= 0x80;
		if (cmd != 0) {
			dst += cmd;
			continue;
		}
		cmd = Read16(src);
		src += 2;
		if ((short)cmd > 0) {
			dst += cmd;
			continue;
		}
		if (cmd == 0) return 0;
		cmd -= 0x8000;
		if (cmd & 0x4000) {
			count = cmd - 0x4000;
			goto do_run;
		}
		count = cmd;
	dump:
		do {
			*dst++ ^= *src++;
		} while (--count);
		continue;
	do_run:
		{
			unsigned char v = *src++;
			do {
				*dst++ ^= v;
			} while (--count);
		}
	}
}

void __cdecl Apply_XOR_Delta_To_Page_Or_Viewport(void *target, void *delta, int width, int nextrow, int copy)
{
	unsigned char *dst = (unsigned char *)target;
	const unsigned char *src = (const unsigned char *)delta;
	uint32_t w = (uint32_t)width;
	uint32_t col = 0;         /* edx: current column inside the row */
	bool do_copy = (copy != 0);

	for (;;) {
		uint32_t cmd = *src++;
		uint32_t count;
		if (cmd == 0) {
			count = *src++;
			goto do_run;
		}
		if (!(cmd & 0x80)) {
			count = cmd;
			goto dump;
		}
		cmd -= 0x80;
		if (cmd == 0) {
			cmd = Read16(src);
			src += 2;
			if (!((short)cmd > 0)) {
				if (cmd == 0) return;
				cmd -= 0x8000;
				if (cmd & 0x4000) {
					count = cmd - 0x4000;
					goto do_run;
				}
				count = cmd;
				goto dump;
			}
		}
		/* skip cmd bytes, wrapping to the next rows */
		dst -= col;
		col += cmd;
		while (col >= w) {
			col -= w;
			dst += nextrow;
		}
		dst += col;
		continue;
	dump:
		do {
			if (do_copy) *dst = *src;
			else *dst ^= *src;
			src++;
			col++;
			dst++;
			if (col == w) {
				dst -= col;
				col = 0;
				dst += nextrow;
			}
		} while (--count);
		continue;
	do_run:
		{
			unsigned char v = *src++;
			do {
				if (do_copy) *dst = v;
				else *dst ^= v;
				col++;
				dst++;
				if (col == w) {
					dst -= w;
					col = 0;
					dst += nextrow;
				}
			} while (--count);
		}
	}
}
