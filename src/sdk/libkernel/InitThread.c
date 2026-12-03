/* @orig func_0010A238 0x0010A238 */
#include "ps2types.h"

/*
 * Global variables:
 * 0x001dbf68: Thread ID (s32) -> lui $s0, 0x1e; lw $v0, -0x4098($s0) (0x001e0000 - 0x4098 = 0x001dbf68)
 * 0x001f6b90: Semaphore / Sync ID (s32) -> lui $s1, 0x1f; sw $v0, 0x6b90($s1) (0x001f0000 + 0x6b90 = 0x001f6b90)
 * 0x001f6790: Stack pointer / buffer -> 0x001f6790
 * 0x001f16f0: Thread function / arg -> 0x001f16f0 (or entry point func_0010A160?)
 * 0x0010a160: Entry point function -> lui $v0, 0x11; addiu $v0, -0x5ea0 = 0x0010a160 (func_0010A160)
 * 0x001f6b98: Thread status / struct -> 0x001f6b98 (size 8 bytes, initialized with two zeros)
 */

extern s32 D_001DBF68;
extern s32 D_001F6B90;
extern u8 D_001F6790[];
extern u8 D_001F16F0[];
extern s32 D_001F6B98[];

extern s32 CreateThread(void *param); /* CreateThread */
extern s32 _StartThread(s32 thread_id, void *arg); /* StartThread / ReferThreadStatus */
extern s32 ChangeThreadPriority(s32 arg0, s32 arg1); /* ChangeThreadPriority */
extern s32 GetThreadId(void); /* GetThreadId */
extern s32 CreateSema(void *param); /* CreateSema */
extern s32 DeleteSema(s32 sema_id); /* DeleteSema */
extern void topThread(void *arg);

struct ThreadParam {
    u32 status;
    void *entry;
    void *stack;
    s32 stack_size;
    void *gp_reg;
    s32 init_priority;
    s32 current_priority;
    u32 attr;
    u32 option;
};

struct SemaParam {
    s32 current_count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
};

/*
 * func_0010A238 (InitThread):
 * Initializes and starts a background thread and its associated synchronization semaphore.
 * Returns the thread ID on success, or -1 on error.
 */
s32 InitThread(void) {
    struct SemaParam sema;
    struct ThreadParam th;
    s32 sema_id;
    s32 th_id;

    if (D_001DBF68 > 0) {
        return -1;
    }

    sema.max_count = 255;
    sema.init_count = 0;
    sema_id = CreateSema(&sema);
    D_001F6B90 = sema_id;
    if (sema_id < 0) {
        return -1;
    }

    th.entry = (void *)topThread;
    th.stack = D_001F6790;
    th.stack_size = 0x400;
    th.gp_reg = D_001F16F0;
    th.init_priority = 0;

    th_id = CreateThread(&th);
    D_001DBF68 = th_id;

    if (th_id < 0) {
        DeleteSema(D_001F6B90);
        return -1;
    }

    D_001F6B98[0] = 0;
    D_001F6B98[1] = 0;
    _StartThread(th_id, &D_001F6B98[0]);

    ChangeThreadPriority(GetThreadId(), 1);

    return D_001DBF68;
}
