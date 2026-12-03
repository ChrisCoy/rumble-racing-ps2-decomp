/* @orig func_00154A80 0x00154A80 */
#include "ps2types.h"
#include "game/camera.h"

typedef struct Vec4Quad {
    u32 data[4];
} Vec4Quad;

extern u8 *D_000003b0; /* $gp + 0x3b0 (gp-relative twin of g_camera) */
extern f32 track_query_ground(void *sector_id, void *eye_pos, void *ground_info); /* func_00162670 */
extern void track_query_ground_fallback(void *sector_id, void *eye_pos, void *ground_y, void *ground_info); /* func_00153E40 */
extern void camera_rebuild(void *cam); /* func_00154750 */

/**
 * camera_set_pos - copy a 4-float eye position to cam->eye_pos (+0x2F0), query ground height, and optionally rebuild.
 *
 * 3 callers.
 * @orig func_00154A80
 */
void camera_set_pos(u8 *cam, Vec4Quad *pos, s32 rebuild) {
    u8 *target;

    target = cam;
    if (cam == NULL) {
        target = D_000003b0;
    }

    *(Vec4Quad *)(target + __builtin_offsetof(Camera, eye_pos)) = *pos;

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

    if (rebuild != 0) {
        camera_rebuild(target);
    }
}
