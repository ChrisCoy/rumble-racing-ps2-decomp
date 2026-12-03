/* @orig func_00179E50 0x00179E50 */
#include "ps2types.h"

/* The original uses only s0..s2 and no callee-saved FPRs: keep GCC off the rest (callees spill them). */
register u32 __res_s3 __asm__("$19");
register u32 __res_s4 __asm__("$20");
register u32 __res_s5 __asm__("$21");
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f20 __asm__("$f20");
register f32 __res_f21 __asm__("$f21");
register f32 __res_f22 __asm__("$f22");
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

/*
 * func_00179E50 (address: 0x00179E50)
 *
 * Initializes and computes AI / opponent track-following parameters and speed.
 * Allocates an internal state structure via func_00120E60, selects track nodes
 * using func_00175000 and func_00177800, normalizes the directional vector
 * between nodes using COP2 (VU0 macro) operations, computes heading angle via
 * atan-like callee func_001641D0, and sets target speed metrics on the vehicle.
 */

/* Callee declarations */
extern s32 math_rand_next_a(void); /* func_00127ED0 */
extern void* heap_alloc(s32, s32, s32); /* func_00120E60 */
extern f32 math_atanf(f32); /* func_001641D0 */
extern s16 track_ai_find_nearest_node(void*, s32); /* func_00175000 */
extern void car_actor_init(u8 *obj, u32 param_2); /* func_00175790 */
extern s16 ai_pick_next_track_branch(void*, s16); /* func_00177800 */

/* External data references */
/* $gp-relative globals ($gp = 0x001F16F0) */
#define D_00234178 (*(void **)&GP32(0x1178))              /* 0x001F2868 */
#define D_00234050 (*(void **)&GP32(0x1050))              /* 0x001F2740 */
#define D_00233A87 ((u8 *)(ps2_gp + 0x0A87))              /* 0x001F2177 */
#define D_00233A85 ((u8 *)(ps2_gp + 0x0A85))
#define D_00233A83 ((u8 *)(ps2_gp + 0x0A83))
#define D_00233A82 ((u8 *)(ps2_gp + 0x0A82))
#define D_0022C597 ((u8 *)(ps2_gp - 0x6A69))              /* 0x001EAC87 */
#define D_0022C598 ((u8 *)(ps2_gp - 0x6A68))
#define D_002340F0 ((u8 *)(ps2_gp + 0x10F0))              /* 0x001F27E0 */
extern f32 D_0022873C;         /* float constant 0x0022873C */
extern u8 D_002288B0;          /* byte 0x002288b0 */
extern u8 D_002288B1;          /* byte 0x002288b1 */
extern f32 D_001E84D0[][2];    /* table at 0x001E84D0 (lui 0x1f; addiu -31536) */

