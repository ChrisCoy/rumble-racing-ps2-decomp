/* @orig func_00183440 0x00183440 */
#include "ps2types.h"

extern void heap_free(s32 a0);
extern s32 cdrom_load_file(s32 a0, u32 *a1);
extern void gs_wait_vsync(void);
extern void gs_ot_reset_frame(void);
extern void gs_ot_add_copy(u32, s32);
extern void gs_ot_kick(void);
extern void RR_GsSyncPathZero(void);
extern void render_reset_cursor(void);
extern void render_flush_dirty_state(void);
extern void prim_reset_buffer(void);
extern void prim_draw(s32 a0, volatile void *a1, s32 a2, s32 a3, s32 a4);
extern void frontend_draw_load_progress(s32 a0);
extern s32 res_build_loadscreen_path(void);
extern void ui_clear_state_flag_800(void);
extern void ui_select_bimg(s32 a0);
extern u32 ipu_decode_image(s32 a0, u32 a1);
extern void gfx_screen_fade_loop(s32 a0, s32 a1);
extern void gfx_enter_frontend_display(void);

/* Runs the 30-frame fade/transition sequence and updates display state. */
void frontend_show_loadscreen(void) {
    u32 sp20[8] __attribute__((aligned(16)));
    u32 sp40[4] __attribute__((aligned(16)));
    u32 sp5c;
    s32 res;
    s32 i;
    u32 *p20 = sp20;
    u32 *p40 = sp40;

    GP32(0x1220) = 0;
    GP32(0x1224) = 4;
    ui_select_bimg(-1);
    res = cdrom_load_file(res_build_loadscreen_path(), &sp5c);
    if (res == 0) {
        GP32(0x142c) = 0;
        gfx_screen_fade_loop(1, 0);
        gfx_enter_frontend_display();
        return;
    }

    GP32(0x142c) = ipu_decode_image(res, sp5c);
    heap_free(res);
    gfx_screen_fade_loop(1, 0);
    gfx_enter_frontend_display();

    if (p20 != 0) {
        p20[0] = 0;
        p20[1] = 0;
        p20[2] = 0x3f800000;
        p20[3] = 0x3f800000;
        p20[4] = 0x3f800000;
        p20[5] = 0x3f800000;
        p20[6] = 0x3f800000;
        p20[7] = 0x3f800000;
    }
    p40[0] = 0;
    p40[1] = 0;
    p40[2] = 0;

    i = 0;
    while (i < 30) {
        u32 base;
        u32 t3;
        s32 a2, v1, a0, a1;
        volatile f32 ftmp;
        union { f32 f; u32 u; } half, step;

        gs_ot_reset_frame();
        render_reset_cursor();
        prim_reset_buffer();
        ui_clear_state_flag_800();
        frontend_draw_load_progress(0);

        base = GP32(-0x7b50);
        *(u64 *)(base + 0x280) = 0x89ULL;
        *(u64 *)(base + 0x330) |= 0x40000ULL;
        t3 = base + 0x280 + 0xc0;
        *(u64 *)(t3 + 0x00) = 0x89ULL;
        *(u64 *)(t3 + 0xb0) |= 0x40000ULL;

        *(u64 *)(GP32(-0x7b50) + 0x590) = 0x40ULL;
        base = GP32(-0x7b50);
        *(u8 *)(base + 0x5a0) = (*(u8 *)(base + 0x5a0) & ~1) | 0;
        base = GP32(-0x7b50);
        *(u64 *)(base + 0x600) |= 0x20000ULL;

        base = GP32(-0x7b50);
        *(u64 *)(base + 0x2c0) = 0x3180aULL;
        *(u64 *)(base + 0x330) |= 0x2000000ULL;
        t3 = base + 0x280 + 0xc0;
        *(u64 *)(t3 + 0x40) = 0x3180aULL;
        *(u64 *)(t3 + 0xb0) |= 0x2000000ULL;
        render_flush_dirty_state();

        base = GP32(-0x7b50);
        if (*(s32 *)(base + 0x608) != 0) {
            gs_ot_add_copy(*(u32 *)(base + 0x574), *(s32 *)((u8 *)(base) + 0x608));
            base = GP32(-0x7b50);
            *(s32 *)(base + 0x610) = *(s32 *)(base + 0x610) + *(s32 *)(base + 0x608);
            base = GP32(-0x7b50);
            a2 = *(s32 *)(base + 0x614);
            v1 = *(s32 *)(base + 0x610);
            a0 = *(s32 *)(base + 0x570);
            a1 = (a2 << 5) - a2;
            a1 = a1 << 2;
            a2 = a1 + a2;
            a1 = a2 << 2;
            a1 = a2 + a1;
            a1 = a1 << 8;
            a0 = a0 + a1;
            v1 = v1 << 4;
            *(s32 *)(base + 0x574) = a0 + v1;
            base = GP32(-0x7b50);
            *(s32 *)(base + 0x608) = 0;
        }

        ftmp = (f32)i;
        p40[0] = 0;
        p40[1] = 0;
        p40[2] = 0;
        half.u = 0x3f000000;
        step.u = 0x3d088889;
        *(f32 *)&p40[3] = (f32)(s32)ftmp * half.f * step.f;
        base = GP32(-0x6640);
        ps2_copy_qword((void *)(base + 0xc0), p40);

        prim_draw(6, p20, 0, 0, 2);
        gs_wait_vsync();
        gs_ot_kick();
        RR_GsSyncPathZero();
        i++;
    }

    if (GP8(0xace) == 0) {
        ui_select_bimg(-1);
    }
}
