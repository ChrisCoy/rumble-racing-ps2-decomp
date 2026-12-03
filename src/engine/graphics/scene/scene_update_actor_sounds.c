/* @orig func_0016B160 0x0016B160 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern u32 actor_grid_clear(void);
/* (id, position, x, y): ints in $a0/$a1, floats in $f12/$f13; returns an s8 channel */
extern s32 audio_3d_channel_start(s32 id, void *pos, f32 x, f32 y);
/* naked EABI stub (a0=pos, a1=channel, f12=x, f13=y); C callers use this signature */
extern void audio_3d_channel_update(void *pos, s32 channel, f32 x, f32 y);
extern void audio_3d_channel_stop(s16);

/*
 * External global variables
 */
extern u8 *g_scene_mgr;
extern u8  D_001F2388;

/*
 * func_0016B160
 *
 * Updates spatial / audio / entity state for a linked list of objects.
 * Iterates through objects starting from obj, checks flags and bounding distance
 * against an array of structures, and manages active sound/effect channels.
 */
void scene_update_actor_sounds(u8 *obj)
{
    f32 min_dist_sq;
    s32 count;
    u8 *item_base;
    u32 lookup_table;

    count = *(s32 *)(g_scene_mgr + 0x2340);
    if (D_001F2388 != 0) {
        count = 1;
    }

    lookup_table = actor_grid_clear();
    item_base = g_scene_mgr + 8;
    min_dist_sq = 1600.0f;

    for (; obj != NULL; obj = *(u8 **)(obj + 0xA0)) {
        s32 i;
        u8 *cur_item;
        u32 offset_index;

        if (*(s32 *)(obj + 0xB0) <= 0) {
            continue;
        }

        if ((*(u32 *)(obj + 0xD4) & 2) == 0) {
            u8 *sub_ptr = *(u8 **)(obj + 0xB4);
            u32 slot = (*(u16 *)(sub_ptr + 8) >> 2) << 2;
            u8 **table_slot = (u8 **)(lookup_table + slot);
            u8 *old_head = *table_slot;
            *table_slot = obj;
            *(u8 **)(obj + 0xA4) = old_head;
        }

        offset_index = (u32)*(u8 *)(*(u8 **)(obj + 0xB4) + 0xA);
        cur_item = item_base;

        for (i = count; i > 0; i--) {
            u8 *entry = cur_item + (offset_index << 3);
            u8 flags = entry[8];

            if ((flags & 1) && (*(s16 *)(obj + 0xCC) != 0)) {
                f32 diff[3];
                f32 dist_sq;
                f32 *pos_a = *(f32 **)cur_item + (0x2F0 / sizeof(f32));
                f32 *pos_b = (f32 *)(obj + 0x40);

                diff[0] = pos_a[0] - pos_b[0];
                diff[1] = pos_a[1] - pos_b[1];
                diff[2] = pos_a[2] - pos_b[2];

                dist_sq = (diff[0] * diff[0]) + (diff[1] * diff[1]) + (diff[2] * diff[2]);
                if (dist_sq < min_dist_sq) {
                    min_dist_sq = dist_sq;
                }
            }

            if (((flags & 2) && !(flags & 8)) || (*(u32 *)(obj + 0xD4) & 0x20)) {
                s32 *count_ptr = (s32 *)(cur_item + 0x818);
                s32 idx = *count_ptr;
                *(u8 **)(cur_item + 0x81C + (idx << 2)) = obj;
                *count_ptr = idx + 1;
            }

            cur_item += 0x119C;
        }

        if (min_dist_sq < 1600.0f) {
            if ((*(u32 *)(obj + 0xD4) & 0x01000000) == 0) {
                s8 res = (s8)audio_3d_channel_start(*(u16 *)(obj + 0xCC), obj + 0x40, 1.0f, 1.0f);
                *(s16 *)(obj + 0xCE) = res;
                if (*(s16 *)(obj + 0xCE) >= 0) {
                    *(u32 *)(obj + 0xD4) |= 0x01000000;
                }
            } else {
                audio_3d_channel_update(obj + 0x40, *(s16 *)(obj + 0xCE), 1.0f, 1.0f);
            }
            min_dist_sq = 1600.0f;
        } else {
            if ((*(s16 *)(obj + 0xCC) != 0) && (*(u32 *)(obj + 0xD4) & 0x01000000)) {
                audio_3d_channel_stop(*(s16 *)(obj + 0xCE));
                *(u32 *)(obj + 0xD4) &= ~0x01000000;
                *(s16 *)(obj + 0xCE) = -1;
            }
        }
    }
}
