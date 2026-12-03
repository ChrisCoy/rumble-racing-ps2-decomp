/* @orig func_001532C0 0x001532C0 */
#include "ps2types.h"

typedef struct TrackWallVec {
    u32 data[4];
} TrackWallVec;

typedef struct TrackWallHit {
    u16 v0_idx;
    u16 v1_idx;
    u8  _unk_04;
    u8  wall_type;
} TrackWallHit;

extern void *track_raycast_walls(f32 *p0, f32 *p1, f32 *out_normal);
extern TrackWallVec *D_001F1F10; /* track wall vertex table */

/* Tests a segment (p0..p1) against track walls, returning wall type and endpoints (or -1 if no hit). */
void track_query_wall_segment(u32 p0, u32 p1, u32 *out_normal, TrackWallVec *out_v0, TrackWallVec *out_v1, u32 *out_type) {
    TrackWallHit *hit = (TrackWallHit *)track_raycast_walls((f32 *)p0, (f32 *)p1, (f32 *)out_normal);
    if (hit == NULL) {
        *out_type = (u32)-1;
    } else {
        *out_type = (u32)hit->wall_type;
        *out_v0 = D_001F1F10[hit->v0_idx];
        *out_v1 = D_001F1F10[hit->v1_idx];
        out_normal[3] = 0;
    }
}
