/* @orig func_0014F3A0 0x0014F3A0 */
#include "ps2types.h"

extern u16 *track_raycast_walls(void *a0, void *a1, f32 *out_normal);
extern void phys_ray_intersect_box(void *a0, f32 *a1, f32 *a2, f32 *a3, f32 *t0);
extern s32 track_collide_obb_terrain(void *a0, void *a1, f32 *a2, void *a3);
extern void phys_solve_wall_contacts(void *a0, void *a1, s32 a2, void *a3, void *t0, void *t1, void *t2, f32 f12);

static inline void mul_mat3T_vec3(f32 *dst, const f32 *m, const f32 *v) {
    dst[0] = m[0] * v[0] + m[1] * v[1] + m[2]  * v[2];
    dst[1] = m[4] * v[0] + m[5] * v[1] + m[6]  * v[2];
    dst[2] = m[8] * v[0] + m[9] * v[1] + m[10] * v[2];
    dst[3] = v[3]; /* VU0 microprogram 0x160: MOVE.w vf10, vf9 */
}

/* The original's buffers live at fixed spots in its 736-byte frame and several lanes are never written: the w of
 * sp+656 (vsub.xyz) and sp+124 (box w). VU0 0x160 passes the stale w on to 00150EB0, whose normalize uses all four
 * lanes. frame_parity makes C $sp == original $sp and pads the frame at the top, so with no local arrays (a tiny
 * GCC frame) the original's stale bytes are still in place at $sp+N and are used directly. */
#define SPBUF(T, off) ((T)(sp_base + (off)))

void phys_box_test_walls(void *arg0, void *arg1) {
    u8 *s3 = (u8 *)arg0;
    u8 *s2 = (u8 *)arg1;
    u8 *s1 = s3 + 0x80;
    u8 *sp_base;
    f32 *normal_out;
    u16 *poly;

    sp_base = (__typeof__(sp_base))__builtin_stack_address(); __asm__ volatile("" : "+r"(sp_base));   /* opaque $sp: no visible N($sp) for frame_parity */
    normal_out = SPBUF(f32 *, 640);

    *(u16 *)(s3 + 0xa0) = 0;
    *(u32 *)(s3 + 0xa4) = 0;
    *(u8  *)(s3 + 0xa2) = 0;
    *(u32 *)(s3 + 0xac) = 0;
    *(u128 *)(s1 + 0x00) = (u128){ 0, 0 };
    *(u128 *)(s1 + 0x10) = (u128){ 0, 0 };

    poly = track_raycast_walls(s2 + 0xd0, s3 + 0x130, normal_out);
    if (poly != NULL) {
        f32 *v656 = SPBUF(f32 *, 656);
        f32 *v672 = SPBUF(f32 *, 672);
        f32 *zero_v = SPBUF(f32 *, 688);
        f32 *v704 = SPBUF(f32 *, 704);
        f32 *v720 = SPBUF(f32 *, 720);
        const f32 *pos = (const f32 *)(s2 + 0xd0);
        const f32 *ref = (const f32 *)(s3 + 0x130);
        const f32 *mat = (const f32 *)(s2 + 0xa0);
        const f32 *tri_v0;
        f32 dot;

        *(u128 *)zero_v = (u128){ 0, 0 };
        v656[0] = pos[0] - ref[0];
        v656[1] = pos[1] - ref[1];
        v656[2] = pos[2] - ref[2];

        mul_mat3T_vec3(v672, mat, v656);
        phys_ray_intersect_box(s3 + 0x10, v672, zero_v, v656, v704);
        mul_mat3T_vec3(v672, mat, v656);

        v720[0] = v672[0] + pos[0];
        v720[1] = v672[1] + pos[1];
        v720[2] = v672[2] + pos[2];
        v720[3] = v672[3] + pos[3];

        tri_v0 = (const f32 *)((const u8 *)GP32(0x820) + ((u32)(*poly) << 4));
        v656[0] = tri_v0[0] - v720[0];
        v656[1] = tri_v0[1] - v720[1];
        v656[2] = tri_v0[2] - v720[2];

        dot = (v656[0] * normal_out[0] + v656[1] * normal_out[1]) + v656[2] * normal_out[2];
        if (dot < 0.0f) {
            normal_out[0] = -normal_out[0];
            normal_out[1] = -normal_out[1];
            normal_out[2] = -normal_out[2];
        }

        if (dot > *(f32 *)(s1 + 0x24)) {
            *(f32 *)(s1 + 0x24) = dot;
        }

        {
            f32 *p0 = (f32 *)(s1 + 0x00);
            f32 *p1 = (f32 *)(s1 + 0x10);
            p0[0] += v720[0]; p0[1] += v720[1]; p0[2] += v720[2]; p0[3] += v720[3];
            p1[0] += normal_out[0]; p1[1] += normal_out[1]; p1[2] += normal_out[2]; p1[3] += normal_out[3];
        }
        *(s16 *)(s1 + 0x20) += 1;
    } else {
        f32 *box = SPBUF(f32 *, 112);
        u8 *contacts = SPBUF(u8 *, 128);
        s32 count;

        box[0] = *(f32 *)(s3 + 0x38);
        box[1] = *(f32 *)(s3 + 0x3c);
        box[2] = *(f32 *)(s3 + 0x40);

        count = track_collide_obb_terrain(s2 + 0xa0, s3 + 0x10, box, contacts);
        if (count != 0) {
            s32 i;
            *(u8 *)(s1 + 0x23) = (*(u8 **)(contacts + 48))[5];
            phys_solve_wall_contacts(s1, contacts, count, s2 + 0xd0, s3 + 0x130, s2 + 0x60, s2 + 0x80, *(f32 *)(s3 + 0x78));
            for (i = 0; i < count; i++) {
                u8 surf = (*(u8 **)(contacts + i * 64 + 48))[5];
                if (surf == 0 || (surf >= 3 && surf <= 7) || surf == 14 || surf == 15 || surf == 18) {
                    *(u32 *)(s1 + 0x2c) |= 2u;
                }
            }
        }
    }
}
