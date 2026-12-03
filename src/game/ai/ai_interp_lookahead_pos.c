/* @orig func_00178A60 0x00178A60 */
#include "ps2types.h"

/*
 * func_00178A60
 *
 * Interpolates a 3D position vector between keyframe/path points based on a ratio
 * and progression speed.
 */

struct Point3D {
    u32 pad;
    f32 x;
    f32 y;
    f32 z;
    u8 pad2[16]; /* 0x20 bytes total per entry */
};

struct TrackNode {
    f32 pos[3];              /* 0x00 */
    u8 pad_0c[0x10 - 0x0c];  /* 0x0c */
    u8 *point_data;          /* 0x10 */
    u8 pad_14[0x18 - 0x14];  /* 0x14 */
    f32 current_dist;        /* 0x18 */
    f32 total_dist;          /* 0x1c */
    u8 pad_20[0x3b - 0x20];  /* 0x20 */
    u8 blend_factor;         /* 0x3b */
    u8 pad_3c[0x50 - 0x3c];  /* 0x3c */
    s16 idx0;                /* 0x50 */
    s16 idx1;                /* 0x52 */
    s16 idx2;                /* 0x54 */
};

struct CarState {
    u8 pad_00[0xd8];         /* 0x00 */
    f32 dist_num;            /* 0xd8 */
    u8 pad_dc[0x118 - 0xdc]; /* 0xdc */
    f32 dist_denom;          /* 0x118 */
    u8 pad_11c[0x158 - 0x11c];/* 0x11c */
    struct TrackNode *node;  /* 0x158 */
};

void ai_interp_lookahead_pos(struct CarState *car) {
    f32 ratio;
    struct TrackNode *node;
    u8 *points;
    s16 idx0, idx1;
    f32 *p0;
    f32 *p1;
    f32 t;

    ratio = car->dist_num / car->dist_denom;
    node = car->node;
    idx0 = node->idx0;
    points = node->point_data;
    idx1 = node->idx1;

    p0 = (f32 *)(points + (idx0 << 5) + 4);

    if (idx1 < 0 || ratio < 0.125f) {
        node->pos[0] = p0[0];
        node->pos[1] = p0[1];
        node->pos[2] = p0[2];
        return;
    }

    if (node->total_dist <= 0.001f) {
        t = 0.0f;
    } else {
        t = node->current_dist / node->total_dist;
        if (t < 0.0f) {
            t = 0.0f;
        }

        if (ratio < 0.25f) {
            if (t > 0.5f) {
                t = 0.5f;
            }
        } else {
            if (ratio > 0.5f) {
                t += 0.2f + (f32)node->blend_factor * 0.002f;
            }
        }
    }

    p1 = (f32 *)(points + (idx1 << 5) + 4);

    if (t > 1.0f) {
        s16 idx2 = node->idx2;
        if (idx2 < 0) {
            t = 1.0f;
        } else {
            t -= 1.0f;
            p0 = p1;
            p1 = (f32 *)(points + (idx2 << 5) + 4);
            if (t > 1.0f) {
                t = 1.0f;
            }
        }
    }

    node->pos[0] = p0[0] + t * (p1[0] - p0[0]);
    node->pos[1] = p0[1] + t * (p1[1] - p0[1]);
    node->pos[2] = p0[2] + t * (p1[2] - p0[2]);
}
