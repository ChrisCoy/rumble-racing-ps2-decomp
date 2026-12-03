/* @orig func_001786C0 0x001786C0 */
#include "ps2types.h"

/*
 * Evaluates candidate track vehicles/targets against a reference object,
 * finding the nearest candidates ahead and behind along track segments
 * and returning the closest candidate.
 */

extern f32 math_calc_heading_diff(f32 param_1, f32 *param_2, f32 *param_3, f32 *param_4); /* func_001747B0 */

extern void *D_001F2868;
extern void *D_001F22A0[2];

typedef struct TrackInfo {
    u8 pad0[0x18];
    f32 dist;       /* 0x18 */
    f32 len;        /* 0x1c */
    f32 offset;     /* 0x20 */
    u8 pad24[0x28];
    s16 segment_prev2; /* 0x4c */
    s16 segment_prev;  /* 0x4e */
    s16 segment;       /* 0x50 */
    s16 flags;         /* 0x52 */
} TrackInfo;

typedef struct Object {
    u8 pad0[0x40];
    u8 pos[0xdc];
    f32 unk11c;         /* 0x11c (loaded with lwc1 into $f12) */
    u8 pad120[0x38];
    TrackInfo *track;   /* 0x158 */
    struct Object *next;/* 0x15c */
} Object;

static inline f32 fabsf_local(f32 x) {
    return __builtin_fabsf(x);
}

Object *ai_find_nearest_cars(Object *self, Object **out_fwd, Object **out_bwd, f32 *out_fwd_dist, f32 *out_bwd_dist) {
    TrackInfo *self_track = self->track;
    Object *curr;
    s32 i;
    f32 fStack_4;

    *out_bwd = NULL;
    *out_fwd = NULL;

    curr = (Object *)D_001F2868;
    for (; curr != NULL; curr = curr->next) {
        TrackInfo *curr_track;
        s16 self_seg;
        s16 curr_seg;
        f32 diff;

        if (curr == self) {
            continue;
        }

        curr_track = curr->track;
        self_seg = self_track->segment;
        curr_seg = curr_track->segment;

        if (curr_seg == self_seg) {
            diff = curr_track->dist - self_track->dist;
        } else if (curr_seg == self_track->segment_prev) {
            diff = -(curr_track->len - curr_track->dist) - self_track->dist;
        } else if (curr_seg == self_track->segment_prev2) {
            if (curr_track->flags < 0) {
                continue;
            }
            diff = -self_track->dist - (curr_track->len - curr_track->dist) - curr_track->offset;
        } else if (curr_track->segment_prev == self_seg) {
            diff = curr_track->dist + (self_track->len - self_track->dist);
        } else {
            if (curr_track->segment_prev2 != self_seg || self_track->flags < 0) {
                continue;
            }
            diff = curr_track->dist + (self_track->len - self_track->dist) + self_track->offset;
        }

        if (diff < -1.6f) {
            if (*out_bwd == NULL || fabsf_local(diff) > fabsf_local(*out_bwd_dist)) {
                *out_bwd = curr;
                *out_bwd_dist = diff;
            }
        } else {
            if (*out_fwd == NULL || diff < *out_fwd_dist) {
                *out_fwd = curr;
                *out_fwd_dist = diff;
            }
        }
    }

    for (i = 0; i < 2; i++) {
        Object *obj = (Object *)D_001F22A0[i];
        if (obj != NULL) {
            f32 angle = math_calc_heading_diff(self->unk11c, (f32 *)((u8 *)obj + 0x40), (f32 *)((u8 *)self + 0x40), &fStack_4);
            if (fStack_4 <= 32.0f) {
                if (fStack_4 < 0.01f) {
                    angle = 0.0f;
                }
                if (fabsf_local(angle) > 1.57079637f) {
                    if (*out_bwd == NULL || fStack_4 > fabsf_local(*out_bwd_dist)) {
                        *out_bwd = (Object *)D_001F22A0[i];
                        *out_bwd_dist = -fStack_4;
                    }
                } else {
                    if (*out_fwd == NULL || fStack_4 < fabsf_local(*out_fwd_dist)) {
                        *out_fwd = (Object *)D_001F22A0[i];
                        *out_fwd_dist = fStack_4;
                    }
                }
            }
        }
    }

    if (*out_fwd != NULL && *out_bwd != NULL) {
        if (fabsf_local(*out_fwd_dist) < fabsf_local(*out_bwd_dist)) {
            return *out_fwd;
        } else {
            return *out_bwd;
        }
    }

    if (*out_fwd != NULL) {
        return *out_fwd;
    }
    return *out_bwd;
}
