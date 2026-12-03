/* @orig func_001A9690 0x001A9690 */
#include "ps2types.h"

/* Rendering state block addressed through D_001E9BA0 (pointer to GS packet/state struct). */
struct GfxState {
    f32 mat0[16];          /* 0x000 */
    u8 pad40[0x4];
    u8 pad44[0xc];
    u8 flag0;              /* placeholder */
};

extern u32 *g_render_state;   /* pointer to gfx state (byte-addressed below) */
extern s32 *D_001ED950;
extern f32 *g_camera;   /* optional matrix source (may be NULL) */

extern void camera_set_model_matrix(void *obj, void *mtx);
extern void gs_ot_select_layer(s32 a);
extern void gs_ot_set_mode(u8, f32);
extern void camera_update_frustum_planes(void *p, s32 x);
extern void render_load_matrix_block(void *m);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(s32 a, s32 b);
extern void spr_vif_flush(void);

typedef struct {
    void (*fn0)(void);
    void (*fn4)(void *);
    void (*fn8)(void);
    void (*fnC)(void *);
} GfxVtbl;

#define G(off, T) (*(T *)((u8 *)g_render_state + (off)))

/* Copy a 16-float matrix (or identity if src is NULL) to dst. */
static void copy_matrix(f32 *dst, f32 *src)
{
    s32 i;
    if (src == 0) {
        for (i = 0; i < 16; i++)
            dst[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    } else {
        for (i = 0; i < 16; i++)
            dst[i] = src[i];
    }
}

/*
 * Sets up GS render state (alpha, matrices, flags) from the object in `obj`,
 * flushes it, then submits two draw passes via a vtable, flushing after each.
 * Note: the original uses MMI (pextlw/pand/lq/sq) for matrix copies; written as float copies here.
 */
void fx_burst_submit_pass(u8 *obj)
{
    f32 *mat = g_camera;
    s32 base = (s32)D_001ED950;
    s32 i;
    u64 color;
    GfxVtbl *vt;
    s32 cmd[7];

    camera_set_model_matrix(NULL, NULL);
    gs_ot_select_layer(1);
    gs_ot_set_mode(2, 0.0f);

    G(0x590, u64) = 0x48;
    G(0x5A0, u8) &= 0xFE;
    G(0x600, u64) |= 0x20000;
    G(0x2C0, u64) = 0x50000;
    G(0x330, u64) |= 0x2000000;
    G(0x380, u64) = 0x50000;
    G(0x3F0, u64) |= 0x2000000;

    color = (u64)(s64)(s32)(255.0f * *(f32 *)(obj + 0x90)) << 32;
    if (*(u32 *)(obj + 4) & 0x10)
        color |= 0x42;
    else
        color |= 0x68;
    G(0x280, u64) = color;
    G(0x330, u64) |= 0x40000;
    G(0x340, u64) = color;
    G(0x3F0, u64) |= 0x40000;

    G(0x588, u32) = 0;
    G(0x600, u64) |= 0x100;
    G(0x58C, u32) = 0;
    G(0x600, u64) |= 0x200;

    copy_matrix((f32 *)g_render_state, mat);
    G(0x600, u64) |= 1;
    if (G(0x40, u8) != 1) {
        G(0x40, u8) = 1;
        G(0x600, u64) |= 1;
    }

    copy_matrix((f32 *)((u8 *)g_render_state + 0x50), mat + 0x20);
    G(0x600, u64) |= 2;
    if (G(0x90, u8) != 1) {
        G(0x90, u8) = 1;
        G(0x600, u64) |= 2;
    }

    copy_matrix((f32 *)((u8 *)g_render_state + 0xF0), mat + 0x40);
    G(0x600, u64) |= 8;
    if (G(0x130, u8) != 1) {
        G(0x130, u8) = 1;
        G(0x600, u64) |= 8;
    }

    camera_update_frustum_planes(mat, 0);
    render_load_matrix_block(mat);
    G(0x600, u64) |= 0x80000000ULL;
    G(0x2A4, u8) = (G(0x2A4, u8) & 0xFE) | 1;
    G(0x330, u64) |= 0x1000;
    G(0x364, u8) = (G(0x364, u8) & 0xFE) | 1;
    G(0x3F0, u64) |= 0x1000;
    render_flush_dirty_state();
    if (G(0x608, s32) != 0) {
        gs_ot_add_copy(G(0x574, s32), G(0x608, s32));
        G(0x610, s32) = G(0x610, s32) + G(0x608, s32);
        G(0x574, s32) = G(0x570, s32) + G(0x614, s32) * 160000 + G(0x610, s32) * 16;
        G(0x608, s32) = 0;
    }
    spr_vif_flush();

    *(u8 *)(base + 0x10) = 2;
    *(void **)(base + 0xC) = (void *)0x1ED910;
    vt = *(GfxVtbl **)(base + 0xC);
    vt->fn0();
    (*(GfxVtbl **)(base + 0xC))->fnC(cmd);

    cmd[0] = 0x52;
    cmd[1] = 2;
    cmd[3] = 2;
    cmd[5] = *(s32 *)(obj + 0x9C);
    cmd[6] = *(s32 *)(obj + 0xA0);
    for (i = 0; i < 2; i++) {
        cmd[2] = i;
        cmd[4] = i;
        (*(GfxVtbl **)(base + 0xC))->fn4(cmd);
        spr_vif_flush();
    }

    G(0x2A4, u8) &= 0xFE;
    G(0x330, u64) |= 0x1000;
    G(0x364, u8) &= 0xFE;
    G(0x3F0, u64) |= 0x1000;
    render_flush_dirty_state();
    if (G(0x608, s32) != 0) {
        gs_ot_add_copy(G(0x574, s32), G(0x608, s32));
        G(0x610, s32) = G(0x610, s32) + G(0x608, s32);
        G(0x574, s32) = G(0x570, s32) + G(0x614, s32) * 160000 + G(0x610, s32) * 16;
        G(0x608, s32) = 0;
    }
}
