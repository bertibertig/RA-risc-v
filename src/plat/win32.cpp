/*
 * Win32 imitation: the Windows functions the game calls, built on the platform interface (plat.h).
 *
 * Only what Red Alert uses, and only as much as it needs:
 *   - window + message queue: the game registers its window procedure (WINSTUB.CPP) and pumps messages
 *     with PeekMessage/GetMessage/DispatchMessage; input from the backend becomes WM_KEYDOWN, WM_MOUSEMOVE...
 *   - keyboard and mouse state (GetKeyState, GetAsyncKeyState, GetCursorPos, ToAscii, ...)
 *   - the multimedia timer (timeSetEvent) that drives the game's 60 Hz tick counter
 *   - critical sections, Sleep, memory status, version, registry (always "not found")
 * Files are in files.cpp.
 */
#include <windows.h>
#include <mmsystem.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <deque>

#include "plat.h"

namespace {

WNDPROC window_proc;
struct HWND__ main_window_object;
HWND const main_window = &main_window_object;
std::deque<MSG> queue;
bool quit_posted;

uint8_t key_down[256];      // current state, by virtual-key code
uint8_t key_toggled[256];   // toggle bit (caps lock, ...)
int mouse_x = 320, mouse_y = 200;

DWORD last_error;

LPARAM mouse_lparam() { return MAKELONG(mouse_x, mouse_y); }

void post(UINT message, WPARAM wparam, LPARAM lparam)
{
	MSG m = {};
	m.hwnd = main_window;
	m.message = message;
	m.wParam = wparam;
	m.lParam = lparam;
	m.time = plat::ms();
	m.pt.x = mouse_x;
	m.pt.y = mouse_y;
	queue.push_back(m);
}

/* turn pending backend input into window messages */
void pump_backend()
{
	plat::Event ev;
	while (plat::poll_event(ev)) {
		switch (ev.type) {
		case plat::EV_KEY: {
			int vk = ev.key & 0xFF;
			if (ev.down && !key_down[vk]) key_toggled[vk] ^= 1;
			key_down[vk] = ev.down ? 1 : 0;
			post(ev.down ? WM_KEYDOWN : WM_KEYUP, vk, 1);
			break;
		}
		case plat::EV_MOUSE_MOVE:
			mouse_x = ev.x;
			mouse_y = ev.y;
			post(WM_MOUSEMOVE, 0, mouse_lparam());
			break;
		case plat::EV_MOUSE_BUTTON: {
			static const int vk[3] = {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON};
			static const UINT down[3] = {WM_LBUTTONDOWN, WM_RBUTTONDOWN, WM_MBUTTONDOWN};
			static const UINT up[3] = {WM_LBUTTONUP, WM_RBUTTONUP, WM_MBUTTONUP};
			int b = ev.button < 0 || ev.button > 2 ? 0 : ev.button;
			mouse_x = ev.x;
			mouse_y = ev.y;
			key_down[vk[b]] = ev.down ? 1 : 0;
			post(ev.down ? down[b] : up[b], 0, mouse_lparam());
			break;
		}
		case plat::EV_QUIT:
			post(WM_DESTROY, 0, 0);
			break;
		default:
			break;
		}
	}
}

bool take(LPMSG msg, bool remove)
{
	if (queue.empty()) pump_backend();
	if (queue.empty()) {
		if (quit_posted) {
			memset(msg, 0, sizeof(*msg));
			msg->message = WM_QUIT;
			if (remove) quit_posted = false;
			return true;
		}
		return false;
	}
	*msg = queue.front();
	if (remove) queue.pop_front();
	return true;
}

/* timeSetEvent: each Windows timer is one platform timer */
struct WinTimer {
	LPTIMECALLBACK callback;
	DWORD user;
	UINT id;
};
WinTimer win_timers[plat::MAX_TIMERS];
void timer_tick(void *arg)
{
	WinTimer *t = (WinTimer *)arg;
	t->callback(t->id, 0, t->user, 0, 0);
}

} // namespace

/* ---- window and messages ------------------------------------------------------------------------------ */
ATOM RegisterClass(const WNDCLASS *wc)
{
	window_proc = wc->lpfnWndProc;
	return 1;
}

HWND CreateWindowEx(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID)
{
	return main_window;
}

