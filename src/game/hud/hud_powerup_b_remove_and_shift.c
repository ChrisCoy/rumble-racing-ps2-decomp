/* @orig func_001D2BF0 0x001D2BF0 */
#include "ps2types.h"

extern void hud_widget_stop_blink_copy(void *ptr); /* func_001D01E0 */
extern void hud_powerup_b_enqueue_slide(f32 f12, f32 f13, f32 f14, f32 f15, void *obj, u32 val); /* func_001D2A70 */

struct LayoutInfo {
    /* 0x00 */ u8 pad00[0x1c];
    /* 0x1c */ f32 base_x;
    /* 0x20 */ f32 base_y;
    /* 0x24 */ f32 step1_x;
    /* 0x28 */ f32 step1_y;
    /* 0x2c */ f32 grid_size;
    /* 0x30 */ f32 step0_x;
    /* 0x34 */ f32 step0_y;
    /* 0x38 */ u8 pad38[0x84];
    /* 0xbc */ f32 scale;
};

struct TrackNode {
    f32 x;
    f32 y;
    f32 z;
};

struct TrackObject {
    u8 pad00[0xbc0];
    struct TrackNode nodes[1];
    u8 padbcc[0xc40 - 0xbcc];
    /* 0xc40 */ s32 count;
    u8 padc44[2];
    /* 0xc46 */ u8 type_index;
};

_Static_assert(__builtin_offsetof(struct TrackObject, count) == 0xc40, "count offset");
_Static_assert(__builtin_offsetof(struct TrackObject, type_index) == 0xc46, "type_index offset");

/*
 * Shifts and recalculates waypoints/nodes in the track object buffer,
 * calling func_001D01E0 to initialize or invalidate, then iterating
 * through indices and updating coordinates via func_001D2A70 before shifting nodes.
 */
void hud_powerup_b_remove_and_shift(struct TrackObject *obj, s32 startIndex) {
    s32 i;
    struct TrackNode *node = &((struct TrackNode *)((u8 *)obj + 0xbc0))[startIndex];

    hud_widget_stop_blink_copy(node);

    for (i = startIndex; i < obj->count - 1; i++) {
        struct LayoutInfo *info = (struct LayoutInfo *)(&GP8(-0x3b90) + ((u32)obj->type_index << 8));
        s32 grid = (s32)info->grid_size;
        s32 next_i = i + 1;
        f32 next_div = (f32)(next_i / grid);
        f32 next_mod = (f32)(next_i % grid);
        f32 curr_div = (f32)(i / grid);
        f32 curr_mod = (f32)(i % grid);

        f32 f12 = info->base_x + info->scale * (info->step1_x * next_mod + info->step0_x * next_div);
        f32 f13 = info->base_y + info->scale * (info->step1_y * next_mod + info->step0_y * next_div);
        f32 f14 = info->base_x + info->scale * (info->step1_x * curr_mod + info->step0_x * curr_div);
        f32 f15 = info->base_y + info->scale * (info->step1_y * curr_mod + info->step0_y * curr_div);

        hud_powerup_b_enqueue_slide(f12, f13, f14, f15, obj, *(u32 *)&node[1].y);

        node[0] = node[1];
        node++;
    }

    obj->count--;
}
