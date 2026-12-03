/* @orig func_00127510 0x00127510 */
#include "ps2types.h"

extern u32 *D_001F0188; /* actor spawner list ({count, spawners[128]}) */
extern void *heap_alloc(s32 size, s32 type, s32 align);

/* Allocates the 0x204-byte actor spawner list and resets its count to 0. */
void spawner_sys_init(void) {
    D_001F0188 = (u32 *)heap_alloc(0x204, 2, 0x10);
    *D_001F0188 = 0;
}
