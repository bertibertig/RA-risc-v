/*
 * Stub for the Greenleaf CommLib modem header (Greenleaf Communications Library, not in the EA release).
 * Only the names the Red Alert modem code mentions, so that it compiles; modem play is not part of the
 * port (no serial port on the board), the functions are never called.
 */
#pragma once
typedef struct _PORT PORT;
#define ASSUCCESS 0
#define ASUSERABORT (-16)
#define ASBUFREMPTY (-14)
#define ASIRQINUSE (-30)
#define COM1 0
#define COM2 1
#define COM3 2
#define COM4 3
#ifdef __cplusplus
extern "C" {
#endif
int PortClose(PORT *);
int PortKillTime(PORT *, long);
int HMWaitForOK(long, char *);
int HMSetDialingMethod(PORT *, int);
int HMDial(PORT *, char *);
int HMAnswer(PORT *);
int HMInputLine(PORT *, long, char *, int);
int HMSendString(PORT *, char *);
int HMSendStringNoWait(PORT *, char *, int);
void HMSetUpEchoRoutine(void (*)(char));
void HMSetUpAbortKey(long);
PORT *PortOpenGreenleafFast(long, long, char, int, long);
#ifdef __cplusplus
}
#endif
