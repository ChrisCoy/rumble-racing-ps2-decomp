/* @orig func_00164170 0x00164170 */
#include "ps2types.h"

extern void heap_sys_free(u32 ptr); /* func_001202D0 */

extern u32 D_001F2040; /* atan LUT [0, 1) */
extern u32 D_001F203C; /* atan LUT [1, 3) */
extern u32 D_001F2038; /* atan LUT [3, 50) */
extern u32 D_001F2034; /* atan LUT [50, 1000) */
extern u32 D_001F2044; /* 16384-entry sine LUT */

/**
 * math_free_trig_tables - free the 4 piecewise atan lookup tables and the sine lookup table.
 *
 * Caller: func_001215B0.
 * @orig func_00164170
 */
void math_free_trig_tables(void) {
    heap_sys_free(D_001F2040);
    heap_sys_free(D_001F203C);
    heap_sys_free(D_001F2038);
    heap_sys_free(D_001F2034);
    heap_sys_free(D_001F2044);
}
