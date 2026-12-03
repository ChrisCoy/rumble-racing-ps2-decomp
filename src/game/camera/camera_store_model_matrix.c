/* @orig func_00155030 0x00155030 */
#include "ps2types.h"
#include "game/camera.h"

typedef struct Mat4Quad {
    u128 row[4];
} Mat4Quad;

extern Camera *g_camera; /* D_001F1AA0 */

/**
 * camera_store_model_matrix - store a 4x4 matrix (or identity if NULL) into cam->model_matrix (+0x3C0).
 *
 * Defaults `cam` to g_camera when NULL.
 * 4 callers (func_00168580, func_0016A910, func_001B4680, func_001CDED0).
 * @orig func_00155030
 */
void camera_store_model_matrix(Camera *cam, const Mat4Quad *src) {
    if (cam == NULL) {
        cam = g_camera;
    }

    if (src != NULL) {
        cam->model_matrix[0] = src->row[0];
        cam->model_matrix[1] = src->row[1];
        cam->model_matrix[2] = src->row[2];
        cam->model_matrix[3] = src->row[3];
    } else {
        static const Mat4Quad s_identity = {
            .row = {
                (u128){0x3F800000ULL, 0},
                (u128){0x3F800000ULL << 32, 0},
                (u128){0, 0x3F800000ULL},
                (u128){0, 0x3F800000ULL << 32}
            }
        };
        cam->model_matrix[0] = s_identity.row[0];
        cam->model_matrix[1] = s_identity.row[1];
        cam->model_matrix[2] = s_identity.row[2];
        cam->model_matrix[3] = s_identity.row[3];
    }
}
