/* @orig func_0017BEA0 0x0017BEA0 */
#include "ps2types.h"

extern u32 math_rand_next_b(void);

/*
 * Evaluates candidate paths / node transitions (checking flags, validity, and tie-breaking)
 * and returns the selected index or negative status code.
 */
s32 ai_cnet_pick_next_node(u8 *base, s32 index) {
    s32 scores[2];
    u8 *node_base;
    u8 *indexed_node;
    s16 target_id;
    s32 i;
    s32 best_score;
    s32 best_idx;

    if (((*(u32 *)(base + 0x154) >> 24) & 0xf) != 0) {
        if (*(f32 *)(base + 0x150) > 0.0f) {
            math_rand_next_b();
        }
    }

    node_base = *(u8 **)(base + 0xf0);
    indexed_node = node_base + (index << 5) + 4;

    for (i = 0; i < 2; i++) {
        target_id = *(s16 *)(indexed_node + 0x10 + i * 2);

        if (target_id == -1) {
            scores[i] = -4;
        } else if (target_id == *(s16 *)(base + 0x160) && (*(u32 *)(base + 0x154) & 1) == 0) {
            scores[i] = -2;
        } else if (target_id == *(s16 *)(base + 0x162) && (*(u32 *)(base + 0x154) & 1) == 0) {
            scores[i] = -1;
        } else if ((*(u16 *)(node_base + 4 + (target_id << 5) + 0x14) & 1) != 0) {
            scores[i] = -3;
        } else {
            scores[i] = (s32)(math_rand_next_b() & 0xffff);
        }
    }

    best_score = -4;
    best_idx = -1;

    for (i = 1; i >= 0; i--) {
        s32 score = scores[i];
        if (score >= -1) {
            if (score >= best_score) {
                if (best_score == score) {
                    if ((math_rand_next_b() & 1) == 0) {
                        best_score = scores[i];
                        best_idx = i;
                    }
                } else {
                    best_score = scores[i];
                    best_idx = i;
                }
            }
        }
    }

    if (best_idx < 0) {
        if (best_score == -4) {
            return -2;
        }
        return -1;
    }

    return *(s16 *)(indexed_node + 0x10 + best_idx * 2);
}
