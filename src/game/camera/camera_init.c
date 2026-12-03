/* @orig func_001548A0 0x001548A0 */
#include "ps2types.h"
#include "game/camera.h"

extern void camera_set_fov(Camera *cam, s32 rebuild, f32 fov_rad); /* func_00155500 */
extern void camera_set_screen(Camera *cam, s32 rebuild, f32 w, f32 h, f32 aspect_w, f32 aspect_h); /* func_00155760 */
extern void camera_set_viewport(Camera *cam, s32 rebuild, f32 x, f32 y, f32 w, f32 h); /* func_001555F0 */
extern void camera_set_pixel_aspect(Camera *cam, s32 rebuild, f32 sx, f32 sy); /* func_00155700 */

/**
 * camera_init - initialize a 0x660-byte Camera object with default matrices and projection.
 *
 * Sets world_mat and extra_mat to identity, extra_vec to 0, mode_flags to 4, 80-deg vertical FOV
 * (1.3962635 rad), 512x224 screen (aspect 1.0 x 0.5), 512x448 viewport, and 7/6 pixel aspect.
 * Caller: camera_create.
 * @orig func_001548A0
 */
void camera_init(Camera *cam) {
    /* Initialize world_mat (+0x2C0) to identity */
    cam->world_mat.m[0][0] = 1.0f;
    cam->world_mat.m[0][1] = 0.0f;
    cam->world_mat.m[0][2] = 0.0f;
    cam->world_mat.m[0][3] = 0.0f;

    cam->world_mat.m[1][0] = 0.0f;
    cam->world_mat.m[1][1] = 1.0f;
    cam->world_mat.m[1][2] = 0.0f;
    cam->world_mat.m[1][3] = 0.0f;

    cam->world_mat.m[2][0] = 0.0f;
    cam->world_mat.m[2][1] = 0.0f;
    cam->world_mat.m[2][2] = 1.0f;
    cam->world_mat.m[2][3] = 0.0f;

    cam->world_mat.m[3][0] = 0.0f;
    cam->world_mat.m[3][1] = 0.0f;
    cam->world_mat.m[3][2] = 0.0f;
    cam->world_mat.m[3][3] = 1.0f;

    /* Initialize extra_mat (+0x5E0) to identity */
    cam->extra_mat.m[0][0] = 1.0f;
    cam->extra_mat.m[0][1] = 0.0f;
    cam->extra_mat.m[0][2] = 0.0f;
    cam->extra_mat.m[0][3] = 0.0f;

    cam->extra_mat.m[1][0] = 0.0f;
    cam->extra_mat.m[1][1] = 1.0f;
    cam->extra_mat.m[1][2] = 0.0f;
    cam->extra_mat.m[1][3] = 0.0f;

    cam->extra_mat.m[2][0] = 0.0f;
    cam->extra_mat.m[2][1] = 0.0f;
    cam->extra_mat.m[2][2] = 1.0f;
    cam->extra_mat.m[2][3] = 0.0f;

    cam->extra_mat.m[3][0] = 0.0f;
    cam->extra_mat.m[3][1] = 0.0f;
    cam->extra_mat.m[3][2] = 0.0f;
    cam->extra_mat.m[3][3] = 1.0f;

    cam->extra_vec[0] = 0.0f;
    cam->extra_vec[1] = 0.0f;
    cam->extra_vec[2] = 0.0f;
    cam->extra_vec[3] = 0.0f;

    cam->mode_flags = 4;

    camera_set_fov(cam, 0, 1.3962635f); /* 80 degrees */
    camera_set_screen(cam, 0, 512.0f, 224.0f, 1.0f, 0.5f);
    camera_set_viewport(cam, 0, 0.0f, 0.0f, 512.0f, 448.0f);
    camera_set_pixel_aspect(cam, 1, 1.0f, 1.1666666f); /* 7/6 */

    *(u32 *)&cam->yaw_angle = 0;
    cam->sector_id = 0;
}
