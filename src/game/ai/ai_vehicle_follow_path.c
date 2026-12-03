/* @orig func_0017C240 0x0017C240 */
#include "ps2types.h"

/* External functions */
extern f32 math_atanf(f32);
extern s16 ai_cnet_pick_next_node(void *obj, s16 index);

/* Global sine/cosine lookup table */
extern f32 *D_001F2044;

struct WaypointNode {
    u32 pad0;
    f32 x;
    f32 y;
    f32 z;
    u8 pad1[16];
};

struct SubPathState {
    struct WaypointNode *waypoints; /* 0x00 */
    u8 pad04[0x0C];
    f32 dir_x;                      /* 0x10 */
    f32 dir_y;                      /* 0x14 */
    f32 dir_z;                      /* 0x18 */
    u8 pad1C[0x08];
    f32 dist_min;                   /* 0x24 */
    f32 dist_total;                 /* 0x28 */
    f32 dist_step;                  /* 0x2C */
    f32 blend_dist;                 /* 0x30 */
    f32 inv_blend_dist;             /* 0x34 */
    u8 pad38[0x04];
    f32 delta_yaw;                  /* 0x3C */
    f32 delta_pitch;                /* 0x40 */
    u8 pad44[0x08];
    f32 speed_ref;                  /* 0x4C */
    u8 pad50[0x14];
    u32 flags;                      /* 0x64 */
    u8 pad68[0x04];
    s16 curr_wp;                    /* 0x6C */
    s16 next_wp;                    /* 0x6E */
    s16 target_wp;                  /* 0x70 */
    u8 pad72[0x02];
    f32 prev_yaw;                   /* 0x74 */
    f32 curr_yaw;                   /* 0x78 */
    f32 target_yaw;                 /* 0x7C */
    f32 prev_pitch;                 /* 0x80 */
    f32 curr_pitch;                 /* 0x84 */
    f32 target_pitch;               /* 0x88 */
    f32 turn_rate;                  /* 0x8C */
    u32 unk_90;                     /* 0x90 */
    u8 pad94[0x0C];
    f32 sin_yaw;                    /* 0xA0 */
    f32 cos_pitch;                  /* 0xA4 */
    f32 cos_yaw;                    /* 0xA8 */
    u8 padAC[0x04];
    f32 diff_x;                     /* 0xB0 */
    f32 diff_y;                     /* 0xB4 */
    f32 diff_z;                     /* 0xB8 */
};

struct PathObject {
    u8 pad00[0xD8];
    f32 current_speed;              /* 0xD8 */
    u8 padDC[0x14];
    struct SubPathState state;      /* 0xF0 */
};

/**
 * func_0017C240: Updates path-following orientation angles (yaw and pitch),
 * trigonometric lookups, and steering/displacement vectors toward target waypoints.
 */
