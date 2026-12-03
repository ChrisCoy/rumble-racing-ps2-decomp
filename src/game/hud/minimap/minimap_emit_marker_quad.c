/* @orig func_001C94B0 0x001C94B0 */
#include "ps2types.h"

/*
 * func_001C94B0
 *
 * Emits vertex and color data for quad/billboard elements based on input positions
 * and global transformation / camera parameters.
 *
 * Parameters:
 *   $f12: size / half-extent (param_1)
 *   $t0:  input position vector pointer (vec3/vec4: x=0, y=4, z=8)
 *   $a0:  unused (callers pass a value, the original never reads it)
 *   $a1:  pointer to vertex buffer pointer (updated by +0x20 twice)
 *   $a2:  pointer to color/attribute buffer pointer (updated by +0x10 four times)
 *   $a3:  pointer to normal/uv buffer pointer (updated by +0x20 twice)
 *   $t1:  pointer to 128-bit colour copied twice into the colour buffer
 *   $t2 (via gp): global context structure at offset -0x3d00($gp) -> D_001ED9F0
 */

extern u8 *D_001ED9F0;

s32 minimap_emit_marker_quad(f32 size, void *unused_a0, f32 **p_vtx, u32 **p_col, u32 **p_norm, f32 *in_pos, u128 *p_col_in) {
    u8 *ctx = D_001ED9F0;
    f32 f660 = *(f32 *)(ctx + 0x660);
    f32 f664 = *(f32 *)(ctx + 0x664);
    f32 f668 = *(f32 *)(ctx + 0x668);
    f32 f678 = *(f32 *)(ctx + 0x678);
    f32 f6a0 = *(f32 *)(ctx + 0x6a0);
    f32 f6a4 = *(f32 *)(ctx + 0x6a4);

    f32 half_size = size * 0.5f;

    f32 x_diff = in_pos[0] - f660;
    f32 x_proj = (1.0f - f6a0 * 6.0e-5f * 2.0f) * (f6a0 * 6.0e-5f + f6a4 * x_diff);

    f32 z_diff = in_pos[2] - f668;
    f32 z_adj = f6a0 - (f678 - f668);
    f32 y_val = z_diff + z_adj;
    f32 y_proj = (1.0f - f6a0 * 6.0e-5f * 2.0f) * (f6a0 * 6.0e-5f + f6a4 * y_val);

    f32 y_diff = in_pos[1] - f664;
    f32 z_proj = 0.01f * (f6a4 * y_diff);

    f32 *vtx = *p_vtx;
    u32 *norm = *p_norm;

    if (vtx != (f32 *)0) {
        vtx[0] = (x_proj + 0.01f) - half_size;
        vtx[1] = (y_proj + 0.01f) - half_size;
        vtx[2] = 1.0f;
        vtx[3] = 1.0f;
        vtx[4] = (x_proj + 0.01f) + half_size;
        vtx[5] = (y_proj + 0.01f) + half_size;
        vtx[6] = 1.0f;
        vtx[7] = 1.0f;
    }

    if (norm != (u32 *)0) {
        norm[0] = 0;
        norm[1] = 0;
        norm[2] = 0;
        norm[3] = 0x3f800000;
        norm[4] = 0x3f800000;
        norm[5] = 0x3f800000;
        norm[6] = 0;
        norm[7] = 0x3f800000;
    }

    *p_vtx = (f32 *)((u8 *)*p_vtx + 0x20);
    *p_norm = (u32 *)((u8 *)*p_norm + 0x20);

    u32 *col = *p_col;
    col[0] = 0;
    col[1] = 0;
    col[2] = 0;
    col[3] = 0x3ecccccd;
    *p_col = (u32 *)((u8 *)col + 0x10);

    col = *p_col;
    col[0] = 0;
    col[1] = 0;
    col[2] = 0;
    col[3] = 0x3ecccccd;
    *p_col = (u32 *)((u8 *)col + 0x10);

    vtx = *p_vtx;
    norm = *p_norm;

    if (vtx != (f32 *)0) {
        vtx[0] = x_proj - half_size;
        vtx[1] = y_proj - half_size;
        vtx[2] = 1.0f;
        vtx[3] = 1.0f;
        vtx[4] = x_proj + half_size;
        vtx[5] = y_proj + half_size;
        vtx[6] = 1.0f;
        vtx[7] = 1.0f;
    }

    if (norm != (u32 *)0) {
        norm[0] = 0;
        norm[1] = 0;
        norm[2] = 0;
        norm[3] = 0x3f800000;
        norm[4] = 0x3f800000;
        norm[5] = 0x3f800000;
        norm[6] = 0;
        norm[7] = 0x3f800000;
    }

    *p_vtx = (f32 *)((u8 *)*p_vtx + 0x20);
    *p_norm = (u32 *)((u8 *)*p_norm + 0x20);

    /* 128-bit vector copy for color entries using 128-bit MMI load/store */
    *(u128 *)*p_col = *p_col_in;
    *p_col = (u32 *)((u8 *)*p_col + 0x10);

    *(u128 *)*p_col = *p_col_in;
    *p_col = (u32 *)((u8 *)*p_col + 0x10);

    return 2;
}
