/* @orig func_00177670 0x00177670 */
#include "ps2types.h"

/* Callee declarations */
extern s32 track_curve_get_count(void);
extern void race_on_lap_complete(void *obj);

/* Global variable at 0x10e8($gp) = 0x001f27d8 */
extern s32 D_001F27D8;

struct TrackNode {
    u8 pad_00[8];
    u16 progress;
};

struct CarTrackProgress {
    u8 pad_00[0xb4];
    struct TrackNode *node;  /* 0xb4 */
    u8 pad_b8[0xfc - 0xb8];
    s32 step_diff;           /* 0xfc */
    s32 last_progress;       /* 0x100 */
};

/*
 * func_00177670:
 * Updates track position progress and step difference counters for an object.
 * Checks for progress changes and wraps around track length when crossing nodes.
 */
void race_update_car_progress(struct CarTrackProgress *track) {
    s32 period = track_curve_get_count();
    s32 last = track->last_progress;

    if (last < 0) {
        s32 diff = (s32)track->node->progress - D_001F27D8;
        s32 abs_diff = diff < 0 ? -diff : diff;

        if ((period >> 1) < abs_diff) {
            if (diff >= 0) {
                diff -= period;
            } else {
                diff += period;
            }
        }
        track->step_diff = diff;
        track->last_progress = track->node->progress;
    } else {
        s32 limit = period / 6;
        s32 curr;
        s32 delta;

        if (limit < 10) {
            limit = 10;
        } else if (limit > 0x8c) {
            limit = 0x8c;
        }

        curr = track->node->progress;
        if (curr != last) {
            delta = curr - last;
            if (delta < 0) {
                if (last < period - limit) {
                    return;
                }
                if (curr >= limit) {
                    return;
                }
                delta = curr + (period - last);
            }

            if (delta > 0 && delta <= limit) {
                delta += track->step_diff;
                if (delta >= period) {
                    delta -= period;
                    race_on_lap_complete(track);
                }
                track->step_diff = delta;
                track->last_progress = track->node->progress;
            }
        }
    }
}
