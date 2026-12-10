/*
 * Minimal Win32 declarations for compiling the 1996 Red Alert source on GCC (M1 trial, platform layer M2).
 * Only types, constants and prototypes the game uses; nothing here talks to Windows. The functions the
 * port keeps are implemented by the platform layer (src/plat/), the rest of the Windows-only code is
 * left out of the build.
 */
#ifndef RA_COMPAT_WINDOWS_H
#define RA_COMPAT_WINDOWS_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned long DWORD; /* long, as in the Windows SDK (32 bits on both targets) */
typedef long LONG;
typedef unsigned long ULONG;
typedef unsigned int UINT;
typedef int INT;
typedef char CHAR;
typedef unsigned char UCHAR;
typedef short SHORT;
typedef unsigned short USHORT;
typedef float FLOAT;
typedef void VOID_T;
typedef int32_t HRESULT;
typedef int64_t LONGLONG;
typedef uint64_t ULONGLONG;
typedef intptr_t LPARAM;
typedef uintptr_t WPARAM;
typedef intptr_t LRESULT;
typedef DWORD COLORREF;
typedef WORD ATOM;
typedef char *LPSTR, *PSTR;
typedef const char *LPCSTR, *PCSTR, *LPCTSTR;
typedef char *LPTSTR;
typedef char TCHAR;
typedef void *LPVOID, *PVOID;
typedef const void *LPCVOID;
typedef BYTE *LPBYTE, *PBYTE;
typedef WORD *LPWORD;
typedef DWORD *LPDWORD, *PDWORD;
typedef LONG *LPLONG;
typedef BOOL *LPBOOL;
typedef int *LPINT;
typedef void *HANDLE;
#define DECLARE_HANDLE(n) typedef struct n##__ { int unused; } *n
DECLARE_HANDLE(HWND);
DECLARE_HANDLE(HINSTANCE);
DECLARE_HANDLE(HDC);
DECLARE_HANDLE(HPALETTE);
DECLARE_HANDLE(HBITMAP);
DECLARE_HANDLE(HKEY);
DECLARE_HANDLE(HMENU);
DECLARE_HANDLE(HICON);
DECLARE_HANDLE(HBRUSH);
DECLARE_HANDLE(HFONT);
DECLARE_HANDLE(HGDIOBJ_T);
DECLARE_HANDLE(HMMIO);
DECLARE_HANDLE(HRGN);
DECLARE_HANDLE(HPEN);
typedef HINSTANCE HMODULE;
typedef HICON HCURSOR;
typedef void *HGDIOBJ;
typedef HANDLE HGLOBAL, HLOCAL;
typedef LONG *PLONG;

#define TRUE 1
#define FALSE 0
#define CONST const
#define VOID void
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define S_OK ((HRESULT)0)
#define E_FAIL ((HRESULT)0x80004005L)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define LOWORD(l) ((WORD)((DWORD)(l) & 0xffff))
#define HIWORD(l) ((WORD)((DWORD)(l) >> 16))
#define LOBYTE(w) ((BYTE)((w) & 0xff))
#define HIBYTE(w) ((BYTE)((WORD)(w) >> 8))
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#define INFINITE 0xFFFFFFFF
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258

