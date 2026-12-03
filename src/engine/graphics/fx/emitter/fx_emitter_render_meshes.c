/* @orig func_00133DA0 0x00133DA0 */
#include "ps2types.h"

extern void camera_set_model_matrix(void *arg0, const f32 *a1); /* func_00154E30 */
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, f32 *mat_out); /* func_00121780 */
extern void render_draw_o3d_mesh(void *model, void *cam, f32 *mat); /* func_0016A910 */

void fx_emitter_render_meshes(void *arg0) {
    u8 *s0 = (u8 *)arg0;
    u32 flags = *(u32 *)(s0 + 0x0c);
    f32 m128[16] __attribute__((aligned(16)));
    s32 idx, i;

    if ((flags & 0x01008000u) != 0 || *(s32 *)(s0 + 0x178) <= 0) {
        return;
    }

    if (flags & 0x00020000u) {
        u8 *parent = *(u8 **)(s0 + 0x160);
        if (parent != NULL) {
            if (flags & 0x00080000u) {
                ps2_vmul_mat4x4(m128, (const f32 *)parent, (const f32 *)(s0 + 0x120));
            } else if (flags & 0x00040000u) {
                const f32 *p30 = (const f32 *)(parent + 0x30);
                const f32 *s150 = (const f32 *)(s0 + 0x150);
                ((u128 *)m128)[0] = ((const u128 *)(s0 + 0x120))[0];
                ((u128 *)m128)[1] = ((const u128 *)(s0 + 0x120))[1];
                ((u128 *)m128)[2] = ((const u128 *)(s0 + 0x120))[2];
                m128[12] = p30[0] + s150[0];
                m128[13] = p30[1] + s150[1];
                m128[14] = p30[2] + s150[2];
                m128[15] = 1.0f;
            } else {
                for (i = 0; i < 4; i++) ((u128 *)m128)[i] = ((const u128 *)(s0 + 0x120))[i];
            }
        } else {
            for (i = 0; i < 4; i++) ((u128 *)m128)[i] = ((const u128 *)(s0 + 0x120))[i];
        }
        camera_set_model_matrix(NULL, m128);
    } else {
        camera_set_model_matrix(NULL, NULL);
    }

    idx = *(s32 *)(s0 + 0x170);
    for (i = 0; i < *(s32 *)(s0 + 0x178); i++) {
        u8 *s3 = *(u8 **)(s0 + 0x184) + idx * 192;
        if ((*(u32 *)(s3 + 0x34) & 0x04000000u) == 0) {
            f32 m192[16] __attribute__((aligned(16)));
            math_euler_to_matrix(*(f32 *)(s3 + 0x60), *(f32 *)(s3 + 0x64), *(f32 *)(s3 + 0x68), m192);
            *(u128 *)(m192 + 12) = *(const u128 *)s3;

            if (*(u32 *)(s0 + 0x0c) & 0x4000u) {
                const u8 *s5 = *(const u8 **)(s3 + 0x80);
                f32 vx = -(*(const f32 *)(s5 + 0x30));
                f32 vy = -(*(const f32 *)(s5 + 0x34));
                f32 vz = -(*(const f32 *)(s5 + 0x38));
                f32 vw = *(const f32 *)(s5 + 0x3c);
                f32 rx = m192[0] * vx + m192[4] * vy + m192[8]  * vz + m192[12] * vw;
                f32 ry = m192[1] * vx + m192[5] * vy + m192[9]  * vz + m192[13] * vw;
                f32 rz = m192[2] * vx + m192[6] * vy + m192[10] * vz + m192[14] * vw;
                f32 rw = m192[3] * vx + m192[7] * vy + m192[11] * vz + m192[15] * vw;
                m192[12] = rx; m192[13] = ry; m192[14] = rz; m192[15] = rw;
            }

            if (*(u32 *)(s0 + 0x0c) & 0x00020000u) {
                f32 m256[16] __attribute__((aligned(16)));
                ps2_vmul_mat4x4(m256, m128, m192);
                render_draw_o3d_mesh(*(void **)(s3 + 0x80), (void *)GP32(0x3b0), m256);
            } else {
                render_draw_o3d_mesh(*(void **)(s3 + 0x80), (void *)GP32(0x3b0), m192);
            }
        }
        idx++;
        if (idx >= *(s32 *)(s0 + 0x174)) {
            idx = 0;
        }
    }
}
