/* @orig func_00175930 0x00175930 */
#include "ps2types.h"

extern s32 track_curve_get_count(void);

struct SubObj {
    u8 pad0[8];
    u16 val8;
};

struct TrackObj {
    u8 pad0[0xb4];
    struct SubObj *sub;      /* +0xb4 */
    u8 padb8[0xf2 - 0xb8];
    s16 lap_or_sector;       /* +0xf2 */
    u8 padf4[0xfc - 0xf4];
    s32 dist;                /* +0xfc */
    s32 base_offset;         /* +0x100 */
};

/*
 * Calculates relative track distance / progress difference between two racers/objects.
 * Accounts for lap/sector differences and wraps offset differences against track length.
 */
s32 race_calc_progress_delta(struct TrackObj *a, struct TrackObj *b) {
    s32 track_len;
    s32 diff;
    s32 half_len;
    s32 offset_a;
    s32 offset_b;

    track_len = track_curve_get_count();

    diff = 0;
    if (a->lap_or_sector != b->lap_or_sector) {
        diff = track_len * ((s32)a->lap_or_sector - (s32)b->lap_or_sector);
    }

    diff += a->dist - b->dist;

    half_len = track_len >> 1;

    offset_a = (s32)a->sub->val8 - a->base_offset;
    if (__builtin_abs(offset_a) > half_len) {
        if (offset_a > 0) {
            offset_a -= track_len;
        } else {
            offset_a += track_len;
        }
    }
    diff += offset_a;

    offset_b = (s32)b->sub->val8 - b->base_offset;
    if (__builtin_abs(offset_b) > half_len) {
        if (offset_b > 0) {
            offset_b -= track_len;
        } else {
            offset_b += track_len;
        }
    }

    return diff - offset_b;
}
