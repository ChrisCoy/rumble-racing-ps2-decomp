/* @orig func_0012D0C0 0x0012D0C0 */
#include "ps2types.h"
#include "game/camera.h"

/**
 * frustum_test_sphere - classify a sphere against the view frustum of a Camera object.
 *
 * pos        centre in camera space: x, y, z with z = depth (planes: z * -c0 + x * c1 and z * -c2 + y * c3)
 * camera     Camera object: near_limit (+0x4AC), frustum_planes[0..2] (+0x4C0/+0x4D0/+0x4E0)
 * plane_set  0, 1 or 2 picks frustum_planes[plane_set] (any other value leaves c0..c3 as caller's $f1..$f4)
 * radius     sphere radius
 *
 * Returns 1 = outside (culled), 0 = inside, 2 = crosses a side plane, 3 = crosses the near plane (wins over 2).
 * 8 callers: frustum_test_sphere_world, 134110, 1346D0, 134890, 161DC0, 168580 ...
 * @orig func_0012D0C0
 */
s32 frustum_test_sphere(f32 *pos, Camera *camera, u32 plane_set, f32 radius) {
    f32 z = pos[2];
    f32 sumZ = z + radius;
    f32 limitMin;
    f32 c0, c1, c2, c3;
    f32 term0, term1, val;
    s32 state = 0;                                  /* paddub v0,zero,zero at 0x12D110 */

    /* plane_set not 0/1/2: the original (0x12D128) uses whatever the caller left in $f1..$f4 as c0..c3.
       C cannot name those registers, so read them before anything else runs. */
    {
        register f32 f1_in __asm__("$f1");
        register f32 f2_in __asm__("$f2");
        register f32 f3_in __asm__("$f3");
        register f32 f4_in __asm__("$f4");
        __asm__ volatile("" : "=f"(f1_in), "=f"(f2_in), "=f"(f3_in), "=f"(f4_in));
        c0 = f1_in;
        c1 = f2_in;
        c2 = f3_in;
        c3 = f4_in;
    }

    if (!(sumZ <= 2048.0f)) {                       /* c.ole + bc1t */
        return 1;
    }

    limitMin = camera->near_limit;
    if (sumZ < limitMin) {
        return 1;
    }

    plane_set &= 0xff;
    if (plane_set == 2) {
        c0 = camera->frustum_planes[2].x;
        c1 = camera->frustum_planes[2].y;
        c2 = camera->frustum_planes[2].z;
        c3 = camera->frustum_planes[2].w;
    } else if (plane_set == 1) {
        c1 = camera->frustum_planes[1].y;
        c2 = camera->frustum_planes[1].z;
        c3 = camera->frustum_planes[1].w;
        c0 = camera->frustum_planes[1].x;
    } else if (plane_set == 0) {
        c1 = camera->frustum_planes[0].y;
        c2 = camera->frustum_planes[0].z;
        c3 = camera->frustum_planes[0].w;
        c0 = camera->frustum_planes[0].x;
    }

    /* plane pair 1: x */
    term1 = z * -c0;                    /* f5 */
    term0 = pos[0] * c1;                /* f1 */
    val = term0 + term1;
    if (!(val < radius)) return 1;
    val = -val;
    if (val <= radius) state = 2;       /* c.ole + bc1f skips the store when false */

    val = -term0 + term1;
    if (!(val < radius)) return 1;
    val = -val;
    if (val <= radius) state = 2;

    /* plane pair 2: y */
    term1 = z * -c2;                    /* f2 */
    term0 = pos[1] * c3;                /* f1 */
    val = term0 + term1;
    if (!(val < radius)) return 1;
    val = -val;
    if (val <= radius) state = 2;

    val = -term0 + term1;
    if (!(val < radius)) return 1;
    val = -val;
    if (val <= radius) state = 2;

    if ((u8)state != 1) {
        if ((z - radius) <= limitMin) {
            state = 3;
        }
    }

    return state;
}
