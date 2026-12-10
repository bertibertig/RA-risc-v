/*
 * Host backend (32-bit Linux reference build): headless.
 *
 * The host build exists to check the port against the original behaviour before it runs on the RISC-V VP,
 * so it has no window. Instead it can be driven and observed from the command line:
 *
 *   RA_DATA=data/ra-de          game data folder (default: current folder)
 *   RA_SHOT_DIR=build/shots     where screenshots go (default build/shots)
 *   RA_SHOTS=3000,8000          take a screenshot (PPM) at these times in ms after start
 *   RA_QUIT_MS=10000            exit after this many ms (after the screenshots of that moment)
 *   RA_INPUT="2000 key 13; 4000 click 320 200; 5000 move 10 10"
 *                               scripted input: key VK (press+release), click X Y (left), rclick X Y, move X Y
 *   RA_LOG_FRAMES=1             print a hash of every new frame (for bit-exactness checks)
 *
 * The game's 60 Hz timer callback runs on its own thread, as it did on Windows (timeSetEvent).
 */
#include "../plat.h"

#include <errno.h>
#include <link.h>
#include <sys/mman.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <string>
#include <vector>

namespace plat {

namespace {
struct timespec start_time;
const char *data_folder = ".";

const uint8_t *screen_pixels;
int screen_w, screen_h, screen_pitch;
uint8_t palette[256 * 3];
uint32_t frame_hash_last;
bool log_frames;

std::vector<uint32_t> shot_times;
size_t next_shot;
std::string shot_dir = "build/shots";
uint32_t quit_ms;
int shot_number;

struct Scripted { uint32_t at; Event ev; };
std::vector<Scripted> script;
size_t next_script;
int mouse_x = 320, mouse_y = 200;

pthread_mutex_t big_lock;
struct Timer {
	pthread_t thread;
	volatile bool running;
	uint32_t period;
	void (*callback)(void *);
	void *user;
};
Timer timers[MAX_TIMERS];

uint32_t fnv1a(const uint8_t *p, size_t n, uint32_t h = 2166136261u)
{
	for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
	return h;
}

uint32_t frame_hash(void)
{
	if (!screen_pixels) return 0;
	uint32_t h = 2166136261u;
	for (int y = 0; y < screen_h; y++) h = fnv1a(screen_pixels + y * screen_pitch, screen_w, h);
	return fnv1a(palette, sizeof(palette), h);
}

void write_screenshot(void)
{
	if (!screen_pixels) return;
	mkdir(shot_dir.c_str(), 0777);   // one level is enough (build/ exists)
	char name[512];
	snprintf(name, sizeof(name), "%s/shot-%03d-%06u.ppm", shot_dir.c_str(), shot_number++, ms());
	FILE *f = fopen(name, "wb");
	if (!f) { log("screenshot %s: %s", name, strerror(errno)); return; }
	fprintf(f, "P6\n%d %d\n255\n", screen_w, screen_h);
	std::vector<uint8_t> row(screen_w * 3);
	for (int y = 0; y < screen_h; y++) {
		const uint8_t *src = screen_pixels + y * screen_pitch;
		for (int x = 0; x < screen_w; x++) memcpy(&row[x * 3], &palette[src[x] * 3], 3);
		fwrite(row.data(), 1, row.size(), f);
	}
	fclose(f);
	log("screenshot %s (frame hash %08x)", name, frame_hash());
}

/* screenshots and the exit time are checked whenever the game looks for input or shows a frame */
void check_clock(void)
{
	uint32_t now = ms();
	while (next_shot < shot_times.size() && now >= shot_times[next_shot]) {
		write_screenshot();
		next_shot++;
	}
	if (quit_ms && now >= quit_ms) {
		log("RA_QUIT_MS reached");
		quit(0);
	}
}

void parse_script(const char *text)
{
	std::string s(text);
	size_t pos = 0;
	while (pos < s.size()) {
		size_t end = s.find(';', pos);
		if (end == std::string::npos) end = s.size();
		std::string item = s.substr(pos, end - pos);
		pos = end + 1;
		unsigned at; char what[16]; int a = 0, b = 0;
		int n = sscanf(item.c_str(), " %u %15s %d %d", &at, what, &a, &b);
		if (n < 2) continue;
		Event ev = {};
		if (!strcmp(what, "key") && n >= 3) {
			ev.type = EV_KEY; ev.key = a; ev.down = 1; script.push_back({at, ev});
			ev.down = 0; script.push_back({at + 50, ev});
		} else if ((!strcmp(what, "click") || !strcmp(what, "rclick")) && n >= 4) {
			ev.type = EV_MOUSE_MOVE; ev.x = a; ev.y = b; script.push_back({at, ev});
			ev.type = EV_MOUSE_BUTTON; ev.button = what[0] == 'r'; ev.down = 1; script.push_back({at + 20, ev});
			ev.down = 0; script.push_back({at + 80, ev});
		} else if (!strcmp(what, "move") && n >= 4) {
			ev.type = EV_MOUSE_MOVE; ev.x = a; ev.y = b; script.push_back({at, ev});
		} else {
			log("RA_INPUT: cannot read '%s'", item.c_str());
		}
	}
}

void *timer_main(void *arg)
{
	Timer *t = (Timer *)arg;
	struct timespec next;
	clock_gettime(CLOCK_MONOTONIC, &next);
	while (t->running) {
		next.tv_nsec += (long)t->period * 1000000L;
		while (next.tv_nsec >= 1000000000L) { next.tv_nsec -= 1000000000L; next.tv_sec++; }
		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, nullptr);
		if (t->running) t->callback(t->user);
	}
	return nullptr;
}
/* Watcom put string literals in writable memory and the game relies on it (strupr on a file name literal,
 * MIXFILE.CPP). On the RISC-V board all RAM is writable anyway; on Linux, make the program's read-only
 * data segments writable before the game starts. */
int unprotect_segment(struct dl_phdr_info *info, size_t, void *)
{
	if (info->dlpi_name && info->dlpi_name[0]) return 1;   // first entry = the program itself; stop after it
	long page = sysconf(_SC_PAGESIZE);
	for (int i = 0; i < info->dlpi_phnum; i++) {
		const ElfW(Phdr) &ph = info->dlpi_phdr[i];
		if (ph.p_type != PT_LOAD || (ph.p_flags & PF_W) || (ph.p_flags & PF_X)) continue;
		uintptr_t start = (info->dlpi_addr + ph.p_vaddr) & ~(uintptr_t)(page - 1);
		uintptr_t end = info->dlpi_addr + ph.p_vaddr + ph.p_memsz;
		if (mprotect((void *)start, end - start, PROT_READ | PROT_WRITE) != 0) log("mprotect: %s", strerror(errno));
	}
	return 1;
}
} // namespace

