/* @orig func_001D2A90 0x001D2A90 */
#include "ps2types.h"

extern void hud_powerup_a_enqueue_slide(f32 x0, f32 y0, f32 x1, f32 y1, void *obj, u32 param); /* func_001D2A50 */

struct LayoutTableEntry {
    f32 origin_x;      /* 0x00 */
    f32 origin_y;      /* 0x04 */
    f32 step_x;        /* 0x08 */
    f32 step_y;        /* 0x0C */
    f32 cols;          /* 0x10 */
    f32 row_step_x;    /* 0x14 */
    f32 row_step_y;    /* 0x18 */
    u8 pad[0xbc - 0x1c];
    f32 scale;         /* 0xBC */
};

/*
 * func_001D2A90
 *
 * Interpolates/calculates coordinate pairs for a grid/layout based on
 * index/divisions, invokes func_001D2A50, and shifts coordinate/tracking data.
 */
void hud_powerup_a_remove_and_shift(u8 *obj, s32 index)
{
    s32 limit;
    s32 offset;

    offset = index * 8;

    while (1) {
        limit = *(s32 *)(obj + 0xC3C) - 1;
        if (index >= limit) {
            break;
        }

        {
            u32 entry_idx = *(u8 *)(obj + 0xC46);
            struct LayoutTableEntry *entry = (struct LayoutTableEntry *)(&GP8(-0x3b90) + (entry_idx << 8));

            s32 next_idx = index + 1;
            s32 cols = (s32)entry->cols;

            s32 next_row = next_idx / cols;
            s32 next_col = next_idx % cols;

            s32 cur_row = index / cols;
            s32 cur_col = index % cols;

            f32 f_next_row = (f32)next_row;
            f32 f_next_col = (f32)next_col;
            f32 f_cur_row = (f32)cur_row;
            f32 f_cur_col = (f32)cur_col;

            f32 scale = entry->scale;

            f32 x0 = entry->origin_x + scale * (f_next_col * entry->step_x + f_next_row * entry->row_step_x);
            f32 y0 = entry->origin_y + scale * (f_next_col * entry->step_y + f_next_row * entry->row_step_y);
            f32 x1 = entry->origin_x + scale * (f_cur_col * entry->step_x + f_cur_row * entry->row_step_x);
            f32 y1 = entry->origin_y + scale * (f_cur_col * entry->step_y + f_cur_row * entry->row_step_y);

            u32 extra_param = *(u32 *)(obj + offset + 0xBBC);

            hud_powerup_a_enqueue_slide(x0, y0, x1, y1, obj, extra_param);
        }

        *(f32 *)(obj + offset + 0xBB0) = *(f32 *)(obj + offset + 0xBB8);
        *(f32 *)(obj + offset + 0xBB4) = *(f32 *)(obj + offset + 0xBBC);

        index++;
        offset += 8;
    }

    *(s32 *)(obj + 0xC3C) = limit;
}
