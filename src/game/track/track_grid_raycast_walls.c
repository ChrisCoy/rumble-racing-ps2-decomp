/* @orig func_00163120 0x00163120 */
#include "ps2types.h"

/* Forward declaration of external functions */
extern s32 track_wall_intersect_edge(void *edge, void *vertices, void *p0, void *p1); /* func_00162BE0 */

/* External data / globals */
extern void *D_001F1EBC;

/*
 * func_00163120:
 * Raycasts / traverses a 2D spatial grid (DDA line traversal algorithm)
 * between two points (param_1 and param_2) on the XZ plane. Tests candidate
 * objects in grid cells via func_00162BE0, collecting up to 2 hits in param_3.
 * Optionally calculates and normalizes hit normal vectors into param_4 (VU0 macro ops).
 */
s32 track_grid_raycast_walls(f32 *param_1, f32 *param_2, void **param_3, f32 *param_4)
{
    u8 *grid_base;
    void *t2_vertex_base;
    f32 diff_x1, diff_z1;
    f32 diff_x2, diff_z2;
    s32 cell_dx, cell_dz;
    s32 abs_dx, abs_dz;
    s32 steps_remaining;
    f32 frac_x, frac_z;
    s32 stride_y;
    s32 step_x;
    f32 delta_x, delta_z;
    f32 err = 0.0f;
    s32 count;
    u8 *cell_ptr;
    u8 *t0_elem_base;

    /* Read grid info pointer from global */
    grid_base = *(u8 **)((u8 *)D_001F1EBC + 0xc);
    t2_vertex_base = *(void **)(grid_base + 0x40);

    /* Compute offset from grid origin */
    diff_x1 = param_1[0] - *(f32 *)(grid_base + 0x20);
    diff_z1 = param_1[2] - *(f32 *)(grid_base + 0x28);
    diff_x2 = param_2[0] - *(f32 *)(grid_base + 0x20);
    diff_z2 = param_2[2] - *(f32 *)(grid_base + 0x28);

    cell_dx = (s32)diff_x2 - (s32)diff_x1;
    cell_dz = (s32)diff_z2 - (s32)diff_z1;

    abs_dx = (cell_dx < 0) ? -cell_dx : cell_dx;
    abs_dz = (cell_dz < 0) ? -cell_dz : cell_dz;
    steps_remaining = abs_dx + abs_dz;

    if (steps_remaining != 0) {
        frac_x = diff_x1 - (f32)(s32)diff_x1;
        frac_z = diff_z1 - (f32)(s32)diff_z1;
        stride_y = *(u16 *)(grid_base + 0x10);
        step_x = 1;
        delta_x = diff_x2 - diff_x1;
        delta_z = diff_z2 - diff_z1;

        if (delta_x < 0.0f) {
            step_x = -1;
            frac_x = 1.0f - frac_x;
            delta_x = -delta_x;
        }

        if (delta_z < 0.0f) {
            delta_z = -delta_z;
            frac_z = 1.0f - frac_z;
            stride_y = -(s32)*(u16 *)(grid_base + 0x10);
        }

        err = (1.0f - frac_x) * delta_z - (1.0f - frac_z) * delta_x;
    }

    t0_elem_base = *(u8 **)(grid_base + 0x4c);
    count = 0;

    cell_ptr = grid_base + 0x50 + (((s32)diff_x1 + (u32)*(u16 *)(grid_base + 0x10) * (s32)diff_z1) * 4);

    while (steps_remaining >= 0) {
        u8 *list_hdr = *(u8 **)cell_ptr;
        steps_remaining--;

        if (list_hdr != NULL) {
            u8 num_items = list_hdr[1];
            u16 *indices = (u16 *)(list_hdr + (u32)list_hdr[0] * 2 + 2);

            while (num_items > 0) {
                void *elem = t0_elem_base + (u32)(*indices) * 8;
                indices++;
                num_items--;

                if (track_wall_intersect_edge(elem, t2_vertex_base, param_1, param_2) != 0) {
                    if (count == 0 || param_3[0] != elem) {
                        if (param_4 != NULL) {
                            f32 *out_norm = (f32 *)((u8 *)param_4 + count * 16);
                            u16 *idx_pair = (u16 *)elem;
                            f32 *v0 = (f32 *)((u8 *)t2_vertex_base + (u32)idx_pair[0] * 16);
                            f32 *v1 = (f32 *)((u8 *)t2_vertex_base + (u32)idx_pair[1] * 16);
                            f32 mag_sq, inv_mag;

                            out_norm[0] = v1[2] - v0[2];
                            out_norm[1] = 0.0f;
                            out_norm[2] = v0[0] - v1[0];
                            out_norm[3] = 0.0f;

                            /* Vector normalization using VU0 / FPU operations */
                            mag_sq = out_norm[0] * out_norm[0] + out_norm[2] * out_norm[2];
                            if (mag_sq > 0.0f) {
                                f32 inv = 1.0f / sqrtf(mag_sq);
                                out_norm[0] *= inv;
                                out_norm[2] *= inv;
                            }
                        }

                        param_3[count] = elem;
                        count++;
                        if (count == 2) {
                            return 2;
                        }
                    }
                }
            }
        }

        if (err <= 0.0f) {
            err += delta_z;
            cell_ptr += step_x * 4;
        } else {
            err -= delta_x;
            cell_ptr += stride_y * 4;
        }
    }

    return count;
}
