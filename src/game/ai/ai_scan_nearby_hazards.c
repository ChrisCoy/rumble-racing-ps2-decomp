/* @orig func_001783B0 0x001783B0 */
#include "ps2types.h"

/* Extern declarations for unknown callees */
extern void *actor_sector_get_head(s32 index, s32 loop_idx);
extern f32 math_calc_heading_diff(f32 param1, void *obj_a40, void *obj_b40, f32 *out_dist);

/* Global timer / counter variable at gp offset 0xbc8 (0x001f22b8) */
extern s32 D_001F22B8;

/*
 * func_001783B0:
 * Searches for closest valid targets across 3 iterations of objects.
 * Finds two potential targets/distances:
 *   out_target1 / out_dist1: for object type 8 under certain conditions
 *   out_target2 / out_dist2: for object types 0x65, 2, or 5 under certain conditions
 */
void ai_scan_nearby_hazards(u8 *self, u8 **out_target1, f32 *out_dist1, u8 **out_target2, f32 *out_dist2, u16 id_filter) {
    u8 *best_target1 = NULL;
    u8 *best_target2 = NULL;
    f32 min_dist1;
    f32 min_dist2;

    if (*(u8 **)(self + 0xb4) != NULL && D_001F22B8 >= 3600) {
        s32 i;
        for (i = 0; i < 3; i++) {
            u8 *node;
            s32 val = *(u16 *)(*(u8 **)(self + 0xb4) + 8);
            s32 index = (val < 0) ? (val + 3) >> 2 : val >> 2;

            node = (u8 *)actor_sector_get_head(index, i);
            while (node != NULL) {
                f32 dist;
                f32 angle_diff;
                u8 type;

                if (*(s32 *)(node + 0xb0) <= 0) {
                    node = *(u8 **)(node + 0xa4);
                    continue;
                }

                type = *(u8 *)(node + 0xc6);
                if (type != 8 && type != 5 && type != 2) {
                    node = *(u8 **)(node + 0xa4);
                    continue;
                }

                angle_diff = math_calc_heading_diff(*(f32 *)(self + 0x11c), node + 0x40, self + 0x40, &dist);

                if (dist > 25.0f) {
                    node = *(u8 **)(node + 0xa4);
                    continue;
                }

                if (dist > 0.5f) {
                    f32 abs_angle = (angle_diff < 0.0f) ? -angle_diff : angle_diff;
                    if (abs_angle > 0.1963495463f) { /* PI / 16 */
                        node = *(u8 **)(node + 0xa4);
                        continue;
                    }
                }

                type = *(u8 *)(node + 0xc6);
                if (type == 0x65 || type == 2 || type == 5) {
                    if (type == 5) {
                        if ((*(u32 *)(self + 0x120) & 0x100) != 0) {
                            node = *(u8 **)(node + 0xa4);
                            continue;
                        }
                        if (*(u8 **)(node + 0xf4) != NULL &&
                            *(s32 *)(*(u8 **)(node + 0xf4) + 0xb0) == *(s32 *)(self + 0xb0) &&
                            *(s32 *)(node + 0xf0) > 0) {
                            node = *(u8 **)(node + 0xa4);
                            continue;
                        }
                    } else {
                        if ((*(u32 *)(node + 0xd4) & 0x10) == 0) {
                            node = *(u8 **)(node + 0xa4);
                            continue;
                        }
                    }

                    if (best_target2 == NULL || dist < min_dist2) {
                        min_dist2 = dist;
                        best_target2 = node;
                    }
                } else if (type == 8) {
                    if (*(u16 *)(node + 0xc0) != id_filter &&
                        *(s32 *)(node + 0xec) < 0 &&
                        (*(s8 *)(self + 0x134) < 0 || *(s8 *)(self + 0x135) < 0) &&
                        (*(u16 *)(node + 0xf0) & 1) == 0) {
                        if (best_target1 == NULL || dist < min_dist1) {
                            min_dist1 = dist;
                            best_target1 = node;
                        }
                    }
                }

                node = *(u8 **)(node + 0xa4);
            }
        }
    }

    *out_target1 = best_target1;
    *out_target2 = best_target2;

    if (*out_target1 != NULL) {
        *out_dist1 = min_dist1;
    }
    if (*out_target2 != NULL) {
        *out_dist2 = min_dist2;
    }
}
