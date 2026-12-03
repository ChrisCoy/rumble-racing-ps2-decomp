/* @orig func_0012D050 0x0012D050 */
#include "ps2types.h"
#include "game/camera.h"

extern s32 frustum_test_sphere(f32 *pos, Camera *camera, u32 plane_set, f32 radius);

/**
 * frustum_test_sphere_world - frustum test of an object's bounding sphere given in world space.
 *
 * Transforms the object's centre by camera->view_matrix (+0x40, four rows) with the VU0 macro
 * multiply, optionally writes the resulting depth to *out_z, and returns
 * frustum_test_sphere(centre, camera, plane_set, radius) where radius = obj->sub->factor * scale.
 * Caller: 0016F2A0.
 * @orig func_0012D050
 */
struct SubObj {
    u8 pad[0x58];
    f32 factor;
};

struct Obj {
    u8 pad[0x10];
    struct SubObj *sub;
};

static inline void vu0_mat4_mul_vec(void *out, const void *mat, const void *vec) {
    ps2_vmul_mat4x4_v4((f32 *)out, (const f32 *)mat, (const f32 *)vec);
}

/* $a3 (plane_set) is forwarded as frustum_test_sphere's 3rd int arg; its result is returned ($v0 untouched). */
s32 frustum_test_sphere_world(struct Obj *obj, Camera *camera, f32 *out_z, f32 scale, u32 plane_set) {
    CameraVec4 trans;

    vu0_mat4_mul_vec(&trans, camera->view_matrix, obj);

    if (out_z != NULL) {
        *out_z = trans.z;
    }

    return frustum_test_sphere((f32 *)&trans, camera, plane_set, obj->sub->factor * scale);
}