HWND FindWindow(LPCSTR, LPCSTR) { return NULL; }   // no other copy of the game is running
// Showing the window makes it the active one: Windows then sends WM_ACTIVATEAPP, which the game waits for
// before it draws (Bootstrap in INIT.CPP loops until GameInFocus).
BOOL ShowWindow(HWND, int show)
{
	if (show != SW_HIDE) post(WM_ACTIVATEAPP, TRUE, 0);
	return TRUE;
}
BOOL UpdateWindow(HWND) { return TRUE; }
HWND SetFocus(HWND w) { return w; }
BOOL SetForegroundWindow(HWND) { return TRUE; }
HICON LoadIcon(HINSTANCE, LPCSTR) { return NULL; }
HCURSOR SetCursor(HCURSOR c) { return c; }
int ShowCursor(BOOL show) { return show ? 0 : -1; }
BOOL ClipCursor(const RECT *) { return TRUE; }
LRESULT DefWindowProc(HWND, UINT, WPARAM, LPARAM) { return 0; }
int DialogBox(HINSTANCE, LPCSTR, HWND, DLGPROC) { return -1; }

UINT RegisterWindowMessage(LPCSTR)
{
	static UINT next = 0xC000;   // Windows hands out private message numbers from 0xC000
	return next++;
}

BOOL PeekMessage(LPMSG msg, HWND, UINT, UINT, UINT flags) { return take(msg, (flags & PM_REMOVE) != 0); }

BOOL GetMessage(LPMSG msg, HWND, UINT, UINT)
{
	while (!take(msg, true)) plat::sleep_ms(1);
	return msg->message != WM_QUIT;
}

BOOL TranslateMessage(const MSG *) { return TRUE; }   // the game reads WM_KEYDOWN itself, no WM_CHAR needed

LRESULT DispatchMessage(const MSG *msg)
{
	return window_proc ? window_proc(msg->hwnd, msg->message, msg->wParam, msg->lParam) : 0;
}

BOOL PostMessage(HWND, UINT message, WPARAM wparam, LPARAM lparam)
{
	post(message, wparam, lparam);
	return TRUE;
}

void PostQuitMessage(int) { quit_posted = true; }

int MessageBox(HWND, LPCSTR text, LPCSTR caption, UINT)
{
	plat::log("message box '%s': %s", caption ? caption : "", text ? text : "");
	return IDOK;
}

void OutputDebugString(LPCSTR text) { plat::log("debug: %s", text); }

/* ---- keyboard and mouse ------------------------------------------------------------------------------- */
short GetKeyState(int vk) { return (short)((key_down[vk & 0xFF] ? 0x8000 : 0) | key_toggled[vk & 0xFF]); }
short GetAsyncKeyState(int vk) { pump_backend(); return key_down[vk & 0xFF] ? (short)0x8000 : 0; }

BOOL GetCursorPos(LPPOINT p)
{
	p->x = mouse_x;
	p->y = mouse_y;
	return TRUE;
}

/* US keyboard layout; the game maps VK codes itself and only asks for the character of a key */
int ToAscii(UINT vk, UINT, const BYTE *state, LPWORD out, UINT)
{
	bool shift = state && (state[VK_SHIFT] & 0x80);
	bool caps = state && (state[VK_CAPITAL] & 1);
	int c = 0;
	if (vk >= 'A' && vk <= 'Z') c = (shift != caps) ? (int)vk : (int)vk + 32;
	else if (vk >= '0' && vk <= '9') c = shift ? ")!@#$%^&*("[vk - '0'] : (int)vk;
	else if (vk == VK_SPACE) c = ' ';
	else if (vk == VK_RETURN) c = '\r';
	else if (vk == VK_BACK) c = '\b';
	else if (vk == VK_TAB) c = '\t';
	else if (vk == VK_ESCAPE) c = 27;
	else if (vk >= 0x60 && vk <= 0x69) c = '0' + (vk - 0x60);   // number pad
	else {
		static const struct { UINT vk; char plain, shifted; } oem[] = {
			{0xBA, ';', ':'}, {0xBB, '=', '+'}, {0xBC, ',', '<'}, {0xBD, '-', '_'}, {0xBE, '.', '>'},
			{0xBF, '/', '?'}, {0xC0, '`', '~'}, {0xDB, '[', '{'}, {0xDC, '\\', '|'}, {0xDD, ']', '}'},
			{0xDE, '\'', '"'}, {0x6A, '*', '*'}, {0x6B, '+', '+'}, {0x6D, '-', '-'}, {0x6E, '.', '.'}, {0x6F, '/', '/'},
		};
		for (auto &o : oem)
			if (o.vk == vk) c = shift ? o.shifted : o.plain;
	}
	if (!c) return 0;
	*out = (WORD)c;
	return 1;
}

SHORT VkKeyScan(char ch)
{
	if (ch >= 'a' && ch <= 'z') return (SHORT)(ch - 32);
	if (ch >= 'A' && ch <= 'Z') return (SHORT)(0x100 | ch);
	if (ch >= '0' && ch <= '9') return ch;
	if (ch == ' ') return VK_SPACE;
	return -1;
}

