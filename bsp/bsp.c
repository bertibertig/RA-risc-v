/*
 * Device drivers: UART, framebuffer, keyboard/pointer, test finisher.
 */
#include "bsp.h"

/* ---- UART ---- */

void uart_init(void) {
	REG32(UART0_BASE + UART_TXCTRL) = 1; /* txen */
	REG32(UART0_BASE + UART_RXCTRL) = 1; /* rxen */
}

void uart_putc(char c) {
	while (REG32(UART0_BASE + UART_TXDATA) & UART_TXDATA_FULL)
		;
	REG32(UART0_BASE + UART_TXDATA) = (uint8_t)c;
}

int uart_getc(void) {
	uint32_t v = REG32(UART0_BASE + UART_RXDATA);
	if (v & UART_RXDATA_EMPTY) return -1;
	return (int)(v & 0xFF);
}

/* ---- framebuffer ---- */

void fb_fill(uint16_t color) {
	/* two pixels per 32-bit store halves the number of TLM transactions */
	volatile uint32_t *p = (volatile uint32_t *)FB_BASE;
	uint32_t v = ((uint32_t)color << 16) | color;
	for (int i = 0; i < FB_WIDTH * FB_HEIGHT / 2; i++) p[i] = v;
}

/* ---- input ---- */

void input_init(void) {
	/* any write to ctrl resets the event fifo; bit 0 enables the device */
	REG32(KBD_BASE + KBD_CTRL) = 1;
	REG32(PTR_BASE + PTR_CTRL) = 1;
}

int kbd_poll(uint32_t *code, int *pressed) {
	uint32_t v = REG32(KBD_BASE + KBD_KEY);
	if (!(v & KBD_DATA_AVAIL)) return 0;
	*code = (v & KBD_CODE_MASK) >> KBD_CODE_SHIFT;
	*pressed = (v & KBD_PRESSED) != 0;
	return 1;
}

int ptr_poll(int32_t *x, int32_t *y, uint32_t *buttons) {
	uint32_t v = REG32(PTR_BASE + PTR_BUTTONMASK);
	if (!(v & PTR_DATA_AVAIL)) return 0;
	*buttons = v & ~PTR_DATA_AVAIL;
	*x = (int32_t)REG32(PTR_BASE + PTR_X);
	*y = (int32_t)REG32(PTR_BASE + PTR_Y);
	return 1;
}

/* ---- simulation control ---- */

void bsp_poweroff(int code) {
	if (code == 0)
		REG32(TEST_FINISHER_BASE) = TEST_FINISHER_PASS;
	else
		REG32(TEST_FINISHER_BASE) = ((uint32_t)code << 16) | TEST_FINISHER_FAIL;
	for (;;) __asm__ volatile("wfi");
}

/* libgcc unwinder registration (what crtbegin.o does in a hosted program) */
extern char __eh_frame_start[];
extern void __register_frame_info(const void *begin, void *ob);

/* called from crt0 before the static constructors */
void bsp_early_init(void) {
	static uint32_t eh_object[8]; /* struct object of unwind-dw2-fde.h, 6 words on RV32 */
	uart_init();
	__register_frame_info(__eh_frame_start, eh_object);
}

/* debug: run the static constructors one by one, printing each address (BSP_TRACE_CTORS) */
extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);
void bsp_trace_ctors(void) {
	static const char hex[] = "0123456789abcdef";
	for (void (**f)(void) = __init_array_start; f < __init_array_end; f++) {
		uintptr_t a = (uintptr_t)*f;
		for (int i = 28; i >= 0; i -= 4) uart_putc(hex[(a >> i) & 15]);
		uart_putc('\n');
		(*f)();
	}
}
