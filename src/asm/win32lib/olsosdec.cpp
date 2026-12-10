/*
 * Replaces WIN32LIB/AUDIO/OLSOSDEC.ASM (HMI SOS ADPCM, declared extern "C" in WIN32LIB/INCLUDE/SOSCOMP.H).
 *
 * sosCODECInitStream(info)
 *   Starts a new ADPCM stream: index 0, step 7, predicted sample 0, sample counter 0, for both channels.
 *   SOSCODEC.ASM has a second copy that only clears wIndex/dwPredicted (+2); the two objects were in the
 *   same Watcom library and only one can be linked. This (superset) version is used: the fast decoder in
 *   soscodec.cpp reads only the fields both versions clear, and the general decoder below needs wStep = 7
 *   (the first IMA step) to decode the first samples correctly. Doubt: which copy the 1996 linker picked
 *   is not recorded; with the other one the general decoder would start with the step left in the
 *   structure by earlier use.
 *
 * General_sosCODECDecompressData(info, bytes)
 *   The slow, general IMA ADPCM decoder for 8- or 16-bit, mono or stereo output. `bytes` is the number of
 *   output bytes; each 4-bit code (low nibble first) gives one sample: the difference is built from the
 *   current step (step/8 + step/4 + step/2 + step, by code bits), negated for bit 3, added to the
 *   prediction and clamped to 16 bits; the index moves by wCODECIndexTab and selects the next step.
 *   8-bit output is the high byte of the sample with the sign bit flipped (unsigned 8-bit).
 *   Stereo: the left channel uses the even source bytes and every other output sample, then the right
 *   channel (second state set in info) the odd source bytes and the other output samples.
 *   dwSampleIndex(2) is reset at every call, so a call always starts on a fresh source byte. lpSource and
 *   lpDest are not advanced. Returns `bytes`.
 *
 * Doubts (asm behaviour kept): the sample counters run "do ... while (--n)" (mono) and "while ((n -= 2))"
 * (stereo), so a count of 0, or an odd count in stereo, never reaches 0 and runs away exactly like the asm
 * would. The clamp uses ">= 0x7FFF -> 0x7FFF" and "<= -0x8000 -> -0x8000" as in the asm.
 */
#include <stdint.h>
#include <string.h>
#include <wwstd.h>
#include <soscomp.h>

static const uint16_t wCODECIndexTab[16] = {
	0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 2, 4, 6, 8,
	0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 2, 4, 6, 8
};

static const uint16_t wCODECStepTab[89] = {
	7,     8,     9,     10,    11,    12,    13,    14,
	16,    17,    19,    21,    23,    25,    28,    31,
	34,    37,    41,    45,    50,    55,    60,    66,
	73,    80,    88,    97,    107,   118,   130,   143,
	157,   173,   190,   209,   230,   253,   279,   307,
	337,   371,   408,   449,   494,   544,   598,   658,
	724,   796,   876,   963,   1060,  1166,  1282,  1411,
	1552,  1707,  1878,  2066,  2272,  2499,  2749,  3024,
	3327,  3660,  4026,  4428,  4871,  5358,  5894,  6484,
	7132,  7845,  8630,  9493,  10442, 11487, 12635, 13899,
	15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
	32767
};

extern "C" void __cdecl sosCODECInitStream(_SOS_COMPRESS_INFO *info)
{
	info->wIndex = 0;
	info->wStep = 7;
	info->dwPredicted = 0;
	info->dwSampleIndex = 0;
	info->wIndex2 = 0;
	info->wStep2 = 7;
	info->dwPredicted2 = 0;
	info->dwSampleIndex2 = 0;
}

/* The per-channel decoder state inside _SOS_COMPRESS_INFO (first or "2" set of fields). */
struct Channel {
	unsigned long &SampleIndex;
	long &Predicted;
	long &Difference;
	short &CodeBuf;
	short &Code;
	short &Step;
	short &Index;
};

/* One sample: the loop body of ??mainloop / ??mainloopl / ??mainloopr. */
static inline void Decode_Sample(Channel &ch, const unsigned char *&src, int src_step, unsigned char *&dst,
	int dst_step, int bits16)
{
	uint32_t code;
	if (ch.SampleIndex & 1) {
		code = ((uint32_t)(uint16_t)ch.CodeBuf >> 4) & 0x0F;
	} else {
		ch.CodeBuf = (short)*src;
		src += src_step;
		code = (uint32_t)(uint16_t)ch.CodeBuf & 0x0F;
	}
	ch.Code = (short)code;

	uint32_t step = (uint16_t)ch.Step;
	uint32_t diff = 0;
	if (code & 4) diff += step;
	if (code & 2) diff += step >> 1;
	if (code & 1) diff += step >> 2;
	diff += step >> 3;
	if (code & 8) diff = 0U - diff;
	ch.Difference = (long)(int32_t)diff;

	int32_t pred = (int32_t)((uint32_t)ch.Predicted + diff);
	if (pred >= 0x7FFF) pred = 0x7FFF;
	if (pred <= -0x8000) pred = -0x8000;
	ch.Predicted = pred;

	if (bits16) {
		int16_t out = (int16_t)pred;
		memcpy(dst, &out, 2);
	} else {
		*dst = (unsigned char)(((uint32_t)pred >> 8) ^ 0x80);
	}
	dst += dst_step;

	uint16_t index = (uint16_t)((uint16_t)ch.Index + wCODECIndexTab[(uint16_t)ch.Code]);
	if (index >= 0x8000) index = 0;
	else if (index > 88) index = 88;
	ch.Index = (short)index;
	ch.SampleIndex += 1;
	ch.Step = (short)wCODECStepTab[index];
}

extern "C" unsigned long __cdecl General_sosCODECDecompressData(_SOS_COMPRESS_INFO *info, unsigned long bytes)
{
	Channel left = {info->dwSampleIndex, info->dwPredicted, info->dwDifference, info->wCodeBuf,
		info->wCode, info->wStep, info->wIndex};
	Channel right = {info->dwSampleIndex2, info->dwPredicted2, info->dwDifference2, info->wCodeBuf2,
		info->wCode2, info->wStep2, info->wIndex2};
	const int bits16 = (info->wBitSize == 16);

	info->dwSampleIndex = 0;
	info->dwSampleIndex2 = 0;

	uint32_t count = (uint32_t)bytes;
	if (bits16) count >>= 1;

	const unsigned char *src = (const unsigned char *)info->lpSource;
	unsigned char *dst = (unsigned char *)info->lpDest;

	if (info->wChannels != 2) {
		/* mono */
		do {
			Decode_Sample(left, src, 1, dst, bits16 ? 2 : 1, bits16);
		} while (--count != 0);
		return bytes;
	}

	/* stereo, left channel: even source bytes, every other output sample */
	do {
		Decode_Sample(left, src, 2, dst, bits16 ? 4 : 2, bits16);
		count -= 2;
	} while (count != 0);

	/* right channel: odd source bytes, the other output samples */
	count = (uint32_t)bytes;
	src = (const unsigned char *)info->lpSource + 1;
	dst = (unsigned char *)info->lpDest + 1;
	if (bits16) {
		count >>= 1;
		dst++;
	}
	do {
		Decode_Sample(right, src, 2, dst, bits16 ? 4 : 2, bits16);
		count -= 2;
	} while (count != 0);

	return bytes;
}
