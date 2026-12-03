/* @orig func_00150EB0 0x00150EB0 */
#include "ps2types.h"

/*
 * func_00150EB0: Ray/box or ray/plane intersection test and normalization.
 * Normalizes vector at param_2 (using VU0 / COP2 vector instructions),
 * checks ray-box bounding intersection, determines the primary colliding face,
 * computes the intersection point in param_4, sets surface normal in param_5,
 * and adds box center offset (param_1) to the result.
 */

static inline void vu0_normalize(f32 *v) {
    f32 x = v[0], y = v[1], z = v[2], w = v[3];
    f32 lsq = ((x * x + y * y) + z * z) + w * w;
    f32 inv = ps2_rsqrtf_rz(lsq);
    v[0] = x * inv;
    v[1] = y * inv;
    v[2] = z * inv;
    v[3] = w * inv;
}

static inline f32 fabsf_custom(f32 val) {
    return fabsf(val);
}

s32 phys_ray_intersect_box(f32 *box, f32 *dir, f32 *start, f32 *hit_pos, f32 *hit_normal) {
    f32 target_bound_x;
    f32 target_bound_y;
    f32 target_bound_z;
    f32 abs_dx;
    f32 abs_dy;
    f32 abs_dz;
    const f32 eps = 0.000244f; /* 0x397fda40 */

    vu0_normalize(dir);

    if (dir[0] > 0.0f) {
        target_bound_x = box[10];
    } else {
        target_bound_x = -box[10];
    }

    if (dir[1] > 0.0f) {
        target_bound_y = box[11];
    } else {
        target_bound_y = -box[11];
    }

    if (dir[2] > 0.0f) {
        target_bound_z = box[12];
    } else {
        target_bound_z = -box[12];
    }

    abs_dx = fabsf_custom(dir[0]);
    abs_dy = fabsf_custom(dir[1]);
    abs_dz = fabsf_custom(dir[2]);

    if (abs_dy < eps && abs_dz < eps) {
        /* X-axis collision check */
        if (abs_dx < eps) {
            return 0;
        }
        f32 t = (target_bound_x - start[0]) / dir[0];
        hit_pos[0] = target_bound_x;
        hit_pos[1] = start[1] + t * dir[1];
        hit_pos[2] = start[2] + t * dir[2];

        hit_normal[0] = (dir[0] > 0.0f) ? 1.0f : -1.0f;
        hit_normal[1] = 0.0f;
        hit_normal[2] = 0.0f;
        hit_normal[3] = 0.0f;
    } else if (abs_dx >= eps || abs_dz >= eps) {
        if (abs_dx < eps && abs_dy < eps) {
            /* Z-axis collision check */
            if (abs_dz < eps) {
                return 0;
            }
            f32 t = (target_bound_z - start[2]) / dir[2];
            hit_pos[0] = start[0] + t * dir[0];
            hit_pos[1] = start[1] + t * dir[1];
            hit_pos[2] = target_bound_z;

            hit_normal[0] = 0.0f;
            hit_normal[1] = 0.0f;
            hit_normal[2] = (dir[2] > 0.0f) ? 1.0f : -1.0f;
            hit_normal[3] = 0.0f;
        } else {
            f32 diff_x = (dir[0] > 0.0f) ? (box[10] - start[0]) : (start[0] + box[10]);
            f32 diff_y = (dir[1] > 0.0f) ? (box[11] - start[1]) : (start[1] + box[11]);
            f32 diff_z = (dir[2] > 0.0f) ? (box[12] - start[2]) : (start[2] + box[12]);

            if ((diff_z * abs_dx - diff_x * abs_dz) < 0.0f) {
                if ((diff_y * abs_dz - diff_z * abs_dy) > 0.0f) {
                    /* Z-axis collision check */
                    if (abs_dz < eps) {
                        return 0;
                    }
                    f32 t = (target_bound_z - start[2]) / dir[2];
                    hit_pos[0] = start[0] + t * dir[0];
                    hit_pos[1] = start[1] + t * dir[1];
                    hit_pos[2] = target_bound_z;

                    hit_normal[0] = 0.0f;
                    hit_normal[1] = 0.0f;
                    hit_normal[2] = (dir[2] > 0.0f) ? 1.0f : -1.0f;
                    hit_normal[3] = 0.0f;
                    goto finish;
                }
            } else if ((diff_x * abs_dy) < (diff_y * abs_dx)) {
                /* X-axis collision check */
                if (abs_dx < eps) {
                    return 0;
                }
                f32 t = (target_bound_x - start[0]) / dir[0];
                hit_pos[0] = target_bound_x;
                hit_pos[1] = start[1] + t * dir[1];
                hit_pos[2] = start[2] + t * dir[2];

                hit_normal[0] = (dir[0] > 0.0f) ? 1.0f : -1.0f;
                hit_normal[1] = 0.0f;
                hit_normal[2] = 0.0f;
                hit_normal[3] = 0.0f;
                goto finish;
            }

            /* Y-axis collision check */
            if (abs_dy < eps) {
                return 0;
            }
            f32 t = (target_bound_y - start[1]) / dir[1];
            hit_pos[0] = start[0] + t * dir[0];
            hit_pos[1] = target_bound_y;
            hit_pos[2] = start[2] + t * dir[2];

            hit_normal[0] = 0.0f;
            hit_normal[1] = (dir[1] > 0.0f) ? 1.0f : -1.0f;
            hit_normal[2] = 0.0f;
            hit_normal[3] = 0.0f;
        }
    } else {
        /* Y-axis collision check */
        if (abs_dy < eps) {
            return 0;
        }
        f32 t = (target_bound_y - start[1]) / dir[1];
        hit_pos[0] = start[0] + t * dir[0];
        hit_pos[1] = target_bound_y;
        hit_pos[2] = start[2] + t * dir[2];

        hit_normal[0] = 0.0f;
        hit_normal[1] = (dir[1] > 0.0f) ? 1.0f : -1.0f;
        hit_normal[2] = 0.0f;
        hit_normal[3] = 0.0f;
    }

finish:
    hit_pos[0] += box[0];
    hit_pos[1] += box[1];
    hit_pos[2] += box[2];
    hit_pos[3] = 1.0f;

    return 1;
}
