/* @orig func_00162E20 0x00162E20 */
#include "ps2types.h"

/*
 * func_00162E20
 *
 * Raycast / 2D grid traversal (DDA / Bresenham-like) over a tile/cell map to find collisions.
 * Checks line segments from start (param_1) to end (param_2).
 * Invokes func_00162BE0 on candidate line segments or objects in the traversed cells.
 * If hit and param_3 (normal / result vector) is non-NULL, computes normalized perpendicular vector.
 */

extern void *D_000007CC;
extern s32 track_wall_intersect_edge(void *edge, void *vertices, void *p0, void *p1); /* func_00162BE0 */

typedef struct GridHeader {
    u8 pad0[0x10];
    u16 width;
    u8 pad1[0xe];
    f32 origin_x;
    u8 pad2[0x4];
    f32 origin_z;
    u8 pad3[0x14];
    void *vertex_data;
    u8 pad4[0x8];
    void *edge_data;
    u8 pad5[0x0];
    void *cells[1];
} GridHeader;

typedef struct EdgeIndices {
    u16 v0;
    u16 v1;
} EdgeIndices;

typedef struct CellData {
    u8 skip_count;
    u8 edge_count;
    u16 edges[1];
} CellData;

void *track_raycast_walls(f32 *p0, f32 *p1, f32 *out_normal) {
    GridHeader *grid = *(GridHeader **)((u8 *)D_000007CC + 0xc);
    void *vertices = grid->vertex_data;
    void *edge_base = grid->edge_data;
    f32 org_x = grid->origin_x;
    f32 org_z = grid->origin_z;

    f32 sx = p0[0] - org_x;
    f32 ex = p1[0] - org_x;
    f32 sz = p0[2] - org_z;
    f32 ez = p1[2] - org_z;

    s32 cell_sx = (s32)sx;
    s32 cell_sz = (s32)sz;
    s32 cell_ex = (s32)ex;
    s32 cell_ez = (s32)ez;

    s32 diff_x = cell_ex - cell_sx;
    s32 diff_z = cell_ez - cell_sz;

    s32 abs_x = (diff_x ^ (diff_x >> 31)) - (diff_x >> 31);
    s32 abs_z = (diff_z ^ (diff_z >> 31)) - (diff_z >> 31);

    s32 steps = abs_x + abs_z;

    f32 frac_x = sx - (f32)(s32)sx;
    f32 frac_z = sz - (f32)(s32)sz;
    s32 step_z = (s32)(s16)grid->width;
    s32 step_x = 1;
    f32 delta_x = ex - sx;
    f32 delta_z = ez - sz;
    f32 err;

    if (steps != 0) {
        if (delta_x < 0.0f) {
            step_x = -1;
            frac_x = 1.0f - frac_x;
            delta_x = -delta_x;
        }

        if (delta_z < 0.0f) {
            delta_z = -delta_z;
            frac_z = 1.0f - frac_z;
            step_z = -step_z;
        }

        err = (1.0f - frac_x) * delta_z - (1.0f - frac_z) * delta_x;
    }

    void **cell_ptr = &grid->cells[cell_sx + cell_sz * grid->width];

    while (steps >= 0) {
        steps--;
        CellData *cell = (CellData *)*cell_ptr;

        if (cell != NULL) {
            s32 count = cell->edge_count;
            u16 *edge_idx_ptr = (u16 *)((u8 *)cell + (cell->skip_count * 2) + 2);

            while (count > 0) {
                u16 edge_idx = *edge_idx_ptr++;
                count--;

                void *edge_ptr = (u8 *)edge_base + (edge_idx * 8);
                s32 hit = track_wall_intersect_edge(edge_ptr, vertices, p0, p1);

                if (hit != 0) {
                    if (out_normal == NULL) {
                        return edge_ptr;
                    }

                    EdgeIndices *e = (EdgeIndices *)edge_ptr;
                    f32 *v0 = (f32 *)((u8 *)vertices + e->v0 * 0x10);
                    f32 *v1 = (f32 *)((u8 *)vertices + e->v1 * 0x10);

                    f32 nx = v1[2] - v0[2];
                    f32 nz = v0[0] - v1[0];

                    f32 len_sq = nx * nx + nz * nz;
                    /* original: vrsqrt (round-toward-zero divide), not 1/sqrt */
                    f32 inv_len = ps2_rsqrt_div_rz(1.0f, len_sq);

                    out_normal[0] = nx * inv_len;
                    out_normal[1] = 0.0f;
                    out_normal[2] = nz * inv_len;
                    out_normal[3] = 0.0f;

                    return edge_ptr;
                }
            }
        }

        if (err > 0.0f) {
            err -= delta_x;
            cell_ptr += step_z;
        } else {
            err += delta_z;
            cell_ptr += step_x;
        }
    }

    return NULL;
}
