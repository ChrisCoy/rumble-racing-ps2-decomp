/* @orig func_001C51F0 0x001C51F0 */
#include "ps2types.h"

extern void camera_build_lookat_basis(f32 *, f32 *, void *); /* func_001553E0 */
extern void camera_rebuild(void *); /* func_00154750 */

extern u8 D_0022871A;

/* Exact VU0 multiply-accumulate on xyz (preserving w) matching original 001C53C4..001C53E0. */
static inline void vu0_madd_xyz(f32 *dst, const f32 *src, f32 scale) {
    dst[0] += src[0] * scale;
    dst[1] += src[1] * scale;
    dst[2] += src[2] * scale;
}

/* Register use and stack layout of the original (frame 0x60): the ratio in $f20 (the only FPR it saves), a1 in $s0, a0 in $s1;
 * f20 at sp+0, s0 at 0x10, s1 at 0x20, ra at 0x30, pos at 0x40, rot at 0x50. GCC kept 1.0f in $f21 across 00154750, and
 * 00121FA0 (below it) saves $f21 where 00160E40 later copies it into the draw state (tree 00191A80). */
register s32 r_s0 __asm__("$16");
register s32 r_s1 __asm__("$17");
register u64 r_ra __asm__("$31");
register u64 r_gp __asm__("$28");
register f32 r_f20 __asm__("$f20");
register f32 rsv_f21 __asm__("$f21");   /* reserved: never allocated, so the caller's value stays in it */

#define G8(off)   (*(volatile u8 *)((u32)r_gp + (off)))
#define G32(off)  (*(volatile u32 *)((u32)r_gp + (off)))
#define GF32(off) (*(volatile f32 *)((u32)r_gp + (off)))

typedef struct {
    f32 f20[4];
    u64 s0[2];
    u64 s1[2];
    u64 ra[2];
    f32 pos[4];
    f32 rot[4];
} Frame1C51F0;

/* 1.0f from its bits: GCC would keep the address of the constant-pool entry in a callee-saved register */
static inline f32 f32_const(u32 bits)
{
    union { u32 u; f32 f; } c;
    __asm__("" : "+r"(bits));
    c.u = bits;
    return c.f;
}
/* index * 4, recomputed at each use as in the original (otherwise GCC keeps it in an extra stack slot) */
static inline s32 x4(s32 v)
{
    __asm__("" : "+r"(v));
    return v << 2;
}
#define F1 f32_const(0x3F800000)

