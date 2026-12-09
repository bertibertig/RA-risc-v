/* Minimal multimedia declarations (timers, WAVEFORMATEX, mmio) for compiling Red Alert on GCC. */
#ifndef RA_COMPAT_MMSYSTEM_H
#define RA_COMPAT_MMSYSTEM_H
#include "windows.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef UINT MMRESULT;
typedef void (*LPTIMECALLBACK)(UINT, UINT, DWORD, DWORD, DWORD);
typedef struct timecaps_tag { UINT wPeriodMin, wPeriodMax; } TIMECAPS, *LPTIMECAPS;
typedef struct tWAVEFORMATEX { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign, wBitsPerSample, cbSize; } WAVEFORMATEX, *LPWAVEFORMATEX;
typedef struct pcmwaveformat_tag { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign, wBitsPerSample; } PCMWAVEFORMAT;
typedef DWORD FOURCC;
typedef struct _MMCKINFO { FOURCC ckid; DWORD cksize; FOURCC fccType; DWORD dwDataOffset, dwFlags; } MMCKINFO, *LPMMCKINFO;
#define WAVE_FORMAT_PCM 1
#define TIME_PERIODIC 1
#define TIME_ONESHOT 0
#define TIMERR_NOERROR 0
#define MMSYSERR_NOERROR 0
#define mmioFOURCC(a, b, c, d) ((DWORD)(BYTE)(a) | ((DWORD)(BYTE)(b) << 8) | ((DWORD)(BYTE)(c) << 16) | ((DWORD)(BYTE)(d) << 24))
MMRESULT timeSetEvent(UINT, UINT, LPTIMECALLBACK, DWORD, UINT);
MMRESULT timeKillEvent(UINT);
MMRESULT timeBeginPeriod(UINT);
MMRESULT timeEndPeriod(UINT);
MMRESULT timeGetDevCaps(LPTIMECAPS, UINT);
#ifdef __cplusplus
}
#endif
#endif
