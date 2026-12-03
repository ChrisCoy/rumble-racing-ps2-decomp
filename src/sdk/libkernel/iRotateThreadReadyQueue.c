/* @orig func_0010A3A8 0x0010A3A8 */
#include "ps2types.h"

/*
 * Callee: iSignalSema wrapper or kernel interrupt-level semaphore signal
 */
extern s32 iSignalSema(s32 sema_id);

/*
 * Global variables:
 * 0x001DBF68: 0x001E0000 - 0x4098 = 0x001DBF68
 * 0x001F6B90: Semaphore ID
 * 0x001F6B98: Base structure / array pointer
 */
extern s32 D_001DBF68;
extern s32 D_001F6B90;

struct QueueData {
    u32 pad;
    u32 count;
    u8 buffer[1024];
};

extern struct QueueData D_001F6B98;

/*
 * func_0010A3A8 (iRotateThreadReadyQueue)
 *
 * Checks if priority < 0x80 and subsystem is initialized (D_001DBF68 != 0).
 * If valid, writes tag (1) and priority into ring buffer at (count & 0x1ff) * 2,
 * increments the queue counter, signals the semaphore, and returns priority.
 * Otherwise returns -1.
 */
s32 iRotateThreadReadyQueue(s32 priority) {
    register s32 s0_prio = priority;

    if ((u32)s0_prio < 0x80) {
        if (D_001DBF68 != 0) {
            u32 idx = D_001F6B98.count & 0x1ff;
            u8 *entry = &D_001F6B98.buffer[idx * 2];

            D_001F6B98.count = idx + 1;
            entry[0] = 1;
            entry[1] = (u8)s0_prio;
            iSignalSema(D_001F6B90);
            return s0_prio;
        }
    }
    return -1;
}
