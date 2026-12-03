/* @orig func_001A9E70 0x001A9E70 */
#include "ps2types.h"

typedef struct Matrix4x4 {
    f32 m[4][4];
} Matrix4x4;

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

static inline void vu0_sub4(f32 *dst, const f32 *a, const f32 *b) {
    s32 i;
    for (i = 0; i < 4; i++) dst[i] = a[i] - b[i];
}

static inline void vu0_norm4(f32 *dst, const f32 *src) {
    f32 x = src[0], y = src[1], z = src[2], w = src[3];
    f32 lsq = ((x * x + y * y) + z * z) + w * w;
    f32 inv = ps2_rsqrtf_rz(lsq);
    dst[0] = x * inv;
    dst[1] = y * inv;
    dst[2] = z * inv;
    dst[3] = w * inv;
}

static inline void vu0_cross(f32 *dst, const f32 *a, const f32 *b) {
    f32 ax = a[0], ay = a[1], az = a[2];
    f32 bx = b[0], by = b[1], bz = b[2];
    dst[0] = ay * bz - az * by;
    dst[1] = az * bx - ax * bz;
    dst[2] = ax * by - ay * bx;
    dst[3] = 0.0f;
}

static inline void vu0_scale4_inplace(f32 *vec, f32 scale) {
    s32 i;
    for (i = 0; i < 4; i++) vec[i] = vec[i] * scale;
}

/*
 * func_001A9E70:
 * Builds an orthonormal-scaled frame matrix in out_mat from start point p1 (a1),
 * end point p2 (a2), and side-axis scale (f12):
 *   1. out_mat->m[3] = *p1 (qword copy)
 *   2. out_mat->m[2] = *p2 - *p1 (unnormalized delta, VU0 vsub.xyzw)
 *   3. fwd = normalize4(out_mat->m[2]) (kept on stack, does not overwrite m[2])
 *   4. Pick axis guide (+Y if |fwd.y| < 0.707, else +X if |fwd.x| < 0.707, else +Z)
 *   5. out_mat->m[0] = normalize4(cross(guide, fwd)) * scale
 *   6. out_mat->m[1] = cross(fwd, out_mat->m[0])
 */
void fx_bolt_build_frame(Matrix4x4 *out_mat, const Vector4 *p1, const Vector4 *p2, f32 scale) {
    f32 guide[4] __attribute__((aligned(16)));
    f32 fwd[4] __attribute__((aligned(16)));

    ps2_copy_qword(out_mat->m[3], p1);
    vu0_sub4(out_mat->m[2], (const f32 *)p2, (const f32 *)p1);
    vu0_norm4(fwd, out_mat->m[2]);

    if (fabsf(fwd[1]) < 0.707f) {
        guide[0] = 0.0f;
        guide[1] = 1.0f;
        guide[2] = 0.0f;
        guide[3] = 0.0f;
    } else if (fabsf(fwd[0]) < 0.707f) {
        guide[0] = 1.0f;
        guide[1] = 0.0f;
        guide[2] = 0.0f;
        guide[3] = 0.0f;
    } else {
        guide[0] = 0.0f;
        guide[1] = 0.0f;
        guide[2] = 1.0f;
        guide[3] = 0.0f;
    }

    vu0_cross(out_mat->m[0], guide, fwd);
    vu0_norm4(out_mat->m[0], out_mat->m[0]);
    vu0_scale4_inplace(out_mat->m[0], scale);
    vu0_cross(out_mat->m[1], fwd, out_mat->m[0]);
}
