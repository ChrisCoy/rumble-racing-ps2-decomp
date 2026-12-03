/* @orig func_001B7FE0 0x001B7FE0 */
#include "ps2types.h"

extern void gs_swap_buffers(void);
extern void gs_wait_vsync(void);
extern void pad_poll_all(void);
extern void gs_ot_reset_frame(void);
extern void gs_ot_select_layer(s32 a0);
extern void gs_ot_set_layer_offset(s32 a0);
extern void gs_ot_set_mode(u8, f32);
extern void gs_ot_add_copy(u32, s32);
extern void gs_ot_kick(void);
extern void RR_GsSyncPathZero(void);
extern void render_reset_cursor(void);
extern void render_flush_dirty_state(void);
extern void prim_reset_buffer(void);
extern void prim_draw(s32 a0, volatile void *a1, s32 a2, s32 a3, s32 a4);
extern void prim_set_viewport(s32 a0, s32 a1, s32 a2, s32 a3);
extern void audio_update(void);
extern void audio_set_ch3_volume(s32 a0);
extern s32 audio_get_ch3_volume(void);

/* Performs screen clear/fade transition over 1, 2, or 30 frames with optional audio fade. */
void mpeg_play_movie(u32 a0) {
    volatile u32 sp50[8];
    volatile u32 sp70[4];
    s32 s1;
    s32 s2;
    s32 s0;
    u32 base;
    volatile u32 *p50 = sp50;
    volatile u32 *p70 = sp70;

    if ((a0 & 0xff) & 4) {
        s1 = audio_get_ch3_volume();
    }

    gs_ot_select_layer(0);
    gs_ot_set_layer_offset(0);
    gs_ot_set_mode(1, 0.0f);

    p70[0] = 0;
    p70[1] = 0;
    p70[2] = 0;
    if ((a0 & 0xff) & 2) {
        p70[3] = 0x3ec7ae14;
    } else {
        p70[3] = 0;
    }

    if (p70 == 0) {
        *(u32 *)(GP32(-0x6640) + 0xc0) = 0x3f000000;
        *(u32 *)(GP32(-0x6640) + 0xc4) = 0x3f000000;
        *(u32 *)(GP32(-0x6640) + 0xc8) = 0x3f000000;
        *(u32 *)(GP32(-0x6640) + 0xcc) = 0x3f800000;
    } else {
        base = GP32(-0x6640);
        *(u32 *)(base + 0xc0) = p70[0];
        *(u32 *)(base + 0xc4) = p70[1];
        *(u32 *)(base + 0xc8) = p70[2];
        *(u32 *)(base + 0xcc) = p70[3];
    }

    if (p50 != 0) {
        p50[0] = 0;
        p50[1] = 0;
        p50[2] = 0x3f800000;
        p50[3] = 0x3f800000;
        p50[4] = 0x3f800000;
        p50[5] = 0x3f800000;
        p50[6] = 0x3f800000;
        p50[7] = 0x3f800000;
    }

    prim_set_viewport(0, 0, 0x200, 0x1c0);
    RR_GsSyncPathZero();

    if ((a0 & 0xff) & 2) {
        s2 = 30;
    } else if ((a0 & 0xff) & 1) {
        s2 = 2;
    } else {
        s2 = 1;
    }

    s0 = 0;
    while (s0 < s2) {
        u32 t3;
        s32 ca2, cv1, ca0, ca1;

        gs_ot_reset_frame();
        render_reset_cursor();
        prim_reset_buffer();

        base = GP32(-0x7b50);
        if ((a0 & 0xff) & 1) {
            *(u64 *)(base + 0x290) = 0xdf000001ff0000ULL;
            *(u64 *)(base + 0x330) |= 0x400ULL;
            *(u64 *)(base + 0x350) = 0xdf000001ff0000ULL;
            *(u64 *)(base + 0x3f0) |= 0x400ULL;
        } else {
            *(u64 *)(base + 0x290) = 0x1bf000001ff0000ULL;
            *(u64 *)(base + 0x330) |= 0x400ULL;
            *(u64 *)(base + 0x350) = 0x1bf000001ff0000ULL;
            *(u64 *)(base + 0x3f0) |= 0x400ULL;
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
            ca2 = *(s32 *)(base + 0x614);
            cv1 = *(s32 *)(base + 0x610);
            ca0 = *(s32 *)(base + 0x570);
            ca1 = (ca2 << 5) - ca2;
            ca1 = ca1 << 2;
            ca2 = ca1 + ca2;
            ca1 = ca2 << 2;
            ca1 = ca2 + ca1;
            ca1 = ca1 << 8;
            ca0 = ca0 + ca1;
            cv1 = cv1 << 4;
            *(s32 *)(base + 0x574) = ca0 + cv1;
            base = GP32(-0x7b50);
            *(s32 *)(base + 0x608) = 0;
        }

        prim_draw(6, p50, 0, 0, 2);
        pad_poll_all();
        if (((a0 & 0xff) & 1) == 0) {
            gs_wait_vsync();
        }
        gs_ot_kick();
        RR_GsSyncPathZero();
        if ((a0 & 0xff) & 1) {
            gs_swap_buffers();
        }
        if ((a0 & 0xff) & 4) {
            audio_set_ch3_volume((s1 * ((s2 - 1) - s0)) / (s2 - 1));
            audio_update();
        }
        s0++;
    }

    if ((a0 & 0xff) & 2) {
        mpeg_play_movie((a0 & 0xff) & 1);
    }
    if ((a0 & 0xff) & 4) {
        audio_set_ch3_volume(s1);
    }
}
