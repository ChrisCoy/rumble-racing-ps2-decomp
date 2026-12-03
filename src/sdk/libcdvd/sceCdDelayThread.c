/* @orig func_0010F8C0 0x0010F8C0 */
#include "ps2types.h"

/*
 * Callee declarations:
 * 0x001093A0 -> CreateSema
 * 0x001093B0 -> DeleteSema
 * 0x001093E0 -> WaitSema
 * 0x00109FC8 -> SetAlarm / timer callback setup (handler: 0x0010F8B8)
 *
 * Original name: sceCdDelayThread
 * Delays the current thread by creating a semaphore, scheduling a callback
 * after `usec` microseconds to signal the semaphore, waiting on it, and deleting it.
 */
extern s32 CreateSema(void *semaParam);
extern s32 SetAlarm(u16 usec, void *callback, s32 semaId);
extern s32 WaitSema(s32 semaId);
extern s32 DeleteSema(s32 semaId);

struct SemaParam {
    u32 currentCount;
    u32 maxCount;
    u32 initCount;
    u32 waitThreads;
    u32 attr;
    u32 option;
};

void sceCdDelayThread(u16 usec) {
    struct SemaParam sema;
    s32 semaId;

    sema.maxCount = 1;
    sema.initCount = 0;
    sema.option = 0;

    semaId = CreateSema(&sema);
    SetAlarm(usec, (void *)0x0010F8B8, semaId);
    WaitSema(semaId);
    DeleteSema(semaId);
}
