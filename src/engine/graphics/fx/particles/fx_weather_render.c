/* @orig func_001CB1B0 0x001CB1B0 */
#include "ps2types.h"

/* GS register-packet context (pointed to by gp-relative global D_001E9BA0). */
struct GsCtx {
    f32 mat0[16];          /* 0x000 */
    u8  mat0_dirty;        /* 0x040 (overlaps in layout; see offsets below) */
    u8  pad[0x4F];
    u8  raw[0x600 - 0x50];
    u64 flags;             /* 0x600 */
    u32 pending;           /* 0x608 */
    u32 pad2;
    s32 cur;               /* 0x610 */
    s32 row;               /* 0x614 */
};

extern u8 *D_001ED9F4;   /* object: [0x14]=enabled byte, [4]=ptr, [0],[4],+8 passed on */
extern u8 *g_scene_mgr; /* D_001EB0A8 */
extern u8 *g_render_state; /* D_001E9BA0 */

extern void fx_weather_randomize_alpha(void); /* func_001CAB70 */
extern void camera_set_model_matrix(void *obj, void *mtx); /* naked def is void(void); reads $a0, $a1 */
extern void gs_ot_select_layer(s32); /* func_0012C1B0 */
extern void gs_ot_set_mode(s32 a, f32 b); /* func_0012C270 */
extern u32 tex_bank_get(s32 index); /* func_00164530 */
extern s32 tex_bank_find_by_id(void *p, s32 idx); /* func_00128600 */
extern void render_flush_dirty_state(void); /* func_0012DF70 */
extern void gs_ot_add_copy(s32 a, s32 b); /* func_0012C340 */
extern void gs_ot_add_ref(s32 a, s32 b); /* func_0012C290 */
extern s32 fx_weather_build_vif(u32 arg0, s32 arg1, s32 arg2); /* func_001CAC40 */

#define G(off, T) (*(T *)(g_render_state + (off)))

static void copy_mat(u8 *dst, u32 *src, u32 *ident)
{
    u32 *d = (u32 *)dst;
    s32 i;
    if (src != 0) {
        for (i = 0; i < 16; i++) d[i] = src[i];
    } else {
        for (i = 0; i < 16; i++) d[i] = ident[i];
    }
}

/* Sets up GS draw state (texture/tex-sprite, two matrices, viewport params)
   from the camera object, flushes it, then submits the list. Early-outs when
   disabled. 128-bit MMI matrix copies are written as plain u32 copies. */