void ai_car_init_state(u8 *param_1, u32 param_2)
{
    u8 *obj;
    s32 rand_val;
    u8 idx;
    s32 tbl_idx;
    u8 flag_0;
    u8 flag_1;
    u8 mode_3f;
    s32 val_3a;
    f32 diff;
    u8 val_3c;
    u8 *node_base;
    s16 node_4e;
    s16 node_50;
    f32 vec_z, vec_x;
    f32 angle;
    f32 speed_target;
    f32 bonus;
    f32 base_val;
    f32 max_limit;
    f32 clamped;
    u8 *veh_ec;
    f32 cur_speed;
    f32 norm_speed;
    f32 factor;

    *(void **)(param_1 + 0x15c) = D_00234178;
    D_00234178 = param_1;

    car_actor_init(param_1, param_2); /* $a0/$a1 passed through */

    obj = (u8 *)heap_alloc(0xa0, 2, 0x10);
    *(void **)(param_1 + 0x158) = obj;

    *(s32 *)(obj + 0x5c) = -0x12c0;
    *(s32 *)(obj + 0x58) = -0xe10;
    *(s32 *)(obj + 0x64) = -0xe10;
    *(s32 *)(obj + 0x60) = 0x1770;
    *(s32 *)(obj + 0x80) = 0;
    *(s32 *)(obj + 0x8c) = 0;
    *(s32 *)(obj + 0x88) = 0;
    *(s32 *)(obj + 0x84) = 0;
    *(s32 *)(obj + 0x68) = 0;
    obj[0x39] = 0;
    *(s32 *)(obj + 0x90) = 0;
    *(s32 *)(obj + 0x94) = 0;
    *(s32 *)(obj + 0x7c) = -1;

    rand_val = math_rand_next_a();
    *(s32 *)(obj + 0x6c) = (rand_val % 72000) + 18000;
    *(s32 *)(obj + 0x70) = -1;

    idx = param_1[0x137];
    tbl_idx = (s32)idx * 8;

    flag_0 = (D_00233A87[tbl_idx] & 1) ? 1 : 0;
    obj[0x40] = flag_0;

    flag_1 = (D_00233A87[tbl_idx] & 2) ? 1 : 0;
    obj[0x41] = flag_1;

    obj[0x3e] = D_00233A85[tbl_idx];
    mode_3f = D_00233A83[tbl_idx];
    obj[0x3f] = mode_3f;

    val_3a = D_0022C597[(u32)D_00233A82[tbl_idx] * 28];
    obj[0x3a] = (u8)val_3a;

    if (flag_0 != 0) {
        val_3a = 0x3e;
        obj[0x3a] = 0x3e;
    } else if (flag_1 != 0) {
        val_3a = 0x3d;
        obj[0x3a] = 0x3d;
    }

    if (mode_3f == 2) {
        val_3a += 0xc0;
    } else if (mode_3f == 1) {
        val_3a += 0x80;
    } else if (mode_3f == 0) {
        val_3a += 0x40;
    } else {
        val_3a += 0x40;
    }

    diff = (1.0f - D_0022873C) * 32.0f;
    obj[0x3b] = (u8)(val_3a - (s32)diff);

    val_3c = D_0022C598[(u32)D_00233A82[tbl_idx] * 28];
    if (flag_0 == 0 && flag_1 == 0) {
        val_3c = (u8)((s32)(s8)val_3c >> 1);
    }
    obj[0x3c] = val_3c;

    node_base = (u8 *)D_00234050;
    *(void **)(obj + 0x10) = node_base;
    *(s32 *)(obj + 0x18) = 0;
    obj[0x38] = 2;
    *(s32 *)(obj + 0x14) = 0;
    *(s16 *)(obj + 0x56) = -1;
    *(s16 *)(obj + 0x54) = -1;

    node_4e = track_ai_find_nearest_node(D_002340F0, 1);
    *(s16 *)(obj + 0x52) = -1;
    *(s16 *)(obj + 0x4c) = node_4e;
    *(s16 *)(obj + 0x4e) = node_4e;

    node_50 = ai_pick_next_track_branch(param_1, node_4e);
    *(s16 *)(obj + 0x50) = node_50;
    if (node_50 < 0) {
        *(u32 *)(obj + 0x14) |= 0x20;
    }

    /*
     * COP2 (VU0 Macro) vector calculation:
     * v1 = node_base + (s32)node_50 * 0x20 + 4
     * v0 = node_base + (s32)node_4e * 0x20 + 4
     * Computes normalized direction vector between nodes into param_1 (0x0..0xc).
     */
    {
        /* lqc2 ignores the low 4 address bits: the +4 addresses load the aligned qwords at node+n*0x20 */
        const f32 *v1 = (const f32 *)((u32)(node_base + ((s32)node_50 << 5) + 4) & ~15u);
        const f32 *v2 = (const f32 *)((u32)(node_base + ((s32)node_4e << 5) + 4) & ~15u);
        f32 *out = (f32 *)param_1;
        f32 d0 = v1[0] - v2[0], d1 = v1[1] - v2[1], d2 = v1[2] - v2[2];   /* vsub.xyz: out.w is kept */
        f32 inv = ps2_rsqrt_div_rz(1.0f, (d0 * d0 + d1 * d1) + d2 * d2);  /* vrsqrt, no zero check */
        out[0] = d0 * inv;
        out[1] = d1 * inv;
        out[2] = d2 * inv;
    }

    vec_z = *(f32 *)(param_1 + 8);
    vec_x = *(f32 *)(param_1 + 0);

    if (vec_z == 0.0f) {
        if (vec_x < 0.0f) {
            angle = -1.5707964f;
        } else {
            angle = 1.5707964f;
        }
    } else {
        f32 q = vec_x / vec_z;
        if (vec_z < 0.0f) {
            if (vec_x < 0.0f) {
                angle = math_atanf(q) - 3.1415927f;
            } else {
                angle = 3.1415927f + math_atanf(q);
            }
        } else {
            angle = math_atanf(q);
        }
    }

    *(f32 *)(param_1 + 0x11c) = -angle;

    *(f32 *)(obj + 0x00) = *(f32 *)(param_1 + 0x40);
    *(f32 *)(obj + 0x04) = *(f32 *)(param_1 + 0x44);
    *(f32 *)(obj + 0x08) = *(f32 *)(param_1 + 0x48);

    if (obj[0x3f] == 2) {
        speed_target = 172.0f;
    } else if (obj[0x3f] == 1) {
        speed_target = 150.0f;
    } else if (obj[0x3f] == 0) {
        speed_target = 128.0f;
    } else {
        speed_target = *(f32 *)(param_1 + 0x114);
    }
    *(f32 *)(param_1 + 0x114) = speed_target;

    bonus = (f32)(u32)obj[0x3a] * 0.15f;
    if (obj[0x40] != 0) {
        bonus += ((f32)(obj[0x3e] + 2)) * 0.7f;
    } else if (obj[0x41] != 0) {
        bonus += ((f32)(obj[0x3e] + 1)) * 0.6f;
    } else {
        bonus += ((f32)obj[0x3e]) * 0.5f;
    }

    speed_target = *(f32 *)(param_1 + 0x114) + (bonus + D_001E84D0[D_002288B0][D_002288B1]);
    *(f32 *)(param_1 + 0x114) = speed_target;

    veh_ec = *(u8 **)(param_1 + 0xec);
    base_val = *(f32 *)(*(u8 **)(veh_ec + 0x7c) + 0x30);
    max_limit = 15.769588f;

    if (base_val <= max_limit) {
        clamped = 3.754664f;
        if (base_val >= 3.754664f) {
            clamped = base_val;
        }
    } else {
        clamped = max_limit;
    }

    cur_speed = (speed_target * 93.8666f) * 0.0008f + 0.056319956f;
    *(f32 *)(veh_ec + 0x9e4) = cur_speed;

    if (cur_speed <= clamped) {
        norm_speed = (cur_speed - 3.754664f) / (clamped - 3.754664f);
    } else {
        norm_speed = 1.0f + (cur_speed - clamped) / (15.769588f - clamped);
    }
    *(f32 *)(veh_ec + 0x9e8) = norm_speed;

    *(f32 *)(obj + 0x48) = *(f32 *)(param_1 + 0x114);

    factor = (*(f32 *)(param_1 + 0x114) * 93.8666f) * 0.0008f;
    *(f32 *)(obj + 0x44) = factor;
    *(f32 *)(param_1 + 0x118) = factor;
}