void ai_vehicle_follow_path(struct PathObject *obj, s32 mode) {
    struct SubPathState *s = &obj->state;
    f32 diff_x, diff_y, diff_z;
    f32 horiz_len, total_len;
    f32 yaw, pitch;
    struct WaypointNode *curr_node;
    struct WaypointNode *next_node;
    struct WaypointNode *target_node;

    s->next_wp = ai_cnet_pick_next_node(obj, s->curr_wp);
    if (s->next_wp < 0) {
        return;
    }

    next_node = &s->waypoints[s->next_wp];
    curr_node = &s->waypoints[s->curr_wp];

    diff_x = next_node->x - curr_node->x;
    diff_y = next_node->y - curr_node->y;
    diff_z = next_node->z - curr_node->z;

    s->diff_x = diff_x;
    s->diff_y = diff_y;
    s->diff_z = diff_z;

    total_len = __builtin_sqrtf(diff_x * diff_x + diff_y * diff_y + diff_z * diff_z);
    s->dist_step = total_len;

    if (total_len > 1e-06f) {
        f32 inv_len = 1.0f / total_len;
        s->diff_x *= inv_len;
        s->diff_y *= inv_len;
        s->diff_z *= inv_len;
    }

    if (s->next_wp != s->target_wp || !(s->flags & 0x200)) {
        if (s->curr_yaw != s->target_yaw && !(s->flags & 0x800)) {
            s->curr_yaw = s->target_yaw;
        }

        diff_z = s->diff_z;
        diff_x = s->diff_x;

        if (diff_z == 0.0f) {
            if (diff_x < 0.0f) {
                yaw = -1.5707964f;
            } else {
                yaw = 1.5707964f;
            }
        } else {
            f32 ratio = diff_x / diff_z;
            if (diff_z < 0.0f) {
                if (diff_x < 0.0f) {
                    yaw = math_atanf(ratio) - 3.1415927f;
                } else {
                    yaw = math_atanf(ratio) + 3.1415927f;
                }
            } else {
                yaw = math_atanf(ratio);
            }
        }
        s->target_yaw = yaw;
    }

    horiz_len = __builtin_sqrtf(s->diff_x * s->diff_x + s->diff_z * s->diff_z);
    diff_y = s->diff_y;

    if (horiz_len == 0.0f) {
        if (diff_y < 0.0f) {
            pitch = 1.5707964f;
        } else {
            pitch = -1.5707964f;
        }
    } else {
        f32 ratio = diff_y / horiz_len;
        if (horiz_len < 0.0f) {
            if (diff_y < 0.0f) {
                pitch = -(math_atanf(ratio) - 3.1415927f);
            } else {
                pitch = -(math_atanf(ratio) + 3.1415927f);
            }
        } else {
            pitch = -math_atanf(ratio);
        }
    }
    s->target_pitch = pitch;

    s->flags &= 0xCFFFFFFF;
    if (s->flags & 0x10) {
        s->unk_90 = 0;
        s->turn_rate = 0.0f;
    }

    if (mode == 0) {
        if (!(s->flags & 0x80)) {
            s->prev_pitch = s->target_pitch;
            s->curr_pitch = s->target_pitch;
            s->cos_pitch = D_001F2044[((s32)(s->target_pitch * 2607.5945f) + 0x1000) & 0x3FFF];
        }

        if (!(s->flags & 0x800)) {
            s->prev_yaw = s->target_yaw;
            s->curr_yaw = s->target_yaw;
            s->sin_yaw = D_001F2044[(s32)(s->target_yaw * 2607.5945f) & 0x3FFF];
            s->cos_yaw = D_001F2044[((s32)(s->target_yaw * 2607.5945f) + 0x1000) & 0x3FFF];
        }
    } else if (!(s->flags & 0x400)) {
        if (s->target_wp == s->next_wp && (s->flags & 0x200)) {
            s->delta_yaw = 0.0f;
            s->delta_pitch = 0.0f;
        } else {
            f32 dyaw = s->target_yaw - s->prev_yaw;
            f32 dpitch;

            if (dyaw > 3.1415927f) {
                dyaw -= 6.2831855f;
            }
            if (dyaw < -3.1415927f) {
                dyaw += 6.2831855f;
            }
            if (dyaw == 0.0f) {
                s->delta_yaw = 0.0f;
            }

            if (!(s->flags & 0x80)) {
                dpitch = s->target_pitch - s->prev_pitch;
                if (dpitch > 3.1415927f) {
                    dpitch -= 6.2831855f;
                }
                if (dpitch < -3.1415927f) {
                    dpitch += 6.2831855f;
                }
            } else {
                dpitch = 0.0f;
            }
            s->delta_pitch = dpitch;

            if (dyaw != 0.0f || dpitch != 0.0f) {
                f32 half_total = s->dist_total * 0.5f;
                f32 dist_rem = s->dist_total - s->dist_min;
                f32 min_blend = (dist_rem < half_total) ? dist_rem : half_total;
                f32 half_step = s->dist_step * 0.5f;

                if (half_step < min_blend) {
                    min_blend = half_step;
                }
                if (min_blend < 0.0f) {
                    min_blend = 0.0f;
                }

                s->blend_dist = min_blend;
                if (min_blend <= 0.0f) {
                    s->inv_blend_dist = 1.0f;
                } else {
                    s->inv_blend_dist = 1.0f / min_blend;
                }

                if (dyaw != 0.0f) {
                    s->delta_yaw = dyaw;
                    if (s->flags & 0x10) {
                        f32 turn_diff = s->prev_yaw - s->target_yaw;
                        f32 clamped_diff;
                        f32 speed_ratio;

                        if (turn_diff > 3.1415927f) {
                            turn_diff -= 6.2831855f;
                        } else if (turn_diff < -3.1415927f) {
                            turn_diff += 6.2831855f;
                        }

                        if (turn_diff < -3.1415927f) {
                            clamped_diff = -3.1415927f;
                        } else {
                            clamped_diff = 3.1415927f;
                            if (turn_diff <= 3.1415927f) {
                                clamped_diff = turn_diff;
                            }
                        }

                        speed_ratio = obj->current_speed / s->speed_ref;
                        if (speed_ratio > 1.0f) {
                            speed_ratio = 1.0f;
                        }

                        s->turn_rate = clamped_diff * 0.25f * speed_ratio;
                    }
                }

                target_node = &s->waypoints[s->target_wp];

                {
                    f32 scale_next = (s->blend_dist / s->dist_step) * 0.25f;
                    f32 scale_curr = (s->blend_dist / s->dist_total) * 0.25f;

                    s->dir_x = scale_next * (next_node->x - curr_node->x) -
                               scale_curr * (curr_node->x - target_node->x);
                    s->dir_z = scale_next * (next_node->z - curr_node->z) -
                               scale_curr * (curr_node->z - target_node->z);
                    s->dir_y = (-s->delta_pitch) * (0.25f * s->blend_dist);
                }

                s->flags = (s->flags & 0xCFFFFFFF) | 0x10000000;
            }
        }
    }
}