void init(int argc, char **argv)
{
	dl_iterate_phdr(unprotect_segment, nullptr);
	(void)argc; (void)argv;
	clock_gettime(CLOCK_MONOTONIC, &start_time);
	setvbuf(stderr, nullptr, _IONBF, 0);
	pthread_mutexattr_t attr;
	pthread_mutexattr_init(&attr);
	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_init(&big_lock, &attr);

	if (const char *d = getenv("RA_DATA")) data_folder = d;
	if (const char *d = getenv("RA_SHOT_DIR")) shot_dir = d;
	if (shot_dir[0] != '/') {   // main() changes to the data folder: keep the path relative to the start folder
		char cwd[4096];
		if (getcwd(cwd, sizeof(cwd))) shot_dir = std::string(cwd) + "/" + shot_dir;
	}
	if (const char *t = getenv("RA_SHOTS")) {
		for (const char *p = t; *p;) {
			shot_times.push_back((uint32_t)strtoul(p, (char **)&p, 10));
			while (*p == ',' || *p == ' ') p++;
		}
	}
	if (const char *q = getenv("RA_QUIT_MS")) quit_ms = (uint32_t)strtoul(q, nullptr, 10);
	if (const char *i = getenv("RA_INPUT")) parse_script(i);
	log_frames = getenv("RA_LOG_FRAMES") != nullptr;
}

const char *data_dir(void) { return data_folder; }

void quit(int code)
{
	for (int i = 1; i <= MAX_TIMERS; i++) timer_stop(i);
	log("exit %d after %u ms", code, ms());
	fflush(stdout);
	_exit(code);
}

void log(const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	fprintf(stderr, "[ra %6u] ", ms());
	vfprintf(stderr, fmt, ap);
	fputc('\n', stderr);
	va_end(ap);
}

uint32_t ms(void)
{
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return (uint32_t)((now.tv_sec - start_time.tv_sec) * 1000 + (now.tv_nsec - start_time.tv_nsec) / 1000000);
}

void sleep_ms(uint32_t n)
{
	check_clock();
	struct timespec t = {(time_t)(n / 1000), (long)(n % 1000) * 1000000L};
	nanosleep(&t, nullptr);
}

int timer_start(uint32_t period_ms, void (*callback)(void *), void *user)
{
	for (int i = 0; i < MAX_TIMERS; i++) {
		Timer &t = timers[i];
		if (t.running) continue;
		t.period = period_ms ? period_ms : 1;
		t.callback = callback;
		t.user = user;
		t.running = true;
		if (pthread_create(&t.thread, nullptr, timer_main, &t) != 0) {
			t.running = false;
			return 0;
		}
		return i + 1;
	}
	return 0;
}

void timer_stop(int id)
{
	if (id < 1 || id > MAX_TIMERS) return;
	Timer &t = timers[id - 1];
	if (!t.running) return;
	t.running = false;
	if (!pthread_equal(pthread_self(), t.thread)) pthread_join(t.thread, nullptr);
	else pthread_detach(t.thread);
}

void lock(void) { pthread_mutex_lock(&big_lock); }
void unlock(void) { pthread_mutex_unlock(&big_lock); }

void set_screen(const uint8_t *pixels, int width, int height, int pitch)
{
	screen_pixels = pixels; screen_w = width; screen_h = height; screen_pitch = pitch;
}

void set_palette(const uint8_t rgb[256 * 3])
{
	memcpy(palette, rgb, sizeof(palette));
	screen_changed();
}

void screen_changed(void)
{
	if (log_frames && screen_pixels) {
		uint32_t h = frame_hash();
		if (h != frame_hash_last) {
			frame_hash_last = h;
			log("frame %08x", h);
		}
	}
	check_clock();
}

bool poll_event(Event &event)
{
	check_clock();
	if (next_script < script.size() && ms() >= script[next_script].at) {
		event = script[next_script++].ev;
		if (event.type == EV_MOUSE_MOVE) { mouse_x = event.x; mouse_y = event.y; }
		event.x = mouse_x; event.y = mouse_y;
		return true;
	}
	return false;
}

} // namespace plat
