/* @orig func_001D4F70 0x001D4F70 */
#include "ps2types.h"

static inline f32 u2f(u32 u) { union { u32 u; f32 f; } x = { u }; return x.f; }

extern u32 tex_bank_get(s32 index); /* func_00164530 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32, s32); /* func_0012C340 */
extern void prim_draw(u32 flags, void *in_verts, void *in_colors, void *in_st, s32 num_verts); /* func_0016FD80 */

/*
 * func_001D4F70 (0x001D4F70)
 * Translates vertex/track geometry offsets and updates hardware registers/render state.
 */
void hud_dial_draw_segments(u8 *obj, s32 count)
{
    f32 v_stack[24][4] __attribute__((aligned(16)));
    f32 v_stack2[24][4] __attribute__((aligned(16)));
    f32 stack_vec[4] __attribute__((aligned(16)));

    f32 off_x = *(f32 *)(obj + 0x5F4);
    f32 off_y = *(f32 *)(obj + 0x5F8);

    f32 *src = (f32 *)(obj + 0xC0);
    f32 *dst1 = (f32 *)v_stack;
    f32 *dst2 = (f32 *)v_stack2;

    s32 total = count * 2;
    f32 step = u2f(0x3b449ba6);

    while (total > 0) {
        dst1[0] = src[0] + off_x;
        dst1[1] = src[1] + off_y;
        dst1[2] = 1.0f;
        dst1[3] = 1.0f;

        dst2[0] = step + dst1[0];
        dst2[1] = step + dst1[1];
        dst2[2] = 1.0f;
        dst2[3] = 1.0f;

        src += 4;
        dst1 += 4;
        dst2 += 4;
        total--;
    }

    u8 *state = *(u8 **)(obj + 0x604);
    u8 *callee_ret = (u8 *)tex_bank_get(0);

    s32 index = (s8)state[0x44];
    u8 *entry = *(u8 **)(callee_ret + 0x10) + index * 12;

    u64 t0 = (u64)(s64)(*(s16 *)(state + 0x0A)) << 14;
    u64 t1_lo = (u64)(s64)(*(s16 *)(state + 0x08)) | t0;
    u64 a3_val = (u64)(s64)(*(s8 *)(state + 0x30)) << 20;
    u64 a2_val = (u64)(s64)(*(s8 *)(state + 0x42)) << 26;
    u64 a1_val = (u64)(s64)(*(s8 *)(state + 0x43)) << 30;

    u64 packed_d = t1_lo | a3_val | a2_val | a1_val | ((u64)4 << 32);

    u64 entry_6 = (u64)(s64)(*(s16 *)(entry + 0x06)) << 37;
    u64 entry_a = (u64)(s64)(*(s16 *)(entry + 0x0A)) << 51;
    u64 const_2000 = 0x2000000000000000ULL;

    u64 t1 = packed_d | entry_6 | entry_a | const_2000;

    u8 flag47 = state[0x47];
    s64 t2_b = ((flag47 & 2) != 0) ? 1 : 0;
    s64 t2_a = (flag47 & 1) ? 1 : 0;
    u64 t2 = (u64)(t2_a | (t2_b << 2));

    u64 v14 = (u64)(s64)(*(s16 *)(state + 0x14));
    u64 v16 = (u64)(s64)(*(s16 *)(state + 0x16)) << 14;
    u64 v20 = (u64)(s64)(*(s16 *)(state + 0x20)) << 20;
    u64 v22 = (u64)(s64)(*(s16 *)(state + 0x22)) << 34;
    u64 v2c = (u64)(s64)(*(s16 *)(state + 0x2C)) << 40;
    u64 v2e = (u64)(s64)(*(s16 *)(state + 0x2E)) << 54;

    u64 v0_packed = v14 | v16 | v20 | v22 | v2c | v2e;

    u8 *gp84b0 = (u8 *)GP32(-0x7b50);
    *(u64 *)(gp84b0 + 0x3D0) = t1;
    *(u64 *)(gp84b0 + 0x3B0) = t2;
    *(u64 *)(gp84b0 + 0x3C0) = v0_packed;

    *(u32 *)(gp84b0 + 0x3F8) = 1;
    *(u64 *)(gp84b0 + 0x3F0) |= 0x10000;

    gp84b0 = (u8 *)GP32(-0x7b50);
    *(u64 *)(gp84b0 + 0x590) = 0x258;

    gp84b0 = (u8 *)GP32(-0x7b50);
    gp84b0[0x5A0] = (u8)(gp84b0[0x5A0] & ~1);

    gp84b0 = (u8 *)GP32(-0x7b50);
    *(u64 *)(gp84b0 + 0x600) |= 0x20000;

    render_flush_dirty_state();

    gp84b0 = (u8 *)GP32(-0x7b50);
    if (*(s32 *)(gp84b0 + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(gp84b0 + 0x574), *(s32 *)(gp84b0 + 0x608));

        gp84b0 = (u8 *)GP32(-0x7b50);
        *(s32 *)(gp84b0 + 0x610) += *(s32 *)(gp84b0 + 0x608);

        gp84b0 = (u8 *)GP32(-0x7b50);
        s32 a1 = *(s32 *)(gp84b0 + 0x614);
        s32 v0 = *(s32 *)(gp84b0 + 0x610);
        s32 v1 = *(s32 *)(gp84b0 + 0x570);

        s32 a0 = a1 * 31;
        a1 = a0 * 4 + a1;
        a0 = a1 + a1 * 4;
        a0 = a0 << 8; /* a1 * 160000 */

        *(s32 *)(gp84b0 + 0x574) = v1 + a0 + (v0 << 4);

        gp84b0 = (u8 *)GP32(-0x7b50);
        *(s32 *)(gp84b0 + 0x608) = 0;
    }

    stack_vec[0] = 0.0f;
    stack_vec[1] = 0.0f;
    stack_vec[2] = 0.0f;
    stack_vec[3] = u2f(0x3e99999a);

    u8 *gp99c0 = (u8 *)GP32(-0x6640);
    *(u128 *)(gp99c0 + 0xC0) = *(u128 *)stack_vec;

    prim_draw(6, v_stack, obj + 0x3C0, obj + 0x240, count * 2);
}
