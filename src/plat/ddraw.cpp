/*
 * DirectDraw imitation (decision D8): the game keeps its DirectDraw code, these objects back it with RAM.
 *
 * Red Alert draws everything itself, in software, into "locked" surfaces. A surface here is just a block
 * of 8-bit pixels. The primary surface is the screen: when the game unlocks it, or changes the palette,
 * the backend is told that the picture changed (plat::screen_changed).
 *
 * The visible surface reports DDSCAPS_VIDEOMEMORY (the game refuses to run without a "video memory"
 * primary page). The driver reports no blitter, so the game keeps its hidden page in its own RAM and
 * copies with its own (C) routines; Blt still works for the few places that call it.
 */
#include <windows.h>
#include <ddraw.h>
#include <stdlib.h>
#include <string.h>

#include "plat.h"

const GUID IID_IDirectDraw2 = {0xB3A6F3E0, 0x2B43, 0x11CF, {0xA2, 0xDE, 0x00, 0xAA, 0x00, 0xB9, 0x33, 0x56}};

namespace {

int mode_width = 640, mode_height = 480;
struct RamSurface *primary;

struct RamPalette final : IDirectDrawPalette {
	ULONG refs = 1;
	PALETTEENTRY entries[256];

	void publish()
	{
		uint8_t rgb[256 * 3];
		for (int i = 0; i < 256; i++) {
			rgb[i * 3] = entries[i].peRed;
			rgb[i * 3 + 1] = entries[i].peGreen;
			rgb[i * 3 + 2] = entries[i].peBlue;
		}
		plat::set_palette(rgb);
	}
	HRESULT QueryInterface(REFIID, LPVOID *) override { return E_NOTIMPL; }
	ULONG AddRef() override { return ++refs; }
	ULONG Release() override
	{
		ULONG r = --refs;
		if (!r) delete this;
		return r;
	}
	HRESULT GetCaps(LPDWORD caps) override
	{
		if (caps) *caps = DDPCAPS_8BIT | DDPCAPS_ALLOW256;
		return DD_OK;
	}
	HRESULT GetEntries(DWORD, DWORD start, DWORD count, LPPALETTEENTRY out) override
	{
		if (start + count > 256) return DDERR_INVALIDPARAMS;
		memcpy(out, entries + start, count * sizeof(PALETTEENTRY));
		return DD_OK;
	}
	HRESULT Initialize(IDirectDraw *, DWORD, LPPALETTEENTRY) override { return DDERR_ALREADYINITIALIZED; }
	HRESULT SetEntries(DWORD, DWORD start, DWORD count, LPPALETTEENTRY in) override
	{
		if (start + count > 256) return DDERR_INVALIDPARAMS;
		memcpy(entries + start, in, count * sizeof(PALETTEENTRY));
		publish();
		return DD_OK;
	}
};

struct RamSurface final : IDirectDrawSurface {
	ULONG refs = 1;
	int width, height, pitch;
	DWORD caps;
	uint8_t *pixels;
	int locks = 0;
	RamPalette *palette = nullptr;

	RamSurface(int w, int h, DWORD c) : width(w), height(h), pitch(w), caps(c)
	{
		pixels = (uint8_t *)calloc((size_t)w * h, 1);
	}
	~RamSurface()
	{
		if (primary == this) {
			primary = nullptr;
			plat::set_screen(nullptr, 0, 0, 0);
		}
		if (palette) palette->Release();
		free(pixels);
	}
	bool is_primary() const { return (caps & DDSCAPS_PRIMARYSURFACE) != 0; }

	HRESULT QueryInterface(REFIID, LPVOID *) override { return E_NOTIMPL; }
	ULONG AddRef() override { return ++refs; }
	ULONG Release() override
	{
		ULONG r = --refs;
		if (!r) delete this;
		return r;
	}
	HRESULT AddAttachedSurface(IDirectDrawSurface *) override { return DD_OK; }

