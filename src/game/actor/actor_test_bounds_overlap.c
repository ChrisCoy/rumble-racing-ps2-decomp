/* @orig func_0016DAE0 0x0016DAE0 */
#include "ps2types.h"

extern s32 actor_test_sphere_aabb(void *a0, f32 *a1, f32 f12); /* func_0016DFE0 */
extern s32 actor_test_obb_axes(f32 *mat, void *a1, void *a2); /* func_0016DDA0 */

static inline void mat4_mul_vec4(f32 *dst, const f32 *m, const f32 *v) {
    dst[0] = m[0] * v[0] + m[4] * v[1] + m[8]  * v[2] + m[12] * v[3];
    dst[1] = m[1] * v[0] + m[5] * v[1] + m[9]  * v[2] + m[13] * v[3];
    dst[2] = m[2] * v[0] + m[6] * v[1] + m[10] * v[2] + m[14] * v[3];
    dst[3] = m[3] * v[0] + m[7] * v[1] + m[11] * v[2] + m[15] * v[3];
}

u32 actor_test_bounds_overlap(void *arg0, void *arg1) {
    u8 *a0 = (u8 *)arg0;
    u8 *a1 = (u8 *)arg1;
    void *s0 = *(void **)(a0 + 0x70);
    void *s1 = *(void **)(a1 + 0x70);
    u32 mask = ((s0 != NULL) ? 1u : 0u) | ((s1 != NULL) ? 2u : 0u);
    f32 inv[16];
    f32 rel[16];
    f32 rel_inv[16];
    f32 v[4];

    if (mask == 0u) {
        return 0x00010001u;
    }
    if (mask == 1u) {
        ps2_vinv_mat4x4(inv, (const f32 *)a0);
        mat4_mul_vec4(v, inv, (const f32 *)(a1 + 0x40));
        return actor_test_sphere_aabb(s0, v, *(f32 *)(a1 + 0x64)) ? 0x40000001u : 0u;
    }
    if (mask == 2u) {
        ps2_vinv_mat4x4(inv, (const f32 *)a1);
        mat4_mul_vec4(v, inv, (const f32 *)(a0 + 0x40));
        return actor_test_sphere_aabb(s1, v, *(f32 *)(a0 + 0x64)) ? 0x00018000u : 0u;
    }
    if (mask == 3u) {
        ps2_vinv_mat4x4(inv, (const f32 *)a1);
        ps2_vmul_mat4x4(rel, inv, (const f32 *)a0);
        if (!actor_test_obb_axes(rel, s0, s1)) {
            return 0u;
        }
        ps2_vinv_mat4x4(rel_inv, rel);
        return actor_test_obb_axes(rel_inv, s1, s0) ? 1u : 0u;
    }
    return 0u;
}
