#include "ps2types.h"

extern void math_build_perspective_mtx(f32 *matrix, f32 fov, f32 zNear, f32 zFar, f32 aspectX, f32 aspectY);

/* Stack layout matches the original (frame 0x40: s0@0, s1@0x10, s2@0x20, ra@0x30). */
register u64 r_s0 __asm__("$16");
register u64 r_s1 __asm__("$17");
register u64 r_s2 __asm__("$18");
register u64 r_ra __asm__("$31");

/*
 * camera_build_proj_clip (@orig func_001545F0)
 *
 * Builds the GS 2048x2047 guardband clipping projection (+0x340) and
 * view-projection (+0x200) matrices.
 */
void camera_build_proj_clip(u8 *cam)
{
    volatile u64 save[8];
    s32 c;

    save[0] = r_s0;
    save[1] = 0;
    save[2] = r_s1;
    save[3] = 0;
    save[4] = r_s2;
    save[5] = 0;
    save[6] = r_ra;
    save[7] = 0;

    r_s2 = (u64)(s64)(s32)cam;
    math_build_perspective_mtx((f32 *)(cam + 0x340), *(f32 *)(cam + 0x468), *(f32 *)(cam + 0x4ac), 2048.0f, 2047.0f, 2047.0f);

    r_s0 = r_s2 + 0x200;
    r_s1 = r_s2 + 0x340;
    for (c = 0; c < 4; c++) {
        ps2_vmul_mat4x4_v4((f32 *)(u32)r_s0 + c * 4, (const f32 *)(u32)r_s1, (const f32 *)((u32)r_s2 + 0x180) + c * 4);
    }

    r_s0 = save[0];
    r_s1 = save[2];
    r_s2 = save[4];
    r_ra = save[6];
}
