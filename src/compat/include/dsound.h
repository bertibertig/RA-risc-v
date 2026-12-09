/*
 * Minimal DirectSound declarations for compiling Red Alert on GCC (M1 trial). The port may keep these
 * interfaces and back them with the PCM audio device (platform layer).
 */
#ifndef RA_COMPAT_DSOUND_H
#define RA_COMPAT_DSOUND_H
#include "windows.h"
#include "ddraw.h" /* GUID */

#define DS_OK S_OK
#define DSERR_BUFFERLOST ((HRESULT)0x88780096)
#define DSERR_ALLOCATED ((HRESULT)0x8878000A)
#define DSERR_INVALIDPARAM ((HRESULT)0x80070057)
#define DSSCL_NORMAL 1
#define DSSCL_PRIORITY 2
#define DSSCL_EXCLUSIVE 3
#define DSBCAPS_PRIMARYBUFFER 0x1
#define DSBCAPS_STATIC 0x2
#define DSBCAPS_LOCSOFTWARE 0x8
#define DSBCAPS_CTRLFREQUENCY 0x20
#define DSBCAPS_CTRLPAN 0x40
#define DSBCAPS_CTRLVOLUME 0x80
#define DSBCAPS_GETCURRENTPOSITION2 0x10000
#define DSBCAPS_GLOBALFOCUS 0x8000
#define DSBPLAY_LOOPING 0x1
#define DSBSTATUS_PLAYING 0x1
#define DSBSTATUS_BUFFERLOST 0x2
#define DSBSTATUS_LOOPING 0x4
#define DSBLOCK_FROMWRITECURSOR 0x1
#define DSBLOCK_ENTIREBUFFER 0x2
#define DSBVOLUME_MIN (-10000)
#define DSBVOLUME_MAX 0

typedef struct _DSBUFFERDESC { DWORD dwSize, dwFlags, dwBufferBytes, dwReserved; LPWAVEFORMATEX lpwfxFormat; } DSBUFFERDESC, *LPDSBUFFERDESC;
typedef struct _DSCAPS { DWORD dwSize, dwFlags, dwMinSecondarySampleRate, dwMaxSecondarySampleRate; } DSCAPS, *LPDSCAPS;
typedef struct _DSBCAPS { DWORD dwSize, dwFlags, dwBufferBytes, dwUnlockTransferRate, dwPlayCpuOverhead; } DSBCAPS, *LPDSBCAPS;

struct IDirectSoundBuffer {
	virtual HRESULT QueryInterface(REFIID, LPVOID *) = 0;
	virtual ULONG AddRef() = 0;
	virtual ULONG Release() = 0;
	virtual HRESULT GetCaps(LPDSBCAPS) = 0;
	virtual HRESULT GetCurrentPosition(LPDWORD, LPDWORD) = 0;
	virtual HRESULT GetFormat(LPWAVEFORMATEX, DWORD, LPDWORD) = 0;
	virtual HRESULT GetVolume(LPLONG) = 0;
	virtual HRESULT GetPan(LPLONG) = 0;
	virtual HRESULT GetFrequency(LPDWORD) = 0;
	virtual HRESULT GetStatus(LPDWORD) = 0;
	virtual HRESULT Lock(DWORD, DWORD, LPVOID *, LPDWORD, LPVOID *, LPDWORD, DWORD) = 0;
	virtual HRESULT Play(DWORD, DWORD, DWORD) = 0;
	virtual HRESULT SetCurrentPosition(DWORD) = 0;
	virtual HRESULT SetFormat(LPWAVEFORMATEX) = 0;
	virtual HRESULT SetVolume(LONG) = 0;
	virtual HRESULT SetPan(LONG) = 0;
	virtual HRESULT SetFrequency(DWORD) = 0;
	virtual HRESULT Stop() = 0;
	virtual HRESULT Unlock(LPVOID, DWORD, LPVOID, DWORD) = 0;
	virtual HRESULT Restore() = 0;
};
struct IDirectSound {
	virtual HRESULT QueryInterface(REFIID, LPVOID *) = 0;
	virtual ULONG AddRef() = 0;
	virtual ULONG Release() = 0;
	virtual HRESULT CreateSoundBuffer(LPDSBUFFERDESC, IDirectSoundBuffer **, void *) = 0;
	virtual HRESULT GetCaps(LPDSCAPS) = 0;
	virtual HRESULT DuplicateSoundBuffer(IDirectSoundBuffer *, IDirectSoundBuffer **) = 0;
	virtual HRESULT SetCooperativeLevel(HWND, DWORD) = 0;
};
typedef IDirectSound *LPDIRECTSOUND;
typedef IDirectSoundBuffer *LPDIRECTSOUNDBUFFER;
HRESULT DirectSoundCreate(GUID *, LPDIRECTSOUND *, void *);
#endif