void frontend_cam_update(s32 arg0, s32 arg1, s32 arg2) {
    volatile Frame1C51F0 vfr;
#define fr (*(Frame1C51F0 *)&vfr)
    f32 *cam_state;
    u8 *base;
    u32 angle_idx;
    f32 *trig_tbl;
    f32 *rot_ptr;
    u8 *car;
    u8 *target_car;

    vfr.f20[0] = r_f20;
    vfr.s0[0] = (u64)(s64)r_s0;
    vfr.s0[1] = 0;
    vfr.s1[0] = (u64)(s64)r_s1;
    vfr.s1[1] = 0;
    vfr.ra[0] = r_ra;
    vfr.ra[1] = 0;
    r_s0 = arg1;
    r_s1 = arg0;
    cam_state = (f32 *)((u8 *)&G8(0x34E0) + r_s1 * 12);
    if (arg2 == 1) {
        cam_state[0] += GF32(-0x3D38) * 0.0166f;
    }

    base = (u8 *)G32(0x120C);
    r_f20 = (f32)(*(s32 *)(base + x4(r_s1) + 0x794)) / 15000.0f;
    trig_tbl = (f32 *)G32(0x954);
    angle_idx = (u32)(s32)(cam_state[0] * 2607.5945f);

    if (arg2 == 0 || arg2 == 1) {
        fr.pos[0] = trig_tbl[angle_idx & 0x3FFF] * cam_state[1];
        fr.pos[2] = trig_tbl[(angle_idx + 0x1000) & 0x3FFF] * cam_state[1];
        car = *(u8 **)(base + x4(r_s1) + 0xD8);
        fr.pos[1] = *(f32 *)(car + 0x5D0) + cam_state[2];
        fr.pos[3] = F1;

        if (r_s0 == 2) {
            if (r_s1 != 0) {
                rot_ptr = &GF32(-0x3D10);
            } else {
                rot_ptr = &GF32(-0x3D20);
            }
        } else {
            rot_ptr = &GF32(-0x3D30);
        }

        camera_build_lookat_basis(fr.pos, rot_ptr, *(u8 **)(base + x4(r_s1) + 0xD8) + 0x2C0);
        car = *(u8 **)((u8 *)G32(0x120C) + x4(r_s1) + 0xD8);
        *(f32 *)(car + 0x2F0) = fr.pos[0];
        *(f32 *)(car + 0x2F4) = fr.pos[1];
        *(f32 *)(car + 0x2F8) = fr.pos[2];
        *(f32 *)(car + 0x2FC) = fr.pos[3];

        if (r_s0 == 2) {
            vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2C0), 0.22f);
            vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2D0), 0.065f);
        } else {
            vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2C0), -0.05f * r_f20);
            vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2D0), 0.33f * r_f20);
        }

        base = (u8 *)G32(0x120C);
        if (*(s16 *)base == 0x6A4) {
            if (D_0022871A == 2) {
                car = *(u8 **)(base + x4(r_s1) + 0xD8);
                vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2E0), -0.73f);
            }
        } else if (r_s0 == 1) {
            target_car = *(u8 **)(base + x4(r_s1) + 0x780);
            if (target_car == (u8 *)0 || *(f32 *)(*(u8 **)(target_car + 0xA08) + 0x74) < 0.6f) {
                if (*(s16 *)base != 0x708) {
                    car = *(u8 **)(base + x4(r_s1) + 0xD8);
                    vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2E0), 0.3f * (F1 - r_f20));
                }
            } else {
                car = *(u8 **)(base + x4(r_s1) + 0xD8);
                vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2E0), -0.1f * (F1 - r_f20));
                vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2D0), 0.05f * (F1 - r_f20));
            }
            base = (u8 *)G32(0x120C);
            if (*(s16 *)base == 0x708) {
                car = *(u8 **)(base + x4(r_s1) + 0xD8);
                vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2E0), -0.32f);
                vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2E0), 0.36f);
            }
        }
        camera_rebuild(*(void **)((u8 *)G32(0x120C) + x4(r_s1) + 0xD8));
    } else {
        fr.pos[0] = trig_tbl[angle_idx & 0x3FFF] * cam_state[1];
        fr.pos[2] = trig_tbl[(angle_idx + 0x1000) & 0x3FFF] * cam_state[1];
        car = *(u8 **)(base + x4(r_s1) + 0xD8);
        fr.pos[1] = *(f32 *)(car + 0x5D0) - cam_state[2];
        fr.pos[3] = F1;

        if (r_s0 == 2) {
            if (r_s1 == 0) {
                fr.rot[0] = GF32(-0x3D20);
                fr.rot[1] = GF32(-0x3D1C) - 0.48f;
                fr.rot[2] = GF32(-0x3D18);
                fr.rot[3] = GF32(-0x3D14);
            } else {
                fr.rot[0] = GF32(-0x3D10);
                fr.rot[1] = GF32(-0x3D0C) - 0.365f;
                fr.rot[2] = GF32(-0x3D08);
                fr.rot[3] = GF32(-0x3D04);
            }
        } else {
            fr.rot[0] = GF32(-0x3D30);
            fr.rot[1] = GF32(-0x3D2C) - 0.423f;
            fr.rot[2] = GF32(-0x3D28);
            fr.rot[3] = GF32(-0x3D24);
        }

        camera_build_lookat_basis(fr.pos, fr.rot, *(u8 **)((u8 *)G32(0x120C) + x4(r_s1) + 0xD8) + 0x2C0);
        car = *(u8 **)((u8 *)G32(0x120C) + x4(r_s1) + 0xD8);
        *(f32 *)(car + 0x2D0) = -*(f32 *)(car + 0x2D0);
        *(f32 *)(car + 0x2D4) = -*(f32 *)(car + 0x2D4);
        *(f32 *)(car + 0x2D8) = -*(f32 *)(car + 0x2D8);
        *(f32 *)(car + 0x2DC) = -*(f32 *)(car + 0x2DC);
        *(f32 *)(car + 0x2F0) = fr.pos[0];
        *(f32 *)(car + 0x2F4) = fr.pos[1];
        *(f32 *)(car + 0x2F8) = fr.pos[2];
        *(f32 *)(car + 0x2FC) = fr.pos[3];

        if (r_s0 == 2) {
            vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2C0), 0.22f);
            vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2D0), 0.065f);
        } else {
            vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2C0), -0.05f * r_f20);
            vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2D0), 0.33f * r_f20);

            base = (u8 *)G32(0x120C);
            target_car = *(u8 **)(base + x4(r_s1) + 0x780);
            if (target_car == (u8 *)0 || *(f32 *)(*(u8 **)(target_car + 0xA08) + 0x74) < 0.6f) {
                car = *(u8 **)(base + x4(r_s1) + 0xD8);
                vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2E0), 0.3f * (F1 - r_f20));
            } else {
                car = *(u8 **)(base + x4(r_s1) + 0xD8);
                vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2E0), -0.1f * (F1 - r_f20));
                vu0_madd_xyz((f32 *)(car + 0x2F0), (const f32 *)(car + 0x2D0), 0.05f * (F1 - r_f20));
            }
        }
        camera_rebuild(*(void **)((u8 *)G32(0x120C) + x4(r_s1) + 0xD8));
    }
    r_f20 = vfr.f20[0];
    r_s0 = (s32)vfr.s0[0];
    r_s1 = (s32)vfr.s1[0];
    r_ra = vfr.ra[0];
}
