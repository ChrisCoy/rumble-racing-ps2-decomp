/* @orig func_00154B20 0x00154B20 */
#include "ps2types.h"
#include "game/camera.h"

extern f32 track_query_ground(void *sector_id, void *eye_pos, void *ground_info); /* func_00162670 */
extern void track_query_ground_fallback(void *sector_id, void *eye_pos, void *ground_y, void *ground_info); /* func_00153E40 */

/**
 * camera_update_pos - optionally copy a 4-float eye position into cam->eye_pos and update ground/sector state.
 *
 * Does not call camera_rebuild. Caller: func_001586B0.
 * @orig func_00154B20
 */
void camera_update_pos(u8 *cam, const u32 *pos)
{
    if (pos != NULL) {
        *(u32 *)(cam + 0x2F0) = pos[0];
        *(u32 *)(cam + 0x2F4) = pos[1];
        *(u32 *)(cam + 0x2F8) = pos[2];
        *(u32 *)(cam + 0x2FC) = pos[3];
    }

    *(f32 *)(cam + __builtin_offsetof(Camera, ground_y)) = track_query_ground(
        cam + __builtin_offsetof(Camera, sector_id),
        cam + __builtin_offsetof(Camera, eye_pos),
        cam + 0x5C0
    );
    if (*(s32 *)(cam + __builtin_offsetof(Camera, sector_id)) == 0) {
        track_query_ground_fallback(
            cam + __builtin_offsetof(Camera, sector_id),
            cam + __builtin_offsetof(Camera, eye_pos),
            cam + __builtin_offsetof(Camera, ground_y),
            cam + 0x5C0
        );
    }
}