	// Copy or fill a rectangle. Rows are copied in the safe direction, so overlapping blits work (the
	// library tests this at start-up, Check_Overlapped_Blit_Capability).
	HRESULT Blt(LPRECT dst_rect, IDirectDrawSurface *src_if, LPRECT src_rect, DWORD flags, LPDDBLTFX fx) override
	{
		RECT d = dst_rect ? *dst_rect : RECT{0, 0, width, height};
		int w = d.right - d.left, h = d.bottom - d.top;
		if (w <= 0 || h <= 0 || d.left < 0 || d.top < 0 || d.right > width || d.bottom > height) return DDERR_INVALIDRECT;
		if (flags & DDBLT_COLORFILL) {
			for (int y = 0; y < h; y++) memset(pixels + (d.top + y) * pitch + d.left, fx ? (int)fx->dwFillColor : 0, w);
		} else {
			RamSurface *src = static_cast<RamSurface *>(src_if);
			if (!src) return DDERR_INVALIDPARAMS;
			RECT s = src_rect ? *src_rect : RECT{0, 0, src->width, src->height};
			if (s.right - s.left != w || s.bottom - s.top != h) return DDERR_NOSTRETCHHW;
			if (s.left < 0 || s.top < 0 || s.right > src->width || s.bottom > src->height) return DDERR_INVALIDRECT;
			bool upward = src == this && d.top > s.top;
			for (int i = 0; i < h; i++) {
				int y = upward ? h - 1 - i : i;
				memmove(pixels + (d.top + y) * pitch + d.left, src->pixels + (s.top + y) * src->pitch + s.left, w);
			}
		}
		if (is_primary()) plat::screen_changed();
		return DD_OK;
	}
	HRESULT BltFast(DWORD x, DWORD y, IDirectDrawSurface *src, LPRECT src_rect, DWORD) override
	{
		RamSurface *s = static_cast<RamSurface *>(src);
		RECT r = src_rect ? *src_rect : RECT{0, 0, s->width, s->height};
		RECT d = {(LONG)x, (LONG)y, (LONG)(x + r.right - r.left), (LONG)(y + r.bottom - r.top)};
		return Blt(&d, src, &r, 0, nullptr);
	}
	HRESULT Flip(IDirectDrawSurface *, DWORD) override
	{
		plat::screen_changed();
		return DD_OK;
	}
	HRESULT GetAttachedSurface(LPDDSCAPS, IDirectDrawSurface **) override { return DDERR_NOTFOUND; }
	HRESULT GetBltStatus(DWORD) override { return DD_OK; }   // blits finish at once
	HRESULT GetCaps(LPDDSCAPS out) override
	{
		out->dwCaps = caps | DDSCAPS_VIDEOMEMORY;
		return DD_OK;
	}
	HRESULT GetDC(HDC *) override { return DDERR_CANTCREATEDC; }
	HRESULT GetFlipStatus(DWORD) override { return DD_OK; }
	HRESULT GetPalette(IDirectDrawPalette **out) override
	{
		if (!palette) return DDERR_NOPALETTEATTACHED;
		palette->AddRef();
		*out = palette;
		return DD_OK;
	}
	HRESULT GetSurfaceDesc(LPDDSURFACEDESC desc) override
	{
		desc->dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PITCH;
		desc->dwWidth = width;
		desc->dwHeight = height;
		desc->lPitch = pitch;
		desc->lpSurface = pixels;
		desc->ddsCaps.dwCaps = caps | DDSCAPS_VIDEOMEMORY;
		desc->ddpfPixelFormat.dwRGBBitCount = 8;
		return DD_OK;
	}
	HRESULT IsLost() override { return DD_OK; }
	HRESULT Lock(LPRECT, LPDDSURFACEDESC desc, DWORD, HANDLE) override
	{
		GetSurfaceDesc(desc);
		locks++;
		return DD_OK;
	}
	HRESULT ReleaseDC(HDC) override { return DD_OK; }
	HRESULT Restore() override { return DD_OK; }
	HRESULT SetPalette(IDirectDrawPalette *p) override
	{
		if (p) p->AddRef();
		if (palette) palette->Release();
		palette = static_cast<RamPalette *>(p);
		if (palette && is_primary()) palette->publish();
		return DD_OK;
	}
	HRESULT Unlock(LPVOID) override
	{
		if (locks > 0) locks--;
		if (is_primary() && !locks) plat::screen_changed();
		return DD_OK;
	}
};

struct RamDirectDraw final : IDirectDraw2 {
	ULONG refs = 1;

