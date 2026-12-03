/* @orig func_00183750 0x00183750 */
#include "ps2types.h"

extern void strcat(void *a0, const void *a1);
extern void heap_free(s32 a0);
extern s32 cdrom_load_file(void *a0, u32 *a1);
extern void gs_swap_buffers(void);
extern void gs_ot_add_copy(u32, s32);
extern void gs_ot_kick(void);
extern void render_flush_dirty_state(void);
extern void prim_draw(s32 a0, volatile void *a1, s32 a2, s32 a3, s32 a4);
extern void gfx_clear_screen(f32 f12, f32 f13, f32 f14);
extern void gfx_begin_frame(void);
extern void ui_select_bimg(s32 a0);
extern void ui_draw_wave_background(s32 a0);
extern u32 ipu_decode_image(s32 a0, u32 a1);
extern void mpeg_sys_init(void);
extern void mpeg_sys_shutdown(void);
extern void mpeg_play_file(void *a0, const void *a1, s32 a2, s32 a3);
extern void gfx_init_frame_state(void);
extern void gfx_screen_fade_loop(s32 a0, s32 a1);

extern f32 D_001E88F8;
extern s16 D_001E88FC;
extern u8 D_001E88FE;
extern u8 D_001E8900[];
extern u8 D_001E8910[];
extern u8 D_001E8920[];
extern u8 D_001E8930[];
extern u8 D_001A7650[];

/* Plays intro movies/logos and runs the 310-frame splash screen display loop. */
void frontend_play_intro_movies(void) {
    u8 path_buf[0x100];
    u32 sp120[8] __attribute__((aligned(16)));
    u32 sp140[4] __attribute__((aligned(16)));
    u32 sp15c;
    s32 res;
    s32 i;
    u32 *p120 = sp120;
    u32 *p140 = sp140;

    ui_select_bimg(-1);
    mpeg_sys_init();
    gfx_init_frame_state();
    gfx_screen_fade_loop(0, 0);

    *(f32 *)(path_buf + 0) = D_001E88F8;
    *(s16 *)(path_buf + 4) = D_001E88FC;
    *(u8 *)(path_buf + 6) = D_001E88FE;
    strcat(path_buf, D_001E8900);
    strcat(path_buf, D_001E8910);
    mpeg_play_file(path_buf, 0, 0, 0);
    mpeg_sys_shutdown();

    *(f32 *)(path_buf + 0) = D_001E88F8;
    *(s16 *)(path_buf + 4) = D_001E88FC;
    *(u8 *)(path_buf + 6) = D_001E88FE;
    strcat(path_buf, D_001E8900);
    strcat(path_buf, D_001E8920);
    res = cdrom_load_file(path_buf, &sp15c);
    if (res != 0) {
        GP32(0x142c) = ipu_decode_image(res, sp15c);
        heap_free(res);
    } else {
        GP32(0x142c) = 0;
    }

    if (p120 != 0) {
        p120[0] = 0;
        p120[1] = 0;
        p120[2] = 0x3f800000;
        p120[3] = 0x3f800000;
        p120[4] = 0x3f800000;
        p120[5] = 0x3f800000;
        p120[6] = 0x3f800000;
        p120[7] = 0x3f800000;
    }
    p140[0] = 0;
    p140[1] = 0;
    p140[2] = 0;

    for (i = 0; i < 0x136; i++) {
        u32 base;
        u32 t3;
        s32 a2, v1, a0, a1;

        gfx_begin_frame();
        gfx_clear_screen(0.0f, 0.0f, 0.0f);
        if (GP32(0x142c) != 0) {
            ui_draw_wave_background(0x800);
        }

        base = GP32(-0x7b50);
        *(u64 *)(base + 0x280) = 0x89ULL;
        *(u64 *)(base + 0x330) |= 0x40000ULL;
        t3 = base + 0x280 + 0xc0;
        *(u64 *)(t3 + 0x00) = 0x89ULL;
        *(u64 *)(t3 + 0xb0) |= 0x40000ULL;

        *(u64 *)(GP32(-0x7b50) + 0x590) = 0x40ULL;
        base = GP32(-0x7b50);
        *(u8 *)(base + 0x5a0) &= 0xfe;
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

        p140[0] = 0;
        p140[1] = 0;
        p140[2] = 0;
        if (i < 20) {
            *(f32 *)&p140[3] = (f32)(s32)(f32)i * 0.5f * 0.05f;
        } else {
            *(f32 *)&p140[3] = 0.5f;
        }

        base = GP32(-0x6640);
        ps2_copy_qword((void *)(base + 0xc0), p140);

        prim_draw(6, p120, 0, 0, 2);
        gs_swap_buffers();
        gs_ot_kick();
    }

    mpeg_sys_init();
    *(f32 *)(path_buf + 0) = D_001E88F8;
    *(s16 *)(path_buf + 4) = D_001E88FC;
    *(u8 *)(path_buf + 6) = D_001E88FE;
    strcat(path_buf, D_001E8900);
    strcat(path_buf, D_001E8930);
    mpeg_play_file(path_buf, D_001A7650, 0, 2);
    mpeg_sys_shutdown();
    ui_select_bimg(-1);
}
