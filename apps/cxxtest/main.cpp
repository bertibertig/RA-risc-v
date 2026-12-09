/*
 * C++ runtime check for the bare-metal BSP, before Red Alert (C++, ~300k lines) is built:
 *  - global constructors run before main (crt0 -> __libc_init_array); RA has hundreds of global objects
 *  - operator new/delete go through newlib malloc
 *  - virtual calls and a static local with a constructor
 * Prints PASS/FAIL on the UART and powers off.
 */
#include <stdio.h>
#include <string.h>

#include "bsp.h"

static int ctor_order = 0;

struct Global {
	int order;
	Global() : order(++ctor_order) {}
};

static Global g_first;
static Global g_second;

struct Shape {
	virtual ~Shape() {}
	virtual int area() const = 0;
};

struct Rect : Shape {
	int w, h;
	Rect(int w_, int h_) : w(w_), h(h_) {}
	int area() const override { return w * h; }
};

struct Square : Rect {
	explicit Square(int s) : Rect(s, s) {}
	int area() const override { return Rect::area() + 0; }
};

static int counted(void) {
	static Global local; /* constructed on first call */
	return local.order;
}

int main(void) {
	int fails = 0;
	printf("cxxtest: C++ runtime check\n");

	if (g_first.order != 1 || g_second.order != 2) {
		printf("FAIL global constructors: %d %d\n", g_first.order, g_second.order);
		fails++;
	}

	Shape *shapes[2] = {new Rect(3, 4), new Square(5)};
	int sum = shapes[0]->area() + shapes[1]->area();
	if (sum != 12 + 25) {
		printf("FAIL virtual calls: %d\n", sum);
		fails++;
	}
	for (Shape *s : shapes)
		delete s;

	char *buf = new char[640 * 480]; /* one RA screen buffer */
	memset(buf, 0x5a, 640 * 480);
	if (buf[640 * 480 - 1] != 0x5a) {
		printf("FAIL new[]\n");
		fails++;
	}
	delete[] buf;

	if (counted() != 3 || counted() != 3) {
		printf("FAIL static local\n");
		fails++;
	}

	printf("cxxtest: %s\n", fails ? "FAIL" : "PASS");
	bsp_poweroff(fails);
	return fails;
}