	HRESULT QueryInterface(REFIID, LPVOID *) override { return E_NOTIMPL; }
	ULONG AddRef() override { return ++refs; }
	ULONG Release() override
	{
		ULONG r = --refs;
		if (!r) delete this;
		return r;
	}
	HRESULT CreatePalette(DWORD, LPPALETTEENTRY entries, IDirectDrawPalette **out, void *) override
	{
		RamPalette *p = new RamPalette;
		memcpy(p->entries, entries, sizeof(p->entries));
		*out = p;
		return DD_OK;
	}
	HRESULT CreateSurface(LPDDSURFACEDESC desc, IDirectDrawSurface **out, void *) override
	{
		DWORD caps = desc->ddsCaps.dwCaps;
		RamSurface *s;
		if (caps & DDSCAPS_PRIMARYSURFACE) {
			if (primary) return DDERR_PRIMARYSURFACEALREADYEXISTS;
			s = new RamSurface(mode_width, mode_height, caps);
			primary = s;
			plat::set_screen(s->pixels, s->width, s->height, s->pitch);
		} else {
			if (!(desc->dwFlags & DDSD_WIDTH) || !(desc->dwFlags & DDSD_HEIGHT)) return DDERR_INVALIDPARAMS;
			s = new RamSurface(desc->dwWidth, desc->dwHeight, caps);
		}
		if (!s->pixels) {
			delete s;
			return DDERR_OUTOFMEMORY;
		}
		*out = s;
		return DD_OK;
	}
	// A plain frame buffer: no blitter, no hardware help (the game then draws everything in software).
	HRESULT GetCaps(LPDDCAPS hw, LPDDCAPS emulated) override
	{
		LPDDCAPS both[2] = {hw, emulated};
		for (LPDDCAPS c : both) {
			if (!c) continue;
			DWORD size = c->dwSize;
			memset(c, 0, sizeof(*c));
			c->dwSize = size;
			c->dwCaps = DDCAPS_NOHARDWARE;
			c->dwPalCaps = DDPCAPS_8BIT | DDPCAPS_ALLOW256;
			c->dwVidMemTotal = 4 << 20;
			c->dwVidMemFree = 4 << 20;
		}
		return DD_OK;
	}
	HRESULT RestoreDisplayMode() override { return DD_OK; }
	HRESULT SetCooperativeLevel(HWND, DWORD) override { return DD_OK; }
	HRESULT SetDisplayMode(DWORD w, DWORD h, DWORD bits) override
	{
		if (bits != 8) return DDERR_INVALIDMODE;   // the MPEG player asked for 16-bit; not supported
		if (w != 640 && w != 320) return DDERR_INVALIDMODE;
		mode_width = (int)w;
		mode_height = (int)h;
		plat::log("display mode %ux%u", (unsigned)w, (unsigned)h);
		return DD_OK;
	}
	HRESULT WaitForVerticalBlank(DWORD, HANDLE) override { return DD_OK; }
	HRESULT SetDisplayMode(DWORD w, DWORD h, DWORD bits, DWORD, DWORD) override { return SetDisplayMode(w, h, bits); }
	HRESULT GetAvailableVidMem(LPDDSCAPS, LPDWORD total, LPDWORD free_bytes) override
	{
		if (total) *total = 4 << 20;
		if (free_bytes) *free_bytes = 4 << 20;
		return DD_OK;
	}
};

} // namespace

HRESULT DirectDrawCreate(GUID *, LPDIRECTDRAW *out, void *)
{
	*out = new RamDirectDraw;
	return DD_OK;
}
