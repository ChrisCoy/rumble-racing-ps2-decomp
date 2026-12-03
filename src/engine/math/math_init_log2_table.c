#include "ps2types.h"

extern f32 logf(f32 x);
extern f32 *D_00000940; /* 1024-entry log2(1 + i/1024) LUT */

/* Populates the 1024-entry log2(1 + i/1024) lookup table at D_00000940. */
void math_init_log2_table(void)
{
    f32 *table = D_00000940;
    u32 i;
    u32 mantissa_step = 0;

    for (i = 0; i < 0x400; i++) {
        union {
            u32 u;
            f32 f;
        } val;
        val.u = mantissa_step | 0x3f800000;
        table[i] = logf(val.f) * 1.44269502f; /* log2(e) = 0x3fb8aa3b */
        mantissa_step += 0x2000;
    }
}
