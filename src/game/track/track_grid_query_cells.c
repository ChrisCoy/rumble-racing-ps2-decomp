/* @orig func_001624A0 0x001624A0 */
#include "ps2types.h"

/**
 * track_grid_query_cells - collect non-zero track collision grid cells within `radius` of `pos`.
 *
 * Clamps the XZ AABB to [0, width-1] x [0, height-1] in D_001F1EBC->grid and writes non-zero
 * cell pointers to `out_buf`. Returns the number of cells written (`maxCount` is unused).
 * 2 callers (func_001B4EA0, func_001CE6E0).
 * @orig func_001624A0
 */

struct GridMap {
    u8 pad0[0x10];
    u16 width;       /* 0x10 */
    u16 height;      /* 0x12 */
    u8 pad1[0xc];    /* 0x14 */
    f32 origin_x;    /* 0x20 */
    u8 pad2[0x4];    /* 0x24 */
    f32 origin_z;    /* 0x28 */
    u8 pad3[0x24];   /* 0x2C */
    void *cells[];   /* 0x50 */
};

struct GlobalContext {
    u8 pad0[0xc];
    struct GridMap *grid; /* 0x0C */
};

extern struct GlobalContext *D_001F1EBC;

/* $a1 (maxCount, buffer capacity) is passed by callers but never read by the original. Returns the number of cells written. */
s32 track_grid_query_cells(void **out_buf, f32 radius, s32 maxCount, f32 *pos) {
    (void)maxCount;
    struct GridMap *grid = D_001F1EBC->grid;
    f32 rel_x = pos[0] - grid->origin_x;
    f32 rel_z = pos[2] - grid->origin_z;

    s32 max_x = (s32)(rel_x + radius);
    if (max_x < 0) {
        max_x = 0;
    } else {
        s32 limit_x = (s32)grid->width - 1;
        if (limit_x < max_x) {
            max_x = limit_x;
        }
    }

    s32 max_z = (s32)(rel_z + radius);
    if (max_z < 0) {
        max_z = 0;
    } else {
        s32 limit_z = (s32)grid->height - 1;
        if (limit_z < max_z) {
            max_z = limit_z;
        }
    }

    s32 min_x = (s32)(rel_x - radius);
    if (min_x < 0) {
        min_x = 0;
    } else {
        s32 limit_x = (s32)grid->width - 1;
        if (limit_x < min_x) {
            min_x = limit_x;
        }
    }

    s32 min_z = (s32)(rel_z - radius);
    if (min_z < 0) {
        min_z = 0;
    } else {
        s32 limit_z = (s32)grid->height - 1;
        if (limit_z < min_z) {
            min_z = limit_z;
        }
    }

    u32 width = grid->width;
    s32 span_x = (max_x - min_x) + 1;
    s32 count = 0;

    void **cell_ptr = &grid->cells[min_z * width + min_x];
    u32 stride = width - span_x;

    for (s32 z = 0; z < (max_z - min_z) + 1; z++) {
        for (s32 x = 0; x < span_x; x++) {
            void *cell = *cell_ptr;
            if (cell != NULL) {
                out_buf[count++] = cell;
            }
            cell_ptr++;
        }
        cell_ptr += stride;
    }
    return count;
}
