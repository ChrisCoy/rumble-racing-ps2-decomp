/* @orig func_001D0D20 0x001D0D20 */
#include "ps2types.h"

extern u32 tex_bank_get(s32 index); /* func_00164530 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(u32 src, u32 qwc); /* func_0012C340 */
extern void prim_draw(u32 flags, void *in_verts, void *in_colors, void *in_st, s32 num_verts); /* func_0016FD80 */

/* gp-relative data */
#define GPADDR(off)   ((u8 *)(ps2_gp + (off)))
#define RSTATE        ((u8 *)GP32(-0x7B50))   /* render state */
#define DRAWCTX       ((u8 *)GP32(-0x6640))
#define S64AT(p, o)   ((s64)*(s16 *)((u8 *)(p) + (o)))
#define S64B(p, o)    ((s64)*(s8 *)((u8 *)(p) + (o)))

/*
 * func_001D0D20: draws a 3-digit number (shadow pass + main pass) and sets up GS state.
 */
void hud_tach_draw_speed_digits(u8 *param_1, f32 param_f12, f32 param_f13)
{
    f32 quad1[24] __attribute__((aligned(16)));  /* sp+0x20 */
    f32 quad2[24] __attribute__((aligned(16)));  /* sp+0x80 */
    f32 uv1[24] __attribute__((aligned(16)));    /* sp+0xe0 */
    f32 uv2[24] __attribute__((aligned(16)));    /* sp+0x140 */
    f32 color[4] __attribute__((aligned(16)));   /* sp+0x1a0 */
    s32 off = (s32)param_1[0xc46] << 8;
    s32 val = *(s32 *)(param_1 + 0xc78);
    f32 scale = *(f32 *)(GPADDR(-0x3AF0) + off);
    f32 x, y, y2, step, dx2, xdec;
    s32 i;
    u8 *obj;
    u8 *rs;
    u8 *entry;
    s64 pack1, pack2, pack3;
    s32 flag1, flag0;

    x = (0.071f * scale + *(f32 *)(GPADDR(-0x3AF8) + off)) + param_f12;
    y = (0.06f * scale + *(f32 *)(GPADDR(-0x3AF4) + off)) + param_f13;

    if (val < 0) {
        val = 0;
    } else if (val >= 1000) {
        val = 999;
    }

    step = 0.005f * scale;
    y2 = y + 0.06f * scale;
    dx2 = 0.035f * scale;
    xdec = 0.04f * scale;

    for (i = 0; i < 3; i++) {
        f32 *tbl = (f32 *)(GPADDR(-0x3590) + (val % 10) * 32);
        f32 *q1 = &quad1[i * 8];
        f32 *q2 = &quad2[i * 8];
        f32 *t1 = &uv1[i * 8];
        f32 *t2 = &uv2[i * 8];
        s32 k;

        q1[0] = x;
        q1[1] = y;
        q1[2] = 1.0f;
        q1[3] = 1.0f;
        for (k = 0; k < 4; k++) t1[k] = tbl[k];
        for (k = 0; k < 4; k++) q2[k] = q1[k];
        q2[0] = q2[0] + step;
        q2[1] = q2[1] + step;
        for (k = 0; k < 4; k++) t2[k] = t1[k];

        q1[4] = x + dx2;
        q1[5] = y2;
        q1[6] = 1.0f;
        q1[7] = 1.0f;
        for (k = 4; k < 8; k++) t1[k] = tbl[k];
        for (k = 4; k < 8; k++) q2[k] = q1[k];
        q2[4] = q2[4] + step;
        q2[5] = q2[5] + step;
        for (k = 4; k < 8; k++) t2[k] = t1[k];

        val /= 10;
        x = x - xdec;
    }

    obj = *(u8 **)(param_1 + 0xb38);
    entry = (u8 *)*(u32 *)((u8 *)tex_bank_get(0) + 0x10) + S64B(obj, 0x44) * 12;

    pack1 = S64AT(obj, 8) | (S64AT(obj, 0xa) << 14) | (S64B(obj, 0x30) << 20) |
            (S64B(obj, 0x42) << 26) | (S64B(obj, 0x43) << 30) | ((s64)4 << 32) |
            (S64AT(entry, 6) << 37) | (S64AT(entry, 0xa) << 51) | ((s64)1 << 61);

    flag1 = (obj[0x47] & 2) ? 1 : 0;
    flag0 = (obj[0x47] & 1) ? 1 : 0;
    pack2 = (s64)flag0 | ((s64)flag1 << 2);

    pack3 = S64AT(obj, 0x14) | (S64AT(obj, 0x16) << 14) | (S64AT(obj, 0x20) << 20) |
            (S64AT(obj, 0x22) << 34) | (S64AT(obj, 0x2c) << 40) | (S64AT(obj, 0x2e) << 54);

    rs = RSTATE;
    *(volatile s64 *)(rs + 0x3d0) = pack1;
    *(volatile s64 *)(rs + 0x3b0) = pack2;
    *(volatile s64 *)(rs + 0x3c0) = pack3;
    *(volatile u32 *)(rs + 0x3f8) = 1;
    *(volatile u64 *)(rs + 0x3f0) |= 0x10000;
    *(volatile u64 *)(RSTATE + 0x590) = 0x258;
    rs = RSTATE;
    *(volatile u8 *)(rs + 0x5a0) &= 0xfe;
    rs = RSTATE;
    *(volatile u64 *)(rs + 0x600) |= 0x20000;

    render_flush_dirty_state();

    rs = RSTATE;
    if (*(u32 *)(rs + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(rs + 0x574), *(u32 *)(rs + 0x608));
        rs = RSTATE;
        *(volatile u32 *)(rs + 0x610) = *(u32 *)(rs + 0x610) + *(u32 *)(rs + 0x608);
        rs = RSTATE;
        *(volatile u32 *)(rs + 0x574) = *(u32 *)(rs + 0x570) + *(u32 *)(rs + 0x614) * 160000 +
                                        *(u32 *)(rs + 0x610) * 16;
        *(volatile u32 *)(RSTATE + 0x608) = 0;
    }

    color[0] = 0.0f;
    color[1] = 0.0f;
    color[2] = 0.0f;
    color[3] = 0.2f;
    {
        u32 *d = (u32 *)(DRAWCTX + 0xc0);
        u32 *s = (u32 *)color;
        d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
    }
    prim_draw(6, quad2, 0, uv2, 6);

    color[0] = 0.9f;
    color[1] = 0.9f;
    color[2] = 0.9f;
    color[3] = 0.5f;
    {
        u32 *d = (u32 *)(DRAWCTX + 0xc0);
        u32 *s = (u32 *)color;
        d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
    }
    prim_draw(6, quad1, 0, uv1, 6);
}
