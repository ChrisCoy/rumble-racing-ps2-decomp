/* @orig func_0010A310 0x0010A310 */
#include "ps2types.h"

/*
 * func_0010A310 (iWakeupThread)
 *
 * Checks the current execution context / thread via syscall 0xFFFFFFD1 (GetThreadId).
 * If the current thread matches the passed thread ID (a0):
 *   - Verifies the thread ID is < 0x100 and a global flag at 0x001DBF68 is set.
 *   - Enqueues an entry in a ring buffer at 0x001F6B98 (advancing count & 0x1FF).
 *   - Signals a semaphore (0x001F6B90) via func_001093D0 (iSignalSema).
 *   - Returns thread id (or -1 on failure / when flag is not set).
 * Otherwise, delegates to func_001092E0 (_iWakeupThread).
 */

extern s32 _iWakeupThread(s32 thread_id);
extern s32 iSignalSema(s32 sema_id);

extern s32 D_001DBF68;
extern s32 D_001F6B90;

struct ThreadQueue {
    s32 unk0;
    u32 count;
    u8 data[512][2];
};

extern struct ThreadQueue D_001F6B98;

s32 iWakeupThread(s32 thread_id) {
    register s32 sys_call_num __asm__("$3") = -0x2f;
    register s32 cur_thread __asm__("$2");

    __asm__ volatile (
        "syscall"
        : "=r"(cur_thread), "+r"(sys_call_num)
        :
        : "memory"
    );

    if (cur_thread != thread_id) {
        return _iWakeupThread(thread_id);
    }

    if ((u32)cur_thread < 0x100) {
        if (D_001DBF68 != 0) {
            u32 idx = D_001F6B98.count & 0x1ff;
            D_001F6B98.count = idx + 1;
            D_001F6B98.data[idx][0] = 0;
            D_001F6B98.data[idx][1] = (u8)cur_thread;
            iSignalSema(D_001F6B90);
            return cur_thread;
        }
    }

    return -1;
}