void fx_weather_render(void)
{
    u8 *self = (u8 *)D_001ED9F4;
    u8 *cam;
    u32 *cm;
    u8 *rec;
    u8 *ent;
    u8 *sub;
    u64 tex, flagsA, flagsB;
    s32 idx;
    static u32 ident[16] = {0x3f800000, 0, 0, 0, 0, 0x3f800000, 0, 0,
                            0, 0, 0x3f800000, 0, 0, 0, 0, 0x3f800000};

    if (*(u8 *)(self + 0x14) == 0) return;
    fx_weather_randomize_alpha();
    self = D_001ED9F4;   /* reloaded: func_001CAB70 may replace it */
    if (*(u32 *)(self + 4) == 0) return;

    cam = (u8 *)**(u32 **)(g_scene_mgr + 4);
    cm = (u32 *)cam;
    camera_set_model_matrix(cam, NULL);
    gs_ot_select_layer(0);
    gs_ot_set_mode(2, 0.0f);

    *(u64 *)(g_render_state + 0x590) = 0x250;
    G(0x5A0, u8) &= 0xFE;
    G(0x600, u64) |= 0x20000;
    *(u64 *)(g_render_state + 0x280) = 0x48;
    G(0x330, u64) |= 0x40000;
    *(u64 *)(g_render_state + 0x340) = 0x48;
    G(0x3F0, u64) |= 0x40000;

    rec = (u8 *)tex_bank_get(0);
    idx = tex_bank_find_by_id(rec, 0x1BF);
    ent = *(u8 **)(rec + 0xC) + idx * 0x48;
    sub = *(u8 **)(rec + 0x10) + *(s8 *)(ent + 0x44) * 12;

    tex = (u64)(s64)*(s16 *)(ent + 8)
        | ((u64)(s64)*(s16 *)(ent + 10) << 14)
        | ((u64)(s64)*(s8 *)(ent + 0x30) << 20)
        | ((u64)(s64)*(s8 *)(ent + 0x42) << 26)
        | ((u64)(s64)*(s8 *)(ent + 0x43) << 30)
        | 0x400000000ULL
        | ((u64)(s64)*(s16 *)(sub + 6) << 37)
        | ((u64)(s64)*(s16 *)(sub + 10) << 51)
        | 0x2000000000000000ULL;
    flagsA = (u64)((*(u8 *)(ent + 0x47) & 1) != 0)
           | ((u64)((*(u8 *)(ent + 0x47) & 2) != 0) << 2);
    flagsB = (u64)(s64)*(s16 *)(ent + 0x14)
           | ((u64)(s64)*(s16 *)(ent + 0x16) << 14)
           | ((u64)(s64)*(s16 *)(ent + 0x20) << 20)
           | ((u64)(s64)*(s16 *)(ent + 0x22) << 34)
           | ((u64)(s64)*(s16 *)(ent + 0x2C) << 40)
           | ((u64)(s64)*(s16 *)(ent + 0x2E) << 54);

    G(0x310, u64) = tex;
    G(0x2F0, u64) = flagsA;
    G(0x300, u64) = flagsB;
    G(0x338, u32) = 1;
    G(0x330, u64) |= 0x10000;
    G(0x3D0, u64) = tex;
    G(0x3B0, u64) = flagsA;
    G(0x3C0, u64) = flagsB;
    G(0x3F8, u32) = 1;
    G(0x3F0, u64) |= 0x10000;

    G(0x588, u32) = 8;
    G(0x600, u64) |= 0x100;
    G(0x58C, u32) = 0;
    G(0x600, u64) |= 0x200;

    copy_mat(g_render_state, cm, ident);
    G(0x600, u64) |= 1;
    if (G(0x40, u8) != 1) {
        G(0x40, u8) = 1;
        G(0x600, u64) |= 1;
    }

    copy_mat(g_render_state + 0x50, cm + 0x20, ident);
    G(0x600, u64) |= 2;
    if (G(0x90, u8) != 1) {
        G(0x90, u8) = 1;
        G(0x600, u64) |= 2;
    }

    G(0x520, u32) = 0x45000000;
    G(0x524, u32) = 0x45000000;
    G(0x528, u32) = 0x44fa0052;
    G(0x52C, u32) = 0x44fa0000;
    G(0x600, u64) |= 0x800000000ULL;

    G(0x530, f32) = *(f32 *)(cam + 0x47C) * *(f32 *)(cam + 0x49C);
    G(0x534, f32) = *(f32 *)(cam + 0x45C);
    G(0x538, f32) = *(f32 *)(cam + 0x468);
    G(0x53C, f32) = *(f32 *)(cam + 0x448);
    G(0x540, f32) = *(f32 *)(cam + 0x420) - 2048.0f;
    G(0x544, f32) = *(f32 *)(cam + 0x424) - 2048.0f;
    G(0x600, u64) |= 0x1000000000ULL;
    G(0x600, u64) |= 0x80000000ULL;

    render_flush_dirty_state();

    if (G(0x608, s32) != 0) {
        gs_ot_add_copy(G(0x574, s32), G(0x608, s32));
        G(0x610, s32) += G(0x608, s32);
        G(0x574, s32) = G(0x570, s32) + G(0x614, s32) * 160000 + G(0x610, s32) * 16;
        G(0x608, s32) = 0;
    }

    self = D_001ED9F4;
    gs_ot_add_ref(*(s32 *)(self + 0), *(s32 *)(self + 4));
    self = D_001ED9F4;
    fx_weather_build_vif((u32)(self + 8), 0, 0);
}
