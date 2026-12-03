/* @orig func_001346D0 0x001346D0 */
#include "ps2types.h"

/*
 * func_001346D0:
 * Iterates through a linked list of objects starting from a global pointer.
 * Filters objects by flag, checks visibility / cell bitmask against param_2,
 * transforms object vector via VU0 / COP2 matrix multiply, performs culling test
 * via func_0012D0C0, computes depth / sorting key, and appends visible objects
 * into a list / array (max 500 entries) in param_1.
 */

extern s32 frustum_test_sphere(f32 *pos, u8 *boxData, u32 axisIndex, f32 radius); /* func_0012D0C0 */
extern void *D_001F0F10;

void fx_emitters_cull_visible(u8 *param_1, u8 **param_2)
{
    u8 *node;

    for (node = (u8 *)D_001F0F10; node != NULL; node = *(u8 **)node) {
        u32 flags = *(u32 *)(node + 0x28);
        if ((flags & 4) == 0) {
            u8 *obj = *(u8 **)(node + 4);
            u8 *sub = *(u8 **)(obj + 0x110);
            u8 *ctx = *param_2;
            s32 visible = 0;
            f32 depth;

            if (sub == NULL || ((*(u8 *)((u8 *)param_2 + (u32)sub[0xa] * 8 + 8) & 2) != 0)) {
                /*
                 * COP2 / VU0 matrix transform:
                 * lqc2 vf1, 0x180(ctx)
                 * lqc2 vf2, 0x190(ctx)
                 * lqc2 vf3, 0x1a0(ctx)
                 * lqc2 vf4, 0x1b0(ctx)
                 * lqc2 vf9, 0x0e0(obj)
                 * vmulaw.xyzw  ACC, vf4, vf9w
                 * vmaddax.xyzw ACC, vf1, vf9x
                 * vmadday.xyzw ACC, vf2, vf9y
                 * vmaddz.xyzw  vf10, vf3, vf9z
                 * sqc2 vf10, 0x50(sp)
                 */
                f32 vec[4];
                f32 *m0 = (f32 *)(ctx + 0x180);
                f32 *m1 = (f32 *)(ctx + 0x190);
                f32 *m2 = (f32 *)(ctx + 0x1a0);
                f32 *m3 = (f32 *)(ctx + 0x1b0);
                f32 *v = (f32 *)(obj + 0xe0);

                vec[0] = m0[0] * v[0] + m1[0] * v[1] + m2[0] * v[2] + m3[0] * v[3];
                vec[1] = m0[1] * v[0] + m1[1] * v[1] + m2[1] * v[2] + m3[1] * v[3];
                vec[2] = m0[2] * v[0] + m1[2] * v[1] + m2[2] * v[2] + m3[2] * v[3];
                vec[3] = m0[3] * v[0] + m1[3] * v[1] + m2[3] * v[2] + m3[3] * v[3];

                f32 radius = *(f32 *)(obj + 0xd4);
                if (frustum_test_sphere(vec, ctx, 0, radius) != 1) {
                    depth = vec[2] - *(f32 *)(obj + 0xd8);
                    visible = 1;
                }
            }

            if (visible) {
                s32 count = *(s32 *)(param_1 + 0x1770);
                if (count < 500) {
                    u8 *entry = param_1 + count * 8;
                    *(u8 **)entry = obj;
                    *(f32 *)(entry + 4) = depth;
                    *(u8 **)(param_1 + 0xfa0 + count * 4) = entry;
                    *(s32 *)(param_1 + 0x1770) = count + 1;
                }
            }
        }
    }
}
