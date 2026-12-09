/* Stub for the DOS/Windows-only header <conio.h> (Red Alert on GCC); declarations added as needed. */
#pragma once
#include "windows.h"
#ifdef __cplusplus
extern "C" {
#endif
int getch(void);
int kbhit(void);
int inp(unsigned port);
int outp(unsigned port, int value);
#ifdef __cplusplus
}
#endif
