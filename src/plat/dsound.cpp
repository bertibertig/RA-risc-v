/*
 * DirectSound imitation. M2 (title screen): "no sound driver". The game then runs silently, as it did
 * on PCs without a sound card. Sound output comes in the sound milestone.
 */
#include <windows.h>
#include <dsound.h>

#include "plat.h"

HRESULT DirectSoundCreate(GUID *, LPDIRECTSOUND *out, void *)
{
	*out = nullptr;
	plat::log("sound: no driver yet, the game runs silently");
	return DSERR_ALLOCATED;
}
