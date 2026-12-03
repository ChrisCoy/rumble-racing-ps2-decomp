#include "ps2types.h"

typedef struct TrackCurvePoint {
    f32 x;
    f32 y;
    f32 z;
    u16 sorted_idx;
    u8  flag;
    u8  pad;
} TrackCurvePoint;

typedef struct TrackCurveTable {
    u8              pad_00[8];
    s32             count;
    u8              pad_0C[4];
    TrackCurvePoint points[];
} TrackCurveTable;

typedef struct Vec4f {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vec4f;

extern TrackCurveTable **D_000007CC; /* $gp+0x7CC -> 'Trck' chunk -> 'Curv' table */

/*
 * Reads spline point `index % count` from the active track's 'Curv' table,
 * writes `(x, y, z, 1.0f)` into `out_pos`, and returns the point's flag byte.
 */
u8 track_curve_get_point(s32 index, Vec4f *out_pos)
{
    TrackCurveTable *table = *D_000007CC;
    /* Original R5900 `div` does not trap on count==0 (HI = dividend = index); avoid GCC's teq trap. */
    s32 cnt = table->count;
    s32 idx = (cnt != 0) ? (index % cnt) : index;
    TrackCurvePoint *pt = &table->points[idx];

    out_pos->x = pt->x;
    out_pos->y = pt->y;
    out_pos->z = pt->z;
    out_pos->w = 1.0f;

    return pt->flag;
}
