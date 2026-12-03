/* @orig func_0014AFE0 0x0014AFE0 */
#include "ps2types.h"

extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal); /* func_00162670 */
extern u8 *actor_create(void *desc); /* func_0016C150 */
extern void render_obj_init(void *dst, void *src, s32 flags); /* func_00168230 */
extern void *phys_obj_create(void *params); /* func_0014A630 */

#define D_001EA780 ((u8 *)(ps2_gp - 28528))

static inline void mul_mat4_vec4(f32 *dst, const f32 *m, const f32 *v) {
    f32 x = v[0], y = v[1], z = v[2], w = v[3];
    dst[0] = m[0] * x + m[4] * y + m[8]  * z + m[12] * w;
    dst[1] = m[1] * x + m[5] * y + m[9]  * z + m[13] * w;
    dst[2] = m[2] * x + m[6] * y + m[10] * z + m[14] * w;
    dst[3] = m[3] * x + m[7] * y + m[11] * z + m[15] * w;
}

void *phys_prop_spawn(u8 *a0, u8 *a1, f32 *a2, f32 *a3, s32 t0, u8 *t1, s32 t2) {
    u8 *s5 = a0;
    u8 *s4 = a1;
    f32 *s3 = a2;
    f32 *s2 = a3;
    s32 s1_cfg = t0;
    u8 *s0 = t1;
    s32 s7 = t2;
    u16 *poly = NULL;
    u8 *cfg;
    u8 *obj;
    u8 desc_buf[0x50];
    u8 local_params[0x60] __attribute__((aligned(16)));

    track_query_ground(&poly, s3, NULL);
    if (poly == NULL) {
        return NULL;
    }

    if (s1_cfg >= 0) {
        cfg = D_001EA780 + s1_cfg * 72;
    } else if (s0 != NULL || s7 != 0) {
        cfg = NULL;
    } else {
        cfg = D_001EA780;
    }

    *(u32 *)(desc_buf + 0x00) = 0x001BDB80u;
    *(u32 *)(desc_buf + 0x04) = 0;
    *(u32 *)(desc_buf + 0x08) = (u32)(desc_buf + 0x10);
    *(u32 *)(desc_buf + 0x0C) = 0;
    *(u32 *)(desc_buf + 0x10) = 1000;
    desc_buf[0x14] = 2;
    desc_buf[0x2C] = 0;
    desc_buf[0x2D] = 0;
    desc_buf[0x2E] = 0;
    desc_buf[0x2F] = 0;
    desc_buf[0x30] = 0;
    desc_buf[0x31] = 0;
    *(u32 *)(desc_buf + 0x24) = 8;
    if (cfg == NULL || (*(u32 *)cfg & 0x20) != 0) {
        *(u32 *)(desc_buf + 0x24) |= 4;
    }
    *(s16 *)(desc_buf + 0x28) = (cfg != NULL) ? *(s16 *)(cfg + 6) : 1;
    *(s16 *)(desc_buf + 0x2A) = 0;
    *(s16 *)(desc_buf + 0x32) = 0;
    *(f32 *)(desc_buf + 0x18) = s3[0];
    *(f32 *)(desc_buf + 0x1C) = s3[1];
    *(f32 *)(desc_buf + 0x20) = s3[2];
    desc_buf[0x38] = (u8)s1_cfg;
    desc_buf[0x39] = 0xFF;
    *(s16 *)(desc_buf + 0x3A) = 0;
    *(s16 *)(desc_buf + 0x3C) = 0;
    *(s16 *)(desc_buf + 0x3E) = 0;
    *(s16 *)(desc_buf + 0x36) = 0;
    *(s16 *)(desc_buf + 0x34) = 0;

    obj = actor_create(desc_buf);
    if (obj == NULL) {
        return NULL;
    }

    *(u32 *)(obj + 0xA4) = 0;
    {
        s32 flags = 0;
        if (s5 != NULL && (*(u32 *)(s5 + 0x78) & 0x40) != 0) {
            flags = 49;
        }
        render_obj_init(obj + 0x10, s4, flags);
    }

    if (s5 != NULL) {
        u128 *dst = (u128 *)(obj + 0x10);
        const u128 *src = (const u128 *)s5;
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
    }

    if (s7 != 0) {
        *(u32 *)(obj + 0xA8) = 0;
        if (*(u32 *)(obj + 0x80) != 0) {
            f32 h = track_query_ground((u16 **)(obj + 0xB4), (f32 *)(obj + 0x40), (f32 *)(obj + 0x20));
            if (*(u32 *)(obj + 0xB4) != 0) {
                f32 *r0 = (f32 *)(obj + 0x10);
                f32 *r1 = (f32 *)(obj + 0x20);
                f32 *r2 = (f32 *)(obj + 0x30);
                f32 *r3 = (f32 *)(obj + 0x40);
                f32 lsq, inv;
                u8 *geom;
                f32 f0;
                f32 negv[4];

                r2[0] = r0[1] * r1[2] - r0[2] * r1[1];
                r2[1] = r0[2] * r1[0] - r0[0] * r1[2];
                r2[2] = r0[0] * r1[1] - r0[1] * r1[0];
                r2[3] = 0.0f;

                lsq = r2[0] * r2[0] + r2[1] * r2[1] + r2[2] * r2[2] + r2[3] * r2[3];
                inv = ps2_rsqrt_div_rz(1.0f, lsq);
                r2[0] *= inv;
                r2[1] *= inv;
                r2[2] *= inv;
                r2[3] *= inv;

                r0[0] = r1[1] * r2[2] - r1[2] * r2[1];
                r0[1] = r1[2] * r2[0] - r1[0] * r2[2];
                r0[2] = r1[0] * r2[1] - r1[1] * r2[0];
                r0[3] = 0.0f;

                r3[1] = h;
                geom = *(u8 **)(obj + 0x80);
                f0 = *(f32 *)(geom + 0x44);
                r3[0] += r1[0] * f0;
                r3[1] += r1[1] * f0;
                r3[2] += r1[2] * f0;

                negv[0] = -(*(f32 *)(geom + 0x30));
                negv[1] = -(*(f32 *)(geom + 0x34));
                negv[2] = -(*(f32 *)(geom + 0x38));
                negv[3] = *(f32 *)(geom + 0x3C);
                mul_mat4_vec4(r3, r0, negv);
            }
        }
        *(f32 *)(obj + 0xF4) = (cfg != NULL) ? *(f32 *)(cfg + 0x14) : 0.0f;
        if (cfg != NULL && (*(u32 *)cfg & 0x10) != 0) {
            *(u32 *)(obj + 0xF0) |= 0x38;
        }
    } else {
        void *res;
        if (s0 == NULL) {
            f32 f3 = 4.448f * (*(f32 *)(cfg + 0x18));
            f32 f2 = 209.97f * f3;
            f32 f1 = 0.0009765625f * f2;
            f32 dens = f1 / 2.0115292f;
            local_params[0x20] = cfg[4];
            *(f32 *)(local_params + 0x30) = 1.0f;
            *(f32 *)(local_params + 0x34) = 1.0f;
            *(f32 *)(local_params + 0x38) = 1.0f;
            *(f32 *)(local_params + 0x3C) = 1.0f;
            *(f32 *)(local_params + 0x40) = dens;
            *(f32 *)(local_params + 0x44) = *(f32 *)(cfg + 0x08);
            *(f32 *)(local_params + 0x48) = *(f32 *)(cfg + 0x0C);
            *(f32 *)(local_params + 0x4C) = *(f32 *)(cfg + 0x10);
            *(f32 *)(local_params + 0x50) = *(f32 *)(cfg + 0x14);
            *(u32 *)(local_params + 0x54) = (*(u32 *)cfg & 8) ? 2u : 0u;
            if (*(u32 *)cfg & 0x10) {
                *(u32 *)(obj + 0xF0) |= 0x38;
            }
            s0 = local_params;
        }
        *(f32 *)(obj + 0xF4) = 2.0f;
        *(u32 *)(s0 + 0x00) = (u32)(obj + 0x10);
        *(u32 *)(s0 + 0x04) = (u32)s4;
        *(u32 *)(s0 + 0x08) = (u32)(obj + 0xB4);
        *(u128 *)(s0 + 0x10) = *(const u128 *)s3;

        res = phys_obj_create(s0);
        if (res == NULL) {
            *(u32 *)(obj + 0xD4) &= ~4u;
            *(s16 *)(obj + 0xC4) = -1;
            *(u32 *)(obj + 0xA8) = 0;
            *(u32 *)(obj + 0x80) = 0;
            *(s32 *)(obj + 0xB0) = -1;
            return NULL;
        }
        *(void **)(obj + 0xA8) = res;
        if (s2 != NULL) {
            u8 *subc = *(u8 **)((u8 *)res + 0x0C);
            *(u128 *)(subc + 0x60) = *(const u128 *)s2;
        }
        *(void **)((u8 *)res + 0x40) = obj;
    }

    mul_mat4_vec4((f32 *)(obj + 0x50), (const f32 *)(obj + 0x10), (const f32 *)(*(u8 **)(obj + 0x80) + 0x50));
    return obj;
}
