/* <utime.h> for bare metal: newlib's header defines struct utimbuf but declares no utime(). */
#ifndef BSP_UTIME_H
#define BSP_UTIME_H
#include <sys/utime.h>
#ifdef __cplusplus
extern "C" {
#endif
int utime(const char *path, const struct utimbuf *times);
#ifdef __cplusplus
}
#endif
#endif
