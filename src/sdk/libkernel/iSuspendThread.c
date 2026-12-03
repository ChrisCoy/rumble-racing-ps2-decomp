/* @orig func_0010A428 0x0010A428 */
#include "ps2types.h"

extern s32 _iSuspendThread(s32 thread_id); /* func_00109320 */
extern s32 iSignalSema(s32 sema_id); /* func_001093D0 */

extern s32 D_001DBF68;
extern s32 D_001F6B90;

struct ThreadQueue {
    s32 unk0;
    u32 count;
    u8 data[512][2];
};

extern struct ThreadQueue D_001F6B98;

/*
 * func_0010A428 (iSuspendThread)
 * If suspending the currently active interrupt/thread context, queues the suspend
 * event (type 2) in D_001F6B98 and signals D_001F6B90; otherwise delegates to _iSuspendThread.
 */
s32 iSuspendThread(s32 thread_id) {
    register s32 sys_call_num __asm__("$3") = -0x2f;
    register s32 cur_thread __asm__("$2");

    __asm__ volatile (
        "syscall"
        : "=r"(cur_thread), "+r"(sys_call_num)
        :
        : "memory"
    );

    if (cur_thread != thread_id) {
        return _iSuspendThread(thread_id);
    }

    if ((u32)cur_thread < 0x100 && D_001DBF68 != 0) {
        u32 idx = D_001F6B98.count & 0x1FF;
        D_001F6B98.count = idx + 1;
        D_001F6B98.data[idx][0] = 2;
        D_001F6B98.data[idx][1] = (u8)cur_thread;
        iSignalSema(D_001F6B90);
        return cur_thread;
    }

    return -1;
}
