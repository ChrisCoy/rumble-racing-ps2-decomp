/* @orig func_0010A160 0x0010A160 */
#include "ps2types.h"

/*
 * Original name: topThread
 * Address: 0x0010A160
 *
 * Loops indefinitely waiting on a semaphore, reads an entry from a ring
 * buffer / queue structure, and dispatches actions (such as WakeupThread,
 * RotateThreadReadyQueue, SuspendThread) based on the entry's command type.
 */

struct ThreadCmd {
    u8 type;
    u8 arg;
};

struct ThreadQueue {
    u32 index;
    u32 pad;
    struct ThreadCmd entries[512];
};

extern s32 D_001F6B90;
extern u8 D_001E6350[];

extern void WaitSema(s32 sema);
extern void RotateThreadReadyQueue(u32 arg);
extern void WakeupThread(u32 arg);
extern void SuspendThread(u32 arg);
extern void kprintf(void *arg);

void topThread(struct ThreadQueue *queue) {
    while (1) {
        u32 idx;
        u8 cmd;
        u8 arg;

        WaitSema(D_001F6B90);

        idx = queue->index & 0x1ff;
        queue->index = idx + 1;

        cmd = queue->entries[idx].type;
        arg = queue->entries[idx].arg;

        switch (cmd) {
            case 0:
                WakeupThread(arg);
                break;
            case 1:
                RotateThreadReadyQueue(arg);
                break;
            case 2:
                SuspendThread(arg);
                break;
            default:
                kprintf(D_001E6350);
                break;
        }
    }
}
