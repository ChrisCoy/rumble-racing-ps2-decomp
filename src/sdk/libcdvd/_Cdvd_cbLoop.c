/* @orig func_0010FA18 0x0010FA18 */
#include "ps2types.h"

/* Forward declaration for target function */
void _Cdvd_cbLoop(void);

/* External callees */
extern s32 WaitSema(s32 sema_id); /* WaitSema */
extern void ExitDeleteThread(void);        /* ExitDeleteThread */
extern void printf(char *fmt, void *cb, s32 arg);
extern void PowerOffCB(void);

/* External globals / variables */
extern s32 D_001DC000;
extern s32 D_001DC004;
extern s32 D_001DBFF4;
extern s32 D_001DC038;
extern s32 D_001DBFE8;
extern void (*D_001DC034)(s32);
extern s32 D_001DC03C;
extern char D_001E66E8[];

/**
 * _Cdvd_cbLoop - CD/DVD callback thread loop.
 *
 * Waits on a semaphore, checks for termination signal (-1), optionally invokes
 * an event callback, and signals a completion handler when event code is 11 (0xb).
 */
void _Cdvd_cbLoop(void) {
    while (1) {
        WaitSema(D_001DC000);

        if (D_001DC038 == -1) {
            D_001DC004 = 0;
            D_001DBFF4 = 0;
            D_001DC038 = 0;
            ExitDeleteThread();
        }

        if (D_001DBFE8 > 0) {
            printf(D_001E66E8, (void *)D_001DC034, D_001DC03C);
        }

        if (D_001DC034 != NULL && D_001DC03C != 0) {
            D_001DC034(D_001DC03C);
        }

        if (D_001DC03C == 11) {
            PowerOffCB();
        }

        D_001DC004 = 0;
    }
}
