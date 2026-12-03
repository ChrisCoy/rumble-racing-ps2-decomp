/* @orig func_001C25B0 0x001C25B0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 math_rand_next_a(void);
extern void *heap_alloc(s32 size, s32 type, s32 align);
extern void math_matrix_to_euler(void *param_1, f32 *out_x, f32 *out_y, f32 *out_z);
extern f32 track_query_ground(void *param_1, void *param_2, void *param_3);
extern void util_mem_copy(void *dst, void *src, s32 size);

/*
 * Helper static inline to produce random float in range [base, base + range]
 * matching the assembly sequence:
 *   val = func_00127ED0();
 *   f = ((val & 0x7fffff) | 0x3f800000) - 1.0f;
 *   return base + range * f;
 */
static inline f32 rand_float(f32 base, f32 range) {
    u32 val = (u32)math_rand_next_a();
    union {
        u32 u;
        f32 f;
    } pun;
    pun.u = (val & 0x7fffff) | 0x3f800000;
    return base + range * (pun.f - 1.0f);
}

static inline void vu0_sub_norm(f32 *dst, const f32 *src, const f32 *ref) {
    f32 x = src[0] - ref[0];
    f32 y = src[1] - ref[1];
    f32 z = src[2] - ref[2];
    f32 w = src[3] - ref[3];
    f32 lsq = ((x * x + y * y) + z * z) + w * w;
    f32 inv = ps2_rsqrtf_rz(lsq);
    dst[0] = x * inv;
    dst[1] = y * inv;
    dst[2] = z * inv;
    dst[3] = w * inv;
}

/*
 * func_001C25B0
 *
 * Allocates and initializes track/particle/spline transform buffers based on
 * the track segment count. Transforms vertex coordinates using VU0/vector operations,
 * sets up randomized offsets, evaluates track collision/elevation data via func_00162670,
 * and copies the transformed buffer.
 */
void *debris_init_pieces(void **param_1) {
    u8 *src_obj = (u8 *)*param_1;
    u8 *sub_obj = *(u8 **)(src_obj + 0x70);
    u8 *inner = *(u8 **)(sub_obj + 0x68);
    s32 count = *(s32 *)(inner + 8);

    s32 elem_size = (count * 3) << 7; /* count * 0x180 */
    s32 buffer_size = elem_size + 0x120;
    s32 total_alloc = buffer_size * 2 + 0x100 + (count << 8) * 3;

    u8 *obj = (u8 *)heap_alloc(total_alloc, 2, 0x40);
    if (obj == NULL) {
        return NULL;
    }

    u8 *buf0 = obj + 0x100;
    u8 *buf1 = buf0 + buffer_size;
    u8 *buf2 = buf1 + buffer_size;

    *(void **)(obj + 0x20) = buf0;
    *(void **)(obj + 0x28) = buf1;
    *(void **)(obj + 0xf0) = buf2;

    {
        const u32 *src30 = (const u32 *)(src_obj + 0x30);
        u32 *dst10 = (u32 *)(obj + 0x10);
        dst10[0] = src30[0];
        dst10[1] = src30[1];
        dst10[2] = src30[2];
        dst10[3] = src30[3];
    }

    *(void **)(obj + 0x08) = sub_obj;
    s32 total_points = count * 24;
    *(s32 *)(obj + 0x0c) = total_points;

    *(void **)(obj + 0x24) = buf0 + total_points * 16;
    *(void **)(obj + 0x2c) = buf1 + total_points * 16;

    *(void **)(obj + 0x04) = param_1[1];

    f32 stack_vec[3];
    math_matrix_to_euler(src_obj, &stack_vec[0], &stack_vec[1], &stack_vec[2]);

    f32 *param_f = (f32 *)param_1;
    f32 base0 = param_f[12];
    f32 range0 = param_f[13];

    for (s32 i = 0; i < 6; i++) {
        f32 *out = (f32 *)(obj + i * 32);
        out[12] = stack_vec[0];
        out[13] = stack_vec[1];
        out[14] = stack_vec[2];
        *(s32 *)&out[15] = 0;

        out[16] = rand_float(base0, range0);
        out[17] = rand_float(base0, range0);
        out[18] = rand_float(base0, range0);
        *(s32 *)&out[19] = 0;
    }

    /* Transform segment points using VU0 macro mode */
    s32 pt_idx = 0;
    for (s32 seg = 0; seg < *(s32 *)(*(u8 **)(*(u8 **)(obj + 8) + 0x68) + 8); seg++) {
        for (s32 pt = 0; pt < 24; pt++) {
            u8 *m_src = *(u8 **)param_1;
            u8 *v_src = *(u8 **)(*(u8 **)(obj + 8) + 0x68) + seg * 0x7f0 + pt * 0x10 + 0x680;
            u8 *dst = buf0 + pt_idx * 16;

            ps2_vmul_mat4x4_v4((f32 *)dst, (const f32 *)m_src, (const f32 *)v_src);
            pt_idx++;
        }
    }

    u32 flags = *(u32 *)(obj + 4);
    if ((flags & 4) == 0 && (flags & 2) == 0) {
        f32 base1 = param_f[8];
        f32 range1 = param_f[9];
        f32 base2 = param_f[10];
        f32 range2 = param_f[11];

        for (s32 i = 0; i < *(s32 *)(obj + 0xc); i++) {
            u8 *src_pt = buf0 + i * 16;
            u8 *ref_pt = obj + 0x10;
            u8 *dst_pt = buf2 + i * 32;
            f32 stack_tmp[4] __attribute__((aligned(16)));

            vu0_sub_norm(stack_tmp, (const f32 *)src_pt, (const f32 *)ref_pt);

            f32 scale = rand_float(base1, range1);

            for (int k = 0; k < 4; k++) stack_tmp[k] *= scale;

            f32 y_off = rand_float(base2, range2);
            stack_tmp[1] += y_off;

            u8 *mat_pos = (u8 *)param_1 + 0x10;
            {
                const f32 *mp = (const f32 *)mat_pos;
                f32 *dp = (f32 *)dst_pt;
                for (int k = 0; k < 4; k++) dp[k] = stack_tmp[k] + mp[k];
            }

            *(s32 *)(src_pt + 0x0c) = 0x80;
        }
    }

    for (s32 i = 0; i < *(s32 *)(obj + 0xc); i++) {
        u8 *pos = buf2 + i * 32;
        u8 *vert = buf0 + i * 16;
        *(s32 *)(pos + 0x14) = 0;
        *(f32 *)(pos + 0x10) = track_query_ground(pos + 0x14, vert, NULL);
        if (*(s32 *)(pos + 0x14) == 0) {
            *(s32 *)(pos + 0x10) = 0;
        }
    }

    s32 copy_size = *(s32 *)(obj + 0xc) * 16 + 0x120;
    util_mem_copy(buf1, buf0, copy_size);

    *(f32 *)(obj + 0xf4) = param_f[14];
    *(f32 *)(obj + 0xf8) = param_f[15];
    *(s32 *)obj = 0;

    return obj;
}
