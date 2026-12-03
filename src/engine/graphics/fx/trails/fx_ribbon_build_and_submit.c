/* @orig func_001BEC10 0x001BEC10 */
#include "ps2types.h"

/* Callee prototypes */
extern void gfx_submit_prim_stream(u32, u32, s32); /* func_001BE120 */

/* Global lookup table at gp - 0x3E60 (2 floats per entry) */
extern f32 D_001ED890[][2];

struct TrackPoint {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    f32 dist;
    u8 pad[0x20 - 5 * sizeof(f32)];
};

struct TrackContext {
    u8 pad0[0x20];
    f32 total_length;      /* 0x20 */
    f32 width;             /* 0x24 */
    f32 threshold;         /* 0x28 */
    u8 pad1[0x4];
    u32 attr[4];           /* 0x30..0x3C */
    struct TrackPoint points[20]; /* 0x40 */
    u8 pad2[0x2C4 - (0x40 + 20 * sizeof(struct TrackPoint))];
    s8 current_idx;        /* 0x2C4 */
    u8 pad3;
    s8 count;              /* 0x2C6 */
};

/*
 * func_001BEC10
 * Generates scratchpad vertex buffers for left/right boundary ribbons
 * based on waypoint directions and passes them to func_001BE120.
 */
void fx_ribbon_build_and_submit(struct TrackContext *ctx)
{
    s32 count;
    s32 cur_idx;
    s32 valid_points;
    f32 inv_total_len;
    f32 width;
    f32 half_width;
    f32 threshold;
    f32 cur_dist;
    f32 length_remaining;
    struct TrackPoint *prev_pt;
    struct TrackPoint *pt;
    f32 *buf0;
    u32 *buf1;
    f32 *buf2;
    u32 *buf3;

    count = ctx->count;
    if (count == 1) {
        return;
    }

    length_remaining = ctx->total_length;
    cur_idx = ctx->current_idx;
    inv_total_len = 1.0f / length_remaining;
    width = ctx->width;
    threshold = ctx->threshold;
    cur_dist = ctx->points[cur_idx].z;   /* +0x48 = point +8 (fade value), not .dist */
    valid_points = 0;
    half_width = width * 0.5f;
    prev_pt = (struct TrackPoint *)0;

    buf0 = (f32 *)0x70000000;
    buf1 = (u32 *)0x70000280;
    buf2 = (f32 *)0x70000500;
    buf3 = (u32 *)0x70000780;

    if (!(cur_dist <= 10.0f) || !(cur_dist > 0.0f)) {
        return;
    }

    cur_dist = 1.0f - cur_dist * 0.1f;
    pt = &ctx->points[cur_idx];

    while (count > 0) {
        s32 next_idx;
        struct TrackPoint *next_pt;
        f32 px, py;
        f32 nx, ny;
        f32 dir_x, dir_y;

        cur_idx--;
        length_remaining -= pt->dist;
        if (cur_idx == -1) {
            cur_idx = 19;
        }

        next_idx = cur_idx;
        next_pt = &ctx->points[next_idx];
        px = pt->x;
        nx = next_pt->x;
        py = pt->y;
        ny = next_pt->y;

        if (__builtin_fabsf(px - nx) >= threshold || __builtin_fabsf(py - ny) >= threshold) {
            if (prev_pt == (struct TrackPoint *)0) {
                u32 mask = 0;
                if (nx <= px - half_width) mask |= 1;
                if (nx >= px + half_width) mask |= 2;
                if (ny <= py - half_width) mask |= 4;
                if (ny >= py + half_width) mask |= 8;

                dir_x = D_001ED890[mask][0];
                dir_y = D_001ED890[mask][1];
            } else {
                u32 mask_prev = 0;
                if (prev_pt->x <= px - half_width) mask_prev |= 1;
                if (prev_pt->x >= px + half_width) mask_prev |= 2;
                if (prev_pt->y <= py - half_width) mask_prev |= 4;
                if (prev_pt->y >= py + half_width) mask_prev |= 8;

                if (count == 1) {
                    dir_x = -D_001ED890[mask_prev][0];
                    dir_y = -D_001ED890[mask_prev][1];
                } else {
                    u32 mask_next = 0;
                    u32 common_mask;

                    if (nx <= px - half_width) mask_next |= 1;
                    if (nx >= px + half_width) mask_next |= 2;
                    if (ny <= py - half_width) mask_next |= 4;
                    if (ny >= py + half_width) mask_next |= 8;

                    common_mask = mask_prev & mask_next;
                    if (common_mask != 0) {
                        dir_x = D_001ED890[common_mask][0];
                        dir_y = D_001ED890[common_mask][1];
                    } else {
                        dir_x = D_001ED890[mask_next][0];
                        dir_y = D_001ED890[mask_next][1];
                    }
                }
            }

            {
                f32 factor = cur_dist;
                f32 scaled_dir_x;
                f32 scaled_dir_y;
                u32 scaled_attr;

                if (factor > 0.3f) {
                    factor = 0.3f;
                }

                factor = factor * (length_remaining * inv_total_len);

                scaled_dir_y = factor * (-dir_y * width);
                scaled_dir_x = factor * (dir_x * width);

                /* Output vertex 1 to buffer 0 */
                buf0[0] = px;
                buf0[1] = py;
                buf0[2] = pt->z;
                buf0[3] = pt->w;

                buf1[0] = ctx->attr[0];
                buf1[1] = ctx->attr[1];
                buf1[2] = ctx->attr[2];
                scaled_attr = (u32)((f32)ctx->attr[3] * factor);
                buf1[3] = scaled_attr;

                /* Output vertex 2 to buffer 0 (offset by -scaled_dir) */
                buf0[4] = px - scaled_dir_y;
                buf0[5] = py - scaled_dir_x;
                buf0[6] = pt->z;
                buf0[7] = pt->w;

                buf1[4] = 0;
                buf1[5] = 0;
                buf1[6] = 0;
                buf1[7] = 0;

                buf0 += 8;
                buf1 += 8;

                /* Output vertex 1 to buffer 2 */
                buf2[0] = px;
                buf2[1] = py;
                buf2[2] = pt->z;
                buf2[3] = pt->w;

                buf3[0] = ctx->attr[0];
                buf3[1] = ctx->attr[1];
                buf3[2] = ctx->attr[2];
                buf3[3] = scaled_attr;

                /* Output vertex 2 to buffer 2 (offset by +scaled_dir) */
                buf2[4] = px + scaled_dir_y;
                buf2[5] = py + scaled_dir_x;
                buf2[6] = pt->z;
                buf2[7] = pt->w;

                buf3[4] = 0;
                buf3[5] = 0;
                buf3[6] = 0;
                buf3[7] = 0;

                buf2 += 8;
                buf3 += 8;

                valid_points++;
                prev_pt = pt;
            }
            pt = next_pt;
        }

        count--;
    }

    if (valid_points > 1) {
        gfx_submit_prim_stream(0x70000000, 0x70000280, valid_points << 1);
        gfx_submit_prim_stream(0x70000500, 0x70000780, valid_points << 1);
    }
}