typedef struct tagRECT { LONG left, top, right, bottom; } RECT, *LPRECT, *PRECT;
typedef const RECT *LPCRECT;
typedef struct tagPOINT { LONG x, y; } POINT, *LPPOINT, *PPOINT;
typedef struct tagSIZE { LONG cx, cy; } SIZE, *LPSIZE;
typedef struct tagMSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; } MSG, *LPMSG;
typedef struct tagPALETTEENTRY { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY, *LPPALETTEENTRY;
typedef struct tagLOGPALETTE { WORD palVersion; WORD palNumEntries; PALETTEENTRY palPalEntry[1]; } LOGPALETTE, *LPLOGPALETTE, *PLOGPALETTE;
typedef struct tagRGBQUAD { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; } RGBQUAD, *LPRGBQUAD;
typedef struct tagRGBTRIPLE { BYTE rgbtBlue, rgbtGreen, rgbtRed; } RGBTRIPLE;
#pragma pack(push, 2)
typedef struct tagBITMAPFILEHEADER { WORD bfType; DWORD bfSize; WORD bfReserved1, bfReserved2; DWORD bfOffBits; } BITMAPFILEHEADER, *LPBITMAPFILEHEADER;
#pragma pack(pop)
typedef struct tagBITMAPINFOHEADER {
	DWORD biSize; LONG biWidth, biHeight; WORD biPlanes, biBitCount; DWORD biCompression, biSizeImage;
	LONG biXPelsPerMeter, biYPelsPerMeter; DWORD biClrUsed, biClrImportant;
} BITMAPINFOHEADER, *LPBITMAPINFOHEADER, *PBITMAPINFOHEADER;
typedef struct tagBITMAPCOREHEADER { DWORD bcSize; WORD bcWidth, bcHeight, bcPlanes, bcBitCount; } BITMAPCOREHEADER, *LPBITMAPCOREHEADER;
typedef struct tagBITMAPINFO { BITMAPINFOHEADER bmiHeader; RGBQUAD bmiColors[1]; } BITMAPINFO, *LPBITMAPINFO;
typedef struct tagBITMAPCOREINFO { BITMAPCOREHEADER bmciHeader; RGBTRIPLE bmciColors[1]; } BITMAPCOREINFO, *LPBITMAPCOREINFO;
#define BI_RGB 0
typedef struct _FILETIME { DWORD dwLowDateTime, dwHighDateTime; } FILETIME, *LPFILETIME;
typedef struct _SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME, *LPSYSTEMTIME;
typedef union _LARGE_INTEGER { struct { DWORD LowPart; LONG HighPart; } u; LONGLONG QuadPart; } LARGE_INTEGER;
typedef struct _MEMORYSTATUS { DWORD dwLength, dwMemoryLoad, dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual; } MEMORYSTATUS, *LPMEMORYSTATUS;
typedef struct _OSVERSIONINFO { DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformId; CHAR szCSDVersion[128]; } OSVERSIONINFO;
typedef struct _CRITICAL_SECTION { int dummy; } CRITICAL_SECTION, *LPCRITICAL_SECTION;
typedef struct _SECURITY_ATTRIBUTES { DWORD nLength; LPVOID lpSecurityDescriptor; BOOL bInheritHandle; } SECURITY_ATTRIBUTES, *LPSECURITY_ATTRIBUTES;
typedef struct _OVERLAPPED { DWORD Internal, InternalHigh, Offset, OffsetHigh; HANDLE hEvent; } OVERLAPPED, *LPOVERLAPPED;
typedef struct _WIN32_FIND_DATA {
	DWORD dwFileAttributes; FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
	DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1; CHAR cFileName[260]; CHAR cAlternateFileName[14];
} WIN32_FIND_DATA, *LPWIN32_FIND_DATA;
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef struct tagWNDCLASS {
	UINT style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance; HICON hIcon;
	HCURSOR hCursor; HBRUSH hbrBackground; LPCSTR lpszMenuName, lpszClassName;
} WNDCLASS;
typedef struct tagPAINTSTRUCT { HDC hdc; BOOL fErase; RECT rcPaint; BOOL fRestore, fIncUpdate; BYTE rgbReserved[32]; } PAINTSTRUCT;
typedef DWORD (*LPTHREAD_START_ROUTINE)(LPVOID);

/* messages and keys the game handles */
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_ACTIVATE 0x0006
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ACTIVATEAPP 0x001C
#define WM_SETCURSOR 0x0020
#define WM_SYSCOMMAND 0x0112
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_TIMER 0x0113
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_RBUTTONDBLCLK 0x0206
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MBUTTONDBLCLK 0x0209
#define WM_USER 0x0400
#define PM_REMOVE 1
#define PM_NOREMOVE 0
#define MB_OK 0
#define IDOK 1
#define IDCANCEL 2
#define IDYES 6
#define IDNO 7
#define MB_ICONEXCLAMATION 0x30
#define MB_ICONSTOP 0x10
#define MB_YESNO 4
#define IDYES 6
#define IDNO 7
#define SW_SHOW 5
#define SW_HIDE 0
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_MBUTTON 0x04
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_CAPITAL 0x14
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91
#define VK_F1 0x70
#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define OPEN_EXISTING 3
#define CREATE_ALWAYS 2
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_SHARE_READ 1
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define DRIVE_CDROM 5
#define DRIVE_FIXED 3
#define DRIVE_REMOVABLE 2
#define HKEY_LOCAL_MACHINE ((HKEY)(uintptr_t)0x80000002)
#define HKEY_CURRENT_USER ((HKEY)(uintptr_t)0x80000001)
#define ERROR_SUCCESS 0
#define KEY_READ 0x20019
#define KEY_ALL_ACCESS 0xF003F
#define REG_SZ 1
#define REG_DWORD 4
#define GMEM_FIXED 0
#define GMEM_MOVEABLE 2
#define GMEM_ZEROINIT 0x40
#define GHND (GMEM_MOVEABLE | GMEM_ZEROINIT)
#define GPTR (GMEM_FIXED | GMEM_ZEROINIT)
#define THREAD_PRIORITY_NORMAL 0
#define THREAD_PRIORITY_HIGHEST 2
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define CS_HREDRAW 2
#define CS_VREDRAW 1
#define CS_DBLCLKS 8
#define WS_POPUP 0x80000000
#define WS_VISIBLE 0x10000000
#define WS_EX_TOPMOST 0x8
#define IDC_ARROW ((LPCSTR)32512)
#define IDI_APPLICATION ((LPCSTR)32512)
#define VER_PLATFORM_WIN32_NT 2
#define VER_PLATFORM_WIN32_WINDOWS 1

/* functions (declared only; the platform layer implements what the port keeps) */
DWORD GetTickCount(void);
DWORD timeGetTime(void);
void Sleep(DWORD ms);
BOOL QueryPerformanceCounter(LARGE_INTEGER *);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *);
BOOL PeekMessage(LPMSG, HWND, UINT, UINT, UINT);
BOOL GetMessage(LPMSG, HWND, UINT, UINT);
BOOL TranslateMessage(const MSG *);
LRESULT DispatchMessage(const MSG *);
BOOL PostMessage(HWND, UINT, WPARAM, LPARAM);
LRESULT SendMessage(HWND, UINT, WPARAM, LPARAM);
void PostQuitMessage(int);
LRESULT DefWindowProc(HWND, UINT, WPARAM, LPARAM);
int MessageBox(HWND, LPCSTR, LPCSTR, UINT);
int ShowCursor(BOOL);
HCURSOR SetCursor(HCURSOR);
BOOL GetCursorPos(LPPOINT);
BOOL SetCursorPos(int, int);
BOOL ShowWindow(HWND, int);
BOOL UpdateWindow(HWND);
HWND SetFocus(HWND);
HWND GetFocus(void);
BOOL DestroyWindow(HWND);
BOOL SetForegroundWindow(HWND);
short GetAsyncKeyState(int);
short GetKeyState(int);
int ToAscii(UINT, UINT, const BYTE *, LPWORD, UINT);
BOOL GetKeyboardState(LPBYTE);
UINT MapVirtualKey(UINT, UINT);
HANDLE CreateFile(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
BOOL ReadFile(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
BOOL WriteFile(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
BOOL CloseHandle(HANDLE);
DWORD SetFilePointer(HANDLE, LONG, PLONG, DWORD);
DWORD GetFileSize(HANDLE, LPDWORD);
BOOL DeleteFile(LPCSTR);
HANDLE FindFirstFile(LPCSTR, LPWIN32_FIND_DATA);
BOOL FindNextFile(HANDLE, LPWIN32_FIND_DATA);
BOOL FindClose(HANDLE);
UINT GetDriveType(LPCSTR);
DWORD GetLogicalDrives(void);
DWORD GetCurrentDirectory(DWORD, LPSTR);
BOOL SetCurrentDirectory(LPCSTR);
DWORD GetModuleFileName(HMODULE, LPSTR, DWORD);
BOOL GetVolumeInformation(LPCSTR, LPSTR, DWORD, LPDWORD, LPDWORD, LPDWORD, LPSTR, DWORD);
BOOL GetDiskFreeSpace(LPCSTR, LPDWORD, LPDWORD, LPDWORD, LPDWORD);
DWORD GetLastError(void);
HGLOBAL GlobalAlloc(UINT, size_t);
HGLOBAL GlobalFree(HGLOBAL);
LPVOID GlobalLock(HGLOBAL);
BOOL GlobalUnlock(HGLOBAL);
size_t GlobalSize(HGLOBAL);
void GlobalMemoryStatus(LPMEMORYSTATUS);
LPVOID VirtualAlloc(LPVOID, size_t, DWORD, DWORD);
BOOL VirtualFree(LPVOID, size_t, DWORD);
BOOL VirtualLock(LPVOID, size_t);
BOOL VirtualUnlock(LPVOID, size_t);
void InitializeCriticalSection(LPCRITICAL_SECTION);
void DeleteCriticalSection(LPCRITICAL_SECTION);
void EnterCriticalSection(LPCRITICAL_SECTION);
void LeaveCriticalSection(LPCRITICAL_SECTION);
HANDLE CreateThread(LPSECURITY_ATTRIBUTES, size_t, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD);
BOOL SetThreadPriority(HANDLE, int);
HANDLE GetCurrentThread(void);
HANDLE GetCurrentProcess(void);
DWORD WaitForSingleObject(HANDLE, DWORD);
HANDLE CreateEvent(LPSECURITY_ATTRIBUTES, BOOL, BOOL, LPCSTR);
BOOL SetEvent(HANDLE);
BOOL ResetEvent(HANDLE);
BOOL GetVersionEx(OSVERSIONINFO *);
void GetLocalTime(LPSYSTEMTIME);
void GetSystemTime(LPSYSTEMTIME);
LONG RegOpenKeyEx(HKEY, LPCSTR, DWORD, DWORD, HKEY *);
LONG RegOpenKey(HKEY, LPCSTR, HKEY *);
LONG RegCreateKeyEx(HKEY, LPCSTR, DWORD, LPSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, HKEY *, LPDWORD);
LONG RegQueryValueEx(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
LONG RegSetValueEx(HKEY, LPCSTR, DWORD, DWORD, const BYTE *, DWORD);
LONG RegCloseKey(HKEY);
int wsprintf(LPSTR, LPCSTR, ...);
int lstrlen(LPCSTR);
LPSTR lstrcpy(LPSTR, LPCSTR);
LPSTR lstrcat(LPSTR, LPCSTR);
int lstrcmpi(LPCSTR, LPCSTR);
void OutputDebugString(LPCSTR);
void ExitProcess(UINT);
HMODULE LoadLibrary(LPCSTR);
BOOL FreeLibrary(HMODULE);
void *GetProcAddress(HMODULE, LPCSTR);
HDC GetDC(HWND);
int ReleaseDC(HWND, HDC);
BOOL BitBlt(HDC, int, int, int, int, HDC, int, int, DWORD);
HCURSOR LoadCursor(HINSTANCE, LPCSTR);
HICON LoadIcon(HINSTANCE, LPCSTR);
ATOM RegisterClass(const WNDCLASS *);
HWND CreateWindowEx(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
HWND CreateWindow(LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
HDC BeginPaint(HWND, PAINTSTRUCT *);
BOOL EndPaint(HWND, const PAINTSTRUCT *);
int GetSystemMetrics(int);
BOOL InvalidateRect(HWND, const RECT *, BOOL);
BOOL ClipCursor(const RECT *);
int GetDeviceCaps(HDC, int);
UINT GetSystemPaletteEntries(HDC, UINT, UINT, LPPALETTEENTRY);
HPALETTE CreatePalette(const LOGPALETTE *);
BOOL DeleteObject(HGDIOBJ);
HGDIOBJ SelectObject(HDC, HGDIOBJ);
HPALETTE SelectPalette(HDC, HPALETTE, BOOL);
UINT RealizePalette(HDC);
HWND FindWindow(LPCSTR, LPCSTR);
HWND GetActiveWindow(void);
BOOL IsIconic(HWND);
UINT SetTimer(HWND, UINT, UINT, void *);
BOOL KillTimer(HWND, UINT);
LONG GetWindowLong(HWND, int);
LONG SetWindowLong(HWND, int, LONG);

#ifdef __cplusplus
}
#endif


/* ---- added for M2 (host build): DDE, file information, process/handle, more constants ---- */
DECLARE_HANDLE(HSZ);
DECLARE_HANDLE(HCONV);
DECLARE_HANDLE(HDDEDATA);
typedef HDDEDATA (CALLBACK *PFNCALLBACK)(UINT, UINT, HCONV, HSZ, HSZ, HDDEDATA, DWORD, DWORD);
typedef struct _BY_HANDLE_FILE_INFORMATION {
	DWORD dwFileAttributes; FILETIME ftCreationTime; FILETIME ftLastAccessTime; FILETIME ftLastWriteTime;
	DWORD dwVolumeSerialNumber; DWORD nFileSizeHigh; DWORD nFileSizeLow; DWORD nNumberOfLinks;
	DWORD nFileIndexHigh; DWORD nFileIndexLow;
} BY_HANDLE_FILE_INFORMATION, *LPBY_HANDLE_FILE_INFORMATION;
BOOL GetFileInformationByHandle(HANDLE, LPBY_HANDLE_FILE_INFORMATION);
BOOL FileTimeToDosDateTime(const FILETIME *, WORD *, WORD *);
BOOL DosDateTimeToFileTime(WORD, WORD, LPFILETIME);
BOOL SetFileTime(HANDLE, const FILETIME *, const FILETIME *, const FILETIME *);
#define FILE_ATTRIBUTE_READONLY 0x01
#define FILE_ATTRIBUTE_HIDDEN 0x02
#define FILE_ATTRIBUTE_SYSTEM 0x04
#define FILE_ATTRIBUTE_ARCHIVE 0x20
#define FILE_ATTRIBUTE_TEMPORARY 0x100
UINT SetErrorMode(UINT);
#define SEM_FAILCRITICALERRORS 0x0001
DWORD GetVersion(void);
BOOL DuplicateHandle(HANDLE, HANDLE, HANDLE, HANDLE *, DWORD, BOOL, DWORD);
#define DUPLICATE_CLOSE_SOURCE 0x1
#define DUPLICATE_SAME_ACCESS 0x2
#define THREAD_ALL_ACCESS 0x1f03ff
SHORT VkKeyScan(char);
#define SW_SHOWNORMAL 1
#define SW_SHOWMINIMIZED 2
#define SW_SHOWMAXIMIZED 3
#define SW_MINIMIZE 6
#define SW_RESTORE 9
#define MB_ICONQUESTION 0x20
#define MB_ICONINFORMATION 0x40
#define E_NOTIMPL ((HRESULT)0x80004001L)
#define E_FAIL ((HRESULT)0x80004005L)
BOOL SetCommBreak(HANDLE);
BOOL ClearCommBreak(HANDLE);
BOOL EscapeCommFunction(HANDLE, DWORD);
#define SETDTR 5
#define CLRDTR 6
#define ERROR 0 /* wingdi.h (region result); WIN32LIB/IFF/WRITEPCX.CPP relies on it */

/* for CODE/WINSTUB.CPP (window procedure, dialogs) */
typedef BOOL (CALLBACK *DLGPROC)(HWND, UINT, WPARAM, LPARAM);
#define MAKEINTRESOURCE(i) ((LPSTR)((ULONG)((WORD)(i))))
int DialogBox(HINSTANCE, LPCSTR, HWND, DLGPROC);
UINT RegisterWindowMessage(LPCSTR);
#define PM_NOYIELD 0x0002
#define SC_CLOSE 0xF060
#define SC_SCREENSAVE 0xF140
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1

#include "mmsystem.h"
#include "winsock.h" /* the real windows.h includes it too (CODE/TCPIP.H relies on that) */

#endif
