/* @orig func_0012D2A0 0x0012D2A0 */
#include "ps2types.h"
#include "game/camera.h"

extern f32 floorf(f32 x); /* func_00115D48 */

/**
 * render_build_draw_constants - fill the per-draw constant block that is uploaded to VU1.
 *
 *   part        object whose +0x10 pointer leads to 4 bytes (+68..+71) that become the integer vector at out_consts +0x10; may be NULL
 *   camera      Camera object, its eye_pos (+0x2F0) is the world-space eye position
 *   matrix      4x4 model matrix or NULL (then the identity-like block at gp-32720 is used)
 *   flags       bit 0x40 = scroll texture with matrix translation (u = frac(0.5 + 0.08 * m[12]), v with m[14]),
 *               bit 4 / 8 = add half a texel period to u / v
 *   out_rows    receives three matrix rows with Y and Z columns swapped (model axes for VU1)
 *   out_consts  +0x0C = 2.0, +0x20 = (u, v, 0, 1) texture offset, +0x30 = inverse(matrix) * eye_pos
 * Callers: 00160E40, 00168580, 0016E1B0.
 * @orig func_0012D2A0
 */
void render_build_draw_constants(void *part_arg, Camera *camera, void *matrix_arg, u32 flags_arg, void *out_rows_arg, void *out_consts_arg) {
    u8 *part = (u8 *)part_arg;
    u8 *matrix = (u8 *)matrix_arg;
    u32 flags = flags_arg;
    u8 *out_rows = (u8 *)out_rows_arg;
    u8 *out_consts = (u8 *)out_consts_arg;

    if (matrix != NULL) {
        const f32 *src = (const f32 *)matrix;
        f32 *dst = (f32 *)out_rows;
        f32 inv[16];
        const f32 *v = (const f32 *)&camera->eye_pos;
        f32 *out30 = (f32 *)(out_consts + 0x30);
        s32 i;

        for (i = 0; i < 3; i++) {
            ((u128 *)out_rows)[i] = ((const u128 *)matrix)[i];
        }
        dst[1] = src[2];  dst[2]  = src[1];
        dst[5] = src[6];  dst[6]  = src[5];
        dst[9] = src[10]; dst[10] = src[9];

        ps2_vinv_mat4x4(inv, src);

        out30[0] = inv[0] * v[0] + inv[4] * v[1] + inv[8]  * v[2] + inv[12] * v[3];
        out30[1] = inv[1] * v[0] + inv[5] * v[1] + inv[9]  * v[2] + inv[13] * v[3];
        out30[2] = inv[2] * v[0] + inv[6] * v[1] + inv[10] * v[2] + inv[14] * v[3];
        out30[3] = inv[3] * v[0] + inv[7] * v[1] + inv[11] * v[2] + inv[15] * v[3];

        if (flags & 0x40u) {
            f32 u = 0.5f + 0.08f * src[12];
            f32 vv;
            if (flags & 4u) u += 0.5f;
            u -= floorf(u);

            vv = 0.5f + 0.08f * src[14];
            if (flags & 8u) vv += 0.5f;
            vv -= floorf(vv);

            *(f32 *)(out_consts + 0x20) = u;
            *(f32 *)(out_consts + 0x24) = vv;
            *(u32 *)(out_consts + 0x28) = 0;
            *(f32 *)(out_consts + 0x2c) = 1.0f;
        } else {
            *(f32 *)(out_consts + 0x20) = 0.5f;
            *(f32 *)(out_consts + 0x24) = 0.5f;
            *(u32 *)(out_consts + 0x28) = 0;
            *(f32 *)(out_consts + 0x2c) = 1.0f;
        }
    } else {
        const u8 *g = (const u8 *)(ps2_gp - 32720);
        const f32 *src = (const f32 *)g;
        f32 *dst = (f32 *)out_rows;
        s32 i;

        for (i = 0; i < 3; i++) {
            ((u128 *)out_rows)[i] = ((const u128 *)g)[i];
        }
        dst[1] = src[2];  dst[2]  = src[1];
        dst[5] = src[6];  dst[6]  = src[5];
        dst[9] = src[10]; dst[10] = src[9];

        *(u128 *)(out_consts + 0x30) = *(u128 *)&camera->eye_pos;
        *(f32 *)(out_consts + 0x20) = 0.5f;
        *(f32 *)(out_consts + 0x24) = 0.5f;
        *(u32 *)(out_consts + 0x28) = 0;
        *(f32 *)(out_consts + 0x2c) = 1.0f;
    }

    *(f32 *)(out_consts + 0x0c) = 2.0f;
    if (part != NULL) {
        const u8 *p = *(const u8 **)(part + 0x10);
        *(u32 *)(out_consts + 0x10) = p[68];
        *(u32 *)(out_consts + 0x14) = p[69];
        *(u32 *)(out_consts + 0x18) = p[70];
        *(u32 *)(out_consts + 0x1c) = p[71];
    }
}
