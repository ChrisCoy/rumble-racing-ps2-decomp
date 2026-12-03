/* @orig func_00154750 0x00154750 */
#include "ps2types.h"
#include "game/camera.h"

extern void camera_build_view_matrix(Camera *cam);           /* naked callee: reads $a0 */
extern void camera_build_proj_main(Camera *cam); /* func_00154540 */
extern void camera_build_proj_clip(Camera *cam); /* func_001545F0 */
extern void camera_build_proj_guard(Camera *cam); /* func_00154690 */
extern void camera_build_frustum_planes(Camera *cam); /* func_00154120 */
extern void camera_set_model_matrix(Camera *cam, void *mtx); /* func_00154E30 */
extern f32  math_atanf(f32 x); /* atanf */

/**
 * camera_rebuild - rebuild all derived camera matrices and update yaw heading (+0x5B0).
 *
 * Calls the 5 matrix/frustum builders (001542E0, 4540, 45F0, 4690, 4120), resets the model
 * matrix to identity via camera_set_model_matrix(cam, NULL), and computes yaw_angle in [0, 2*pi)
 * from world_mat row 0 (x = +0x2C0, z = +0x2C8).
 * 12 callers.
 * @orig func_00154750
 */
void camera_rebuild(Camera *cam)
{
    f32 z;
    f32 x;
    f32 angle;

    camera_build_view_matrix(cam);
    camera_build_proj_main(cam);
    camera_build_proj_clip(cam);
    camera_build_proj_guard(cam);
    camera_build_frustum_planes(cam);
    camera_set_model_matrix(cam, 0);

    z = cam->world_mat.m[0][2];
    x = cam->world_mat.m[0][0];

    if (z == 0.0f) {
        if (x < 0.0f) {
            angle = -1.57079637f; /* -pi/2 */
        } else {
            angle = 1.57079637f;  /* +pi/2 */
        }
    } else {
        f32 ratio = x / z;
        if (z < 0.0f) {
            if (x < 0.0f) {
                angle = math_atanf(ratio) - 3.14159274f; /* -pi */
            } else {
                angle = math_atanf(ratio) + 3.14159274f; /* +pi */
            }
        } else {
            angle = math_atanf(ratio);
        }
    }

    cam->yaw_angle = angle;
    angle -= 1.57079637f; /* -pi/2 */
    cam->yaw_angle = angle;

    if (angle < 0.0f) {
        angle += 6.28318548f; /* +2*pi */
        cam->yaw_angle = angle;
    }
}
