/* Stub for the DOS/Windows-only header <direct.h> (Red Alert on GCC); declarations added as needed. */
#pragma once
#include "windows.h"
#include <unistd.h>
#ifdef __cplusplus
extern "C" {
#endif
int _chdrive(int);
int _getdrive(void);
#ifdef __cplusplus
}
#endif