UINT MapVirtualKey(UINT code, UINT type)
{
	(void)type;
	return code;   // the game only uses it to get a key's scan code for display; the VK code will do
}

/* ---- time --------------------------------------------------------------------------------------------- */
void Sleep(DWORD ms) { plat::sleep_ms(ms); }

MMRESULT timeSetEvent(UINT delay, UINT, LPTIMECALLBACK callback, DWORD user, UINT)
{
	for (int i = 0; i < plat::MAX_TIMERS; i++) {
		WinTimer &t = win_timers[i];
		if (t.id) continue;
		t.callback = callback;
		t.user = user;
		int id = plat::timer_start(delay, timer_tick, &t);
		if (!id) return 0;
		t.id = (UINT)id;
		return t.id;
	}
	return 0;
}

MMRESULT timeKillEvent(UINT id)
{
	for (WinTimer &t : win_timers) {
		if (t.id != id || !id) continue;
		plat::timer_stop((int)id);
		t.id = 0;
		return 0;
	}
	return 97;   // MMSYSERR_INVALPARAM
}

MMRESULT timeBeginPeriod(UINT) { return 0; }
MMRESULT timeEndPeriod(UINT) { return 0; }

void GetSystemTime(LPSYSTEMTIME st)
{
	time_t now = time(nullptr);
	struct tm t;
	gmtime_r(&now, &t);
	st->wYear = (WORD)(t.tm_year + 1900);
	st->wMonth = (WORD)(t.tm_mon + 1);
	st->wDayOfWeek = (WORD)t.tm_wday;
	st->wDay = (WORD)t.tm_mday;
	st->wHour = (WORD)t.tm_hour;
	st->wMinute = (WORD)t.tm_min;
	st->wSecond = (WORD)t.tm_sec;
	st->wMilliseconds = 0;
}

/* ---- threads and locks -------------------------------------------------------------------------------- */
// All critical sections share one recursive lock: the game only uses them to keep its timer callback and
// sound code apart from the main loop.
void InitializeCriticalSection(LPCRITICAL_SECTION) {}
void DeleteCriticalSection(LPCRITICAL_SECTION) {}
void EnterCriticalSection(LPCRITICAL_SECTION) { plat::lock(); }
void LeaveCriticalSection(LPCRITICAL_SECTION) { plat::unlock(); }

HANDLE GetCurrentProcess(void) { return (HANDLE)(intptr_t)-1; }
HANDLE GetCurrentThread(void) { return (HANDLE)(intptr_t)-2; }
BOOL SetThreadPriority(HANDLE, int) { return TRUE; }

BOOL DuplicateHandle(HANDLE, HANDLE source, HANDLE, HANDLE *target, DWORD, BOOL, DWORD)
{
	*target = source;
	return TRUE;
}

void ExitProcess(UINT code) { plat::quit((int)code); }

/* ---- system information ------------------------------------------------------------------------------- */
void GlobalMemoryStatus(LPMEMORYSTATUS m)
{
	memset(m, 0, sizeof(*m));
	m->dwLength = sizeof(*m);
	m->dwTotalPhys = 64u << 20;   // the game wants at least 7 MB; report a 64 MB machine
	m->dwAvailPhys = 48u << 20;
	m->dwTotalPageFile = 64u << 20;
	m->dwAvailPageFile = 64u << 20;
	m->dwTotalVirtual = 512u << 20;
	m->dwAvailVirtual = 256u << 20;
}

DWORD GetVersion(void) { return 0xC0000004; }   // Windows 95 (4.0, high bit set = not NT)
UINT SetErrorMode(UINT) { return 0; }
int GetSystemMetrics(int index) { return index == SM_CXSCREEN ? 640 : index == SM_CYSCREEN ? 480 : 0; }
DWORD GetLastError(void) { return last_error; }

DWORD GetModuleFileName(HMODULE, LPSTR out, DWORD size)
{
	// WinMain changes to the program's folder; "C:.\" keeps it in the data folder that main() chose.
	snprintf(out, size, "C:.\\RA95.EXE");
	return (DWORD)strlen(out);
}

/* the registry is empty: the game falls back to its defaults */
LONG RegOpenKeyEx(HKEY, LPCSTR, DWORD, DWORD, HKEY *key)
{
	*key = NULL;
	return 2;   // ERROR_FILE_NOT_FOUND
}
LONG RegQueryValueEx(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD) { return 2; }
LONG RegCloseKey(HKEY) { return ERROR_SUCCESS; }

/* ---- serial port (null-modem play is not part of the port) ------------------------------------------- */
BOOL SetCommBreak(HANDLE) { return FALSE; }
BOOL ClearCommBreak(HANDLE) { return FALSE; }
BOOL EscapeCommFunction(HANDLE, DWORD) { return FALSE; }
