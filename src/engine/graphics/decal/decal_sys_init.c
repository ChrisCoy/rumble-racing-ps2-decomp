/* @orig func_001CFE40 0x001CFE40 */
#include "ps2types.h"

extern u32 *D_001EDB2C; /* 251 sector buckets + pool_head at [0xFB] */

/* Clears all 251 decal sector bucket heads and the global pool list head. */
void decal_sys_init(void) {
    s32 i;
    u32 *bucket = D_001EDB2C;

    for (i = 0; i < 0xFA; i += 2) {
        *bucket++ = 0;
        *bucket++ = 0;
    }
    for (; i < 0xFB; i++) {
        *bucket++ = 0;
    }
    D_001EDB2C[0xFB] = 0;
}
