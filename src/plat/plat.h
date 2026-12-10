/*
 * The port's platform interface: what the game needs from the machine, in a few plain functions.
 *
 *   game (1996 code) --Win32/DirectDraw calls--> src/plat/win32.cpp, ddraw.cpp, ... --plat::--> backend
 *
 * The Win32 / DirectX imitation (win32.cpp, ddraw.cpp, dsound.cpp, files.cpp) is the same on every target.
 * Only the backend differs:
 *   src/plat/host/  32-bit Linux reference build: headless, screenshots and scripted input (M2)
 *   src/plat/rv32/  bare-metal RISC-V VP: palette blitter, VNC input, CLINT timer (M4)
 *
 * This header is plain C++ with no game or Windows types, so backends need nothing else.
 */
#ifndef RA_PLAT_H
#define RA_PLAT_H

#include <stdint.h>

namespace plat {

/* ---- start and stop ---------------------------------------------------------------------------------- */
void init(int argc, char **argv);   // called first by main()
const char *data_dir(void);         // folder with the game data (becomes the current folder)
[[noreturn]] void quit(int code);   // flush output, stop the timer, exit
void log(const char *fmt, ...);     // diagnostics (stderr / UART)

/* ---- time --------------------------------------------------------------------------------------------- */
uint32_t ms(void);                   // monotonic milliseconds since init
void sleep_ms(uint32_t ms);
// Periodic callbacks (Windows timeSetEvent). The game runs several: its 60 Hz clock, the mouse cursor and
// the sound mixer. They run on other threads (host) or from the timer interrupt (rv32).
// timer_start returns an id > 0, or 0 if no timer is free.
enum { MAX_TIMERS = 8 };
int timer_start(uint32_t period_ms, void (*callback)(void *), void *user);
void timer_stop(int id);
void lock(void);                     // protects game state shared with the timer callback (critical sections)
void unlock(void);

/* ---- screen ------------------------------------------------------------------------------------------- */
// The visible picture is the game's primary DirectDraw surface: 8-bit pixels plus a 256-colour palette.
// The backend reads them when it shows or saves a frame.
void set_screen(const uint8_t *pixels, int width, int height, int pitch);
void set_palette(const uint8_t rgb[256 * 3]);   // 8-bit components
void screen_changed(void);                      // the game finished drawing into the screen (Unlock/Flip)

/* ---- input -------------------------------------------------------------------------------------------- */
enum EventType { EV_NONE, EV_KEY, EV_MOUSE_MOVE, EV_MOUSE_BUTTON, EV_QUIT };
struct Event {
	EventType type;
	int key;        // EV_KEY: Windows virtual-key code (VK_...)
	int down;       // EV_KEY / EV_MOUSE_BUTTON: 1 pressed, 0 released
	int button;     // EV_MOUSE_BUTTON: 0 left, 1 right, 2 middle
	int x, y;       // mouse position in screen pixels (all mouse events)
};
bool poll_event(Event &event);  // next pending input event, false if none

} // namespace plat

#endif
