#include "ps2types.h"

extern void *heap_sys_alloc(u32 size, u32 alignment); /* func_001201F0 */
extern f32 sinf(f32 x);
extern f32 atanf(f32 x);
extern void math_init_log2_table(void);               /* func_00163F00 */

extern f32 *D_00000954;  /* 16384-entry sinf LUT over [0, 2*pi) */
extern f32 *D_00000950;  /* 16384-entry atanf LUT over [0, 1) */
extern f32 *D_0000094C;  /* 16384-entry atanf LUT over [1, 4) */
extern f32 *D_00000948;  /* 16384-entry atanf LUT over [3, 53) */
extern f32 *D_00000944;  /* 16384-entry atanf LUT over [50, 1050) */
extern void *D_00000940; /* 1024-entry log2 LUT */

/*
 * Allocates and populates the precomputed sinf (16384), piecewise atanf (4 x 16384),
 * and log2 (1024) lookup tables (freed by math_free_trig_tables).
 */
void math_init_trig_tables(void)
{
    s32 i;

    D_00000954 = (f32 *)heap_sys_alloc(0x10000, 0x10);
    D_00000950 = (f32 *)heap_sys_alloc(0x10000, 0x10);
    D_0000094C = (f32 *)heap_sys_alloc(0x10000, 0x10);
    D_00000948 = (f32 *)heap_sys_alloc(0x10000, 0x10);
    D_00000944 = (f32 *)heap_sys_alloc(0x10000, 0x10);
    D_00000940 = heap_sys_alloc(0x1000, 0x10);

    /* 2*pi / 16384 = 0.0003834952f (0x39c90fdb) */
    for (i = 0; i < 0x4000; i++) {
        D_00000954[i] = sinf((f32)i * 0.0003834952f);
    }

    /* 1.0f / 16384.0f = 6.1035156e-5f (0x38800000) */
    for (i = 0; i < 0x4000; i++) {
        D_00000950[i] = atanf((f32)i * 6.1035156e-5f);
    }

    /* 3.0f / 16384.0f = 0.00018310547f (0x39400000) */
    for (i = 0; i < 0x4000; i++) {
        D_0000094C[i] = atanf(1.0f + (f32)i * 0.00018310547f);
    }

    /* 50.0f / 16384.0f = 0.0030517578f (0x3b480000) */
    for (i = 0; i < 0x4000; i++) {
        D_00000948[i] = atanf(3.0f + (f32)i * 0.0030517578f);
    }

    /* 1000.0f / 16384.0f = 0.061035156f (0x3d7a0000) */
    for (i = 0; i < 0x4000; i++) {
        D_00000944[i] = atanf(50.0f + (f32)i * 0.061035156f);
    }

    math_init_log2_table();
}
