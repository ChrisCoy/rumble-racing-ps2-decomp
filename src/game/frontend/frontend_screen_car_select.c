/* @orig func_00191A80 0x00191A80 */
#include "ps2types.h"

/*
 * func_00191A80: car / colour selection screen, one frame (draw + input) for every local player.
 *
 *   m = *(gp+4620) screen state: +2 / +4 s16 screen codes (1200 = leaving, 1300 = all ready, 200 = back),
 *   +6 init flag, +7 redraw flag, +224 frame counter, +1120 phase, +1121 viewport count, +1122.. 8-byte grid
 *   slots, +1190 s16 car model table (18 * car + 6 * colour), per player: +1932 car, +1934 colour, +1936,
 *   +1940 / +1952 timers, +1948 / +1950 spin flags, +1960.. 12-byte carousel (4 x {colour, car, model}),
 *   +1984 slide speed, +1986 s16 slide offset, +1990 slide latch, +1992 s8 grid state (0 picking, -1 back,
 *   1..7 grid slot, 100 done).
 *
 *   1. first frame (+6): reset the slide state, load the players' cars (001A55F0), set up the viewports
 *   2. per player: slide the carousel left / right (00189090 pad edges), then draw the panel: one viewport
 *      (stats bars, colour names, engine readout, the spinning "locked" car with two 001B6C70 sprites queued
 *      into the gp+13216 list) or split screen (GS scissor through gp-31568, per player panel)
 *   3. per player input: carousel slide, colour up / down, accept (grid slots +1122), back, random / all
 *   4. slide decay (gp+3012), redraw
 *
 * The scratch buffers stay at the original's sp offsets (sp+128 / +192 strings, sp+144 sprite template,
 * sp+324.. viewport) through SPB (frame_parity: C $sp == original $sp). The input handlers keep the
 * original's $s0 (it is left unchanged by the car-class pick for car ids >= 36): it starts as the caller's $s0.
 */

extern void frontend_showroom_poll_slots(s32 a0);
extern void frontend_select_car_slot(s32 player, s32 car, s32 colour);
extern void ui_select_bimg(s32 a0);
extern void ui_sprite_slot_bind_tex(s32 a0, s32 a1, s32 a2, s32 a3, s32 t0, s32 t1, s32 t2, s32 t3);
extern void ui_load_gimg_to_slot(s32 a0, s32 a1, s32 a2, s32 a3, s32 t0, s32 t1);
extern void frontend_music_fade_control(s32 a0);
extern void frontend_showroom_setup_views(s32 a0, s32 a1, s32 a2, f32 f12, f32 f13);
extern void audio_set_engine_preview_car(s32 a0);
extern void ui_draw_wave_background(s32 a0);
extern void ui_highlight_pulse(void *x, void *y, void *z, s32 n);
extern void ui_pad_poll(void);
extern void frontend_showroom_update(s32 n);
extern void frontend_render_3d_scene(s32 a0, s32 a1, s32 a2);
extern s32 ui_pad_button_hit(s32 mask, s32 pad, s32 mode);
extern void frontend_draw_car_grid_rows(s32 a0, s32 a1, s32 a2, s32 a3);
extern void frontend_preview_request_car(s32 a0, s32 a1, s32 a2);
extern void ui_load_cari_to_slot(s32 model, s32 a1);
extern void ui_draw_frame_border(s32 a0, s32 a1, s32 a2, s32 a3, s32 t0, s32 t1, s32 t2, s32 t3);
extern void ui_draw_rect(s32 a0, s32 a1, s32 a2, s32 a3, s32 t0, s32 t1, s32 t2, s32 t3);
extern void ui_text_select_font(s32 a0);
extern void ui_text_set_shadow(f32 a, f32 b);
extern u32 ui_string_get(s32 id);
extern void ui_text_draw(s32 a0, s32 a1, s32 a2, u32 text, s32 t0, s32 t1, s32 t2);
extern void ui_text_set_alpha(f32 a);
extern s32 frontend_get_car_unlock(s32 car, s32 colour);
extern void text_set_scale_xy(f32 a, f32 b);
extern void text_set_advance_scale(f32 a);
extern void ui_text_set_outline(f32 a);
extern void ui_draw_sprite_quad(f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, s32 a0);
extern void frontend_render_car_preview(s32 a0, s32 a1, s32 a2);
extern void frontend_render_3d_preview(s32 a0, s32 a1, f32 f12, f32 f13, f32 f14, f32 f15, f32 f16, f32 f17);
extern void prim_set_viewport_from_cam(s32 a0);
extern void particle_sys_render(s32 a0);
extern void ui_draw_button_box(s32 a0, u32 text, s32 a2, s32 a3);
extern void ui_draw_help_banner(s32 a0, u32 a1, s32 a2, s32 a3, s32 t0, s32 t1); /* original also sets $t2 (0 / 1 / 3), unused */
extern void sprintf(void *dst, const void *fmt, u32 a2, s32 a3);
extern void gs_ot_select_layer(s32 a0);
extern void gs_ot_set_mode(s32 a0, f32 f12);
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(s32 a0, s32 a1);
extern void ui_set_global_alpha(f32 a);
extern s32 pad_get_type(s32 player);
extern void ui_draw_line(s32 r, s32 g, s32 b, s32 x0, s32 y0, s32 x1, s32 y1, s32 thickness, s64 alpha_mode);
extern void audio_play_ui_sfx(s32 sfx, s32 a1);
extern void audio_clear_engine_flag_b(void);
extern void ui_pad_update_repeat(void);
extern void gs_ot_init_frame_tags(void);

extern u8 D_0022871A;
extern u8 D_0022871B;
extern u8 D_0022889A[];
extern u8 D_0022889C[];
extern u8 D_0022889E[];
extern u8 D_002288A0[];
extern u8 D_002288A1[];
extern u8 D_002288A2[];
extern u8 D_002288A8[];
extern u8 D_002288A9[];
extern u8 D_001E8C40[];
extern u8 D_001E8C48[];

/* the original only uses s0..s5 and no callee-saved FPRs: keep GCC's save area below the sp+128 buffers and
   the callees' FPR spills (stale stack read back by 001A0F20) equal to the caller's values */
register u32 rsv_s6 __asm__("$22");
register u32 rsv_s7 __asm__("$23");
register u32 rsv_fp __asm__("$30");
register f32 rsv_f20 __asm__("$f20");
register f32 rsv_f21 __asm__("$f21");
register f32 rsv_f22 __asm__("$f22");
register f32 rsv_f23 __asm__("$f23");
register f32 rsv_f24 __asm__("$f24");
register f32 rsv_f25 __asm__("$f25");
register f32 rsv_f26 __asm__("$f26");
register f32 rsv_f27 __asm__("$f27");
register f32 rsv_f28 __asm__("$f28");
register f32 rsv_f29 __asm__("$f29");
register f32 rsv_f30 __asm__("$f30");
register f32 rsv_f31 __asm__("$f31");

#define SPB(off)   ({ u8 *p_; p_ = (__typeof__(p_))__builtin_stack_address(); __asm__ volatile("" : "+r"(p_));   /* opaque $sp: no visible N($sp) for frame_parity */ p_ + (off); })
#define SW(off)    (*(s32 *)SPB(off))
#define SF(off)    (*(f32 *)SPB(off))
#define FB(bits)   ({ f32 k_ = ((union { u32 u; f32 f; }){ .u = (bits) }).f; __asm__ volatile("" : "+f"(k_)); k_; })
#define NOHOIST() __asm__ volatile("" : "+r"(m))
/* the original moves arguments with paddub (128-bit), so a0..a2 mostly reach the callees with zero upper halves
   (001C6A90 keeps them in s0.., its callees spill them with sq, read back as stale stack). GCC's move / li keep
   whatever upper half a callee left: a0..a2 are cleared before every call. (Clearing a3..t3 too, or the
   s-registers, matches the original less often: it sets those with li / lw, which keep the upper half.) */
#define ARGS_HI0() __asm__ volatile("pcpyld $4,$0,$4\n\tpcpyld $5,$0,$5\n\tpcpyld $6,$0,$6" ::: "$4", "$5", "$6")
/* keep s0..s5 / m live in their registers across a call that reads them */
#define KEEP() __asm__ volatile("" :: "r"(s0), "r"(s1), "r"(m), "r"(s3), "r"(s4), "r"(s5))
#define Q(p)       (*(u128 *)(p))
#define NPL        (*(volatile u8 *)&D_0022871A)
#define M8(off)    (m[(off)])
#define MS8(off)   (*(s8 *)(m + (off)))
#define M16(off)   (*(s16 *)(m + (off)))
#define M32(off)   (*(s32 *)(m + (off)))
#define GPW(off)   (*(s32 *)(ps2_gp + (off)))
#define GPF(off)   (*(f32 *)(ps2_gp + (off)))
#define MODEL(car, col) (*(s16 *)(m + 1190 + 18 * (u32)(car) + 6 * (u32)(col)))
#define CARNAME(i) (*(u32 *)(ps2_gp - 27248 + 28 * (u32)(i)))

static inline s32 half(s32 v)
{
    return v / 2;
}
static inline f32 min1(f32 x)
{
    return (x <= 1.0f) ? x : 1.0f;
}
/* r | g << 8 | b << 16 | a << 25 (the original's alpha shift) from four floats clamped to <= 1 */
static inline u32 pack_rgba(const f32 *c)
{
    s32 a = (s32)(255.0f * min1(c[3]));
    s32 b = (s32)(255.0f * min1(c[2]));
    s32 r = (s32)(255.0f * min1(c[0]));
    s32 g = (s32)(255.0f * min1(c[1]));
    return ((u32)(r & 0xFF) | ((u32)(g & 0xFF) << 8)) | ((u32)(b & 0xFF) << 16) | ((u32)(a & 0xFF) << 25);
}
static inline void queue_sprite(u32 col_lo, u32 col_hi, f32 scale, u8 kind)
{
    u8 *qb = *(u8 **)(ps2_gp + 13216);
    s32 n = *(s32 *)(qb + 7680);
    if (n < 160) {
        u8 *e;
        *(s32 *)(qb + 7680) = n + 1;
        e = *(u8 **)(ps2_gp + 13216) + n * 48;
        *(u32 *)(e + 16) = col_lo;
        *(u32 *)(e + 20) = col_hi;
        Q(e) = Q(SPB(144));
        *(f32 *)(e + 24) = scale;
        *(u32 *)(e + 28) = 0;
        *(u32 *)(e + 32) = 0;
        e[36] = 0;
        e[38] = 0;
        e[37] = kind;
    }
}
static inline f32 u32_to_f32(u32 v)
{
    return (f32)v;
}

/* per player carousel (12 bytes) and slide offset, recomputed from m and s1 (no extra live registers) */
#define e   (m + 12 * s1)
#define pos ((s16 *)(m + 1986 + 2 * s1))

/* -O2 parks ~72 bytes of call-crossing temporaries below its register saves, which then reach sp+128 (the
   original's string buffer, overwritten by 0011AA40): pin the level whose frame fits below the buffers */
void frontend_screen_car_select(void) __attribute__((optimize("Os")));
void frontend_screen_car_select(void)
{
    /* the original's register assignment: callees read the caller's s1 / s2 / s4 (001C6A90 and what it calls
       spill them to stack read back later), and the input loop's s3 / s0 carry over (from the draw loop / the
       caller) */
    register s32 s0 __asm__("$16");
    register s32 s1 __asm__("$17");
    register u8 *m __asm__("$18");
    register s32 s3 __asm__("$19");
    register s32 s4 __asm__("$20");
    register s32 s5 __asm__("$21");

    __asm__ volatile("" : "=r"(s0), "=r"(s3), "=r"(s4), "=r"(s5));
    m = *(u8 **)(ps2_gp + 4620);

    if (m[6] != 0) {
        ARGS_HI0();
        frontend_showroom_poll_slots(1);
        for (s1 = 0; s1 < (s32)NPL; s1++) {
            M8(1984 + s1) = 0;
            M16(1986 + s1 * 2) = 0;
            M8(1990 + s1) = 0;
            M32(1920 + s1 * 4) = 0;
        }
        if (M16(2) != 1200) {
            M8(1992) = 0;
            M8(1993) = (NPL == 1) ? 100 : 0;
            M8(1120) = 0;
            for (s0 = 0; s0 < 8; s0++) {
                M8(1125 + s0 * 8) = 100;
            }
            for (s1 = 0; s1 < (s32)NPL; s1++) {
                ARGS_HI0();
                frontend_select_car_slot(s1, D_0022889A[s1], D_0022889C[s1]);
            }
        } else {
            for (s1 = 0; s1 < (s32)NPL; s1++) {
                s32 st = MS8(1992 + s1);
                if (st == 0) {
                    ARGS_HI0();
                    frontend_select_car_slot(s1, D_0022889A[s1], D_0022889C[s1]);
                } else if (st == -1) {
                    ARGS_HI0();
                    frontend_select_car_slot(s1, D_0022889E[s1], D_002288A0[s1]);
                } else if (st > 0 && st < 8) {
                    ARGS_HI0();
                    frontend_select_car_slot(s1, D_002288A1[st], D_002288A8[st]);
                }
            }
        }
        if (M8(1120) == 0) {
            M8(1121) = NPL;
        } else if (M8(1120) == 1) {
            M8(1121) = 1;
        }
        if (M8(1121) == 1) {
            ARGS_HI0();
            ui_select_bimg(9);
            ARGS_HI0();
            ui_sprite_slot_bind_tex(144, 16, 1, 7, 16, 16, 16, 16);
        } else {
            ARGS_HI0();
            ui_select_bimg(-1);
            ARGS_HI0();
            ui_load_gimg_to_slot(3, 8, 128, 128, 128, 128);
            ARGS_HI0();
            ui_load_gimg_to_slot(4, 9, 128, 128, 128, 128);
        }
        if (M16(2) != 1200) {
            ARGS_HI0();
            frontend_music_fade_control(-1);
            ARGS_HI0();
            frontend_showroom_setup_views(M8(1121), 1, 0, 0.0f, FB(0x3EC90FDB));
        } else {
            ARGS_HI0();
            frontend_showroom_setup_views(M8(1121), 1, 3, 0.0f, FB(0x3EC90FDB));
        }
        ARGS_HI0();
        audio_set_engine_preview_car(M8(1121));
    }
    ARGS_HI0();
    frontend_showroom_poll_slots(0);
    if (M8(1121) == 1) {
        ARGS_HI0();
        ui_draw_wave_background(2048);
    }
    ARGS_HI0();
    ui_highlight_pulse(SPB(324), SPB(328), SPB(332), 2);
    {
        s32 x = SW(324), y = SW(328), z = SW(332);
        SW(324) = x << 3;
        SW(328) = y << 3;
        SW(332) = z << 3;
    }
    ARGS_HI0();
    ui_pad_poll();
    ARGS_HI0();
    frontend_showroom_update(M8(1121));

    /* ---------------- per player: slide + draw ---------------- */
    for (s1 = 0; s1 < (s32)M8(1121); s1++) {
        s32 sc;
        NOHOIST();

        s3 = (M8(1121) == 1) ? 107 : 91;

        ARGS_HI0();
        frontend_render_3d_scene(s1, M8(1121), 1);
        sc = MS8(1984 + s1);
        if (sc < 0) {
            if (-s3 < *pos) {
                *pos = (s16)(*pos + sc);
                if (-s3 < *pos) {
                    ARGS_HI0();
                    frontend_draw_car_grid_rows(s1, 0, 3, 1);
                    goto drawn;
                }
                if (ui_pad_button_hit(0x2000, s1, 0) != 0) {
                    M8(1990 + s1) = 1;
                } else {
                    *pos = (s16)-s3;
                    ARGS_HI0();
                    frontend_draw_car_grid_rows(s1, 0, 3, 1);
                    goto drawn;
                }
            }
            /* slid one slot left */
            s4 = e[1962];
            for (s0 = 0; s0 < 3; s0++) {
                u8 a = e[1963 + s0 * 3], b = e[1964 + s0 * 3], c = e[1965 + s0 * 3];
                e[1960 + s0 * 3] = a;
                e[1961 + s0 * 3] = b;
                e[1962 + s0 * 3] = c;
            }
            e[1971] = (u8)s4;
            M8(1932 + s1) = e[1964];
            if (M8(1990 + s1) == 0) {
                ARGS_HI0();
                frontend_preview_request_car(s1, e[1964], M8(1934 + s1));
            }
            if (M8(1990 + s1) != 0) {
                *pos = (s16)(*pos + s3);
                e[1969] = M8(1934 + s1);
                if (M8(1932 + s1) >= 34) {
                    e[1970] = (u8)-(34 - MS8(1932 + s1));
                } else {
                    e[1970] = (u8)(MS8(1932 + s1) + 2);
                }
                ARGS_HI0();
                ui_load_cari_to_slot(MODEL(e[1970], e[1969]), e[1971]);
                ARGS_HI0();
                frontend_draw_car_grid_rows(s1, 0, 3, 1);
            } else {
                ARGS_HI0();
                frontend_draw_car_grid_rows(s1, 0, 2, 0);
                M8(1984 + s1) = 0;
            }
        } else if (sc > 0) {
            if (*pos < 0) {
                *pos = (s16)(*pos + sc);
                if (*pos < 0) {
                    ARGS_HI0();
                    frontend_draw_car_grid_rows(s1, 0, 3, 1);
                    goto drawn;
                }
                if (ui_pad_button_hit(0x8000, s1, 0) != 0) {
                    M8(1990 + s1) = 1;
                } else {
                    *pos = 0;
                    ARGS_HI0();
                    frontend_draw_car_grid_rows(s1, 0, 3, 1);
                    goto drawn;
                }
            }
            /* slid one slot right */
            M8(1932 + s1) = e[1964];
            if (M8(1990 + s1) == 0) {
                ARGS_HI0();
                frontend_preview_request_car(s1, e[1964], M8(1934 + s1));
            }
            if (M8(1990 + s1) != 0) {
                u8 a, b, c;
                *pos = (s16)(*pos - s3);
                s0 = e[1971];
                a = e[1966]; b = e[1967]; c = e[1968];
                e[1969] = a; e[1970] = b; e[1971] = c;
                a = e[1963]; b = e[1964]; c = e[1965];
                e[1966] = a; e[1967] = b; e[1968] = c;
                a = e[1960]; b = e[1961]; c = e[1962];
                e[1963] = a; e[1964] = b; e[1965] = c;
                e[1962] = (u8)s0;
                e[1960] = M8(1934 + s1);
                if (M8(1932 + s1) < 2) {
                    e[1961] = (u8)(MS8(1932 + s1) + 34);
                } else {
                    e[1961] = (u8)(MS8(1932 + s1) - 2);
                }
                ARGS_HI0();
                ui_load_cari_to_slot(MODEL(e[1961], e[1960]), e[1962]);
                ARGS_HI0();
                frontend_draw_car_grid_rows(s1, 0, 3, 1);
            } else {
                ARGS_HI0();
                frontend_draw_car_grid_rows(s1, 0, 2, 0);
                M8(1984 + s1) = 0;
            }
        } else {
            ARGS_HI0();
            frontend_draw_car_grid_rows(s1, 0, 2, 0);
        }
    drawn:
        if (M8(1121) == 1) {
            /* ---- single viewport panel ---- */
            s4 = M8(1934) * 43;
            ARGS_HI0();
            ui_draw_frame_border(half(SW(324)) + 82, half(SW(328)) + 82, half(SW(332)) + 92, 237, 34, 340, 101, 1);
            ARGS_HI0();
            ui_draw_rect(140, 142, 142, 34, s4 + 40, 119, s4 + 66, -201);
            ARGS_HI0();
            ui_draw_frame_border(0, 0, 0, 34, s4 + 40, 118, s4 + 66, 2);
            ARGS_HI0();
            ui_text_select_font(1);
            ARGS_HI0();
            ui_text_set_shadow(2.0f, FB(0x3F733333));
            s4 = (M8(1934) != 0) ? 230 : 10;
            ARGS_HI0();
            ui_text_draw(230, 230, s4, ui_string_get(4008), 72, 42, 1);
            s4 = (M8(1934) == 1) ? 10 : 230;
            ARGS_HI0();
            ui_text_draw(230, 230, s4, ui_string_get(4009), 71, 85, 1);
            s4 = (M8(1934) == 2) ? 10 : 230;
            ARGS_HI0();
            ui_text_draw(230, 230, s4, ui_string_get(4010), 71, 128, 1);
            ARGS_HI0();
            ui_text_set_shadow(0.0f, 0.0f);
            ARGS_HI0();
            ui_text_select_font(3);
            ARGS_HI0();
            ui_text_set_alpha(FB(0x3E6147AE));
            ARGS_HI0();
            ui_text_draw(5, 5, 5, CARNAME(M8(1964)), 293, 135, 1);
            ARGS_HI0();
            ui_text_set_alpha(1.0f);
            ARGS_HI0();
            ui_text_draw(230, 230, 230, CARNAME(M8(1964)), 286, 128, 1);
            if ((frontend_get_car_unlock(M8(1932), M8(1934)) & 0xFF) == 1) {
                s32 k;
                s5 = *(u8 *)(ps2_gp - 27236 + 28 * (u32)M8(1964));
                ARGS_HI0();
                ui_text_select_font(0);
                ARGS_HI0();
                text_set_scale_xy(FB(0x3F570A3D), FB(0x3F666666) * GPF(-23872));
                ARGS_HI0();
                text_set_advance_scale(FB(0x3F866666));
                ARGS_HI0();
                ui_text_set_outline(FB(0x3F19999A));
                ARGS_HI0();
                ui_text_set_shadow(2.0f, 1.0f);
                ARGS_HI0();
                ui_text_draw(200, 200, 200, ui_string_get(2905), 438, 341, 2);
                ARGS_HI0();
                ui_text_draw(200, 200, 200, ui_string_get(2906), 438, 356, 2);
                ARGS_HI0();
                ui_text_draw(200, 200, 200, ui_string_get(2907), 438, 371, 2);
                ARGS_HI0();
                ui_text_set_outline(0.0f);
                ARGS_HI0();
                ui_text_set_shadow(0.0f, 0.0f);
                for (k = 0; k < 3; k++) {
                    static const u32 top[3] = { 0x43AC8000U, 0x43B40000U, 0x43BB8000U };
                    static const u32 bot[3] = { 0x43AF8000U, 0x43B70000U, 0x43BE8000U };
                    f32 v = GPF(-23040 + 4 * k + 12 * s5);
                    s4 = (s32)(FB(0x41A80000) * v) - 11;
                    ARGS_HI0();
                    ui_draw_rect(5, 5, 5, 442, 343 + 15 * k, s4 * 6 + 443, 352 + 15 * k, -181);
                    for (s0 = 0; s0 < s4; s0++) {
                        ARGS_HI0();
                        ui_draw_sprite_quad((f32)(s0 * 6 + 442), FB(top[k]), (f32)(s0 * 6 + 448), FB(bot[k]), 0.0f, 7);
                    }
                }
            }
            if (MS8(1992) != 100) {

                ARGS_HI0();
                frontend_render_car_preview(0, 1, 1);
                if (MS8(1984) == 0) {
                    if ((frontend_get_car_unlock(M8(1932), M8(1934)) & 0xFF) == 0) {
                        M8(1950) = 0xFF;
                        M8(1948) = 1;
                    } else {
                        M8(1950) = 1;
                    }
                    if (MS8(1950) == 1 && M32(1952) == 0) {
                        M8(1948) = 0;
                    }
                }
                if (M8(1948) != 0) {
                    ARGS_HI0();
                    frontend_render_3d_preview(0, 4, 0.0f, -((f32)(15000 - M32(1952)) / FB(0x459C4000)), 1.0f, 0.0f, 0.0f, 0.0f); KEEP();
                }

                ARGS_HI0();
                frontend_render_3d_scene(0, 1, 0);

                ARGS_HI0();
                frontend_render_car_preview(0, 1, 0);
                ARGS_HI0();
                prim_set_viewport_from_cam(M32(216));
                if ((frontend_get_car_unlock(M8(1932), M8(1934)) & 0xFF) == 0 && M32(1940) == 15000) {
                    u32 colA, colB;
                    f32 sc1;
                    Q(SPB(144)) = Q(ps2_gp - 19504);
                    SF(144) = FB(0x3F408000) * GPF(-23876);
                    SF(148) = FB(0x3F48590B) * GPF(-23872);
                    Q(SPB(160)) = Q(ps2_gp - 19488);
                    Q(SPB(176)) = Q(ps2_gp - 19472);
                    sc1 = FB(0x3E200000) * GPF(-23876);
                    SF(188) = FB(0x3DB851EC) + FB(0x3A83126F) * (f32)(GPW(3024) % 40);
                    colA = pack_rgba((f32 *)SPB(176));
                    colB = pack_rgba((f32 *)SPB(160));
                    queue_sprite(colB, colA, sc1, 7);
                    *(u32 *)SPB(188) = 0x3E051EB8U;
                    sc1 = FB(0x3D800000) * GPF(-23876);
                    colA = pack_rgba((f32 *)SPB(176));
                    colB = pack_rgba((f32 *)SPB(160));
                    queue_sprite(colB, colA, sc1, 2);
                    ARGS_HI0();
                    particle_sys_render(0);
                    *(s32 *)(*(u8 **)(ps2_gp + 13216) + 7680) = 0;
                    ARGS_HI0();
                    ui_draw_button_box(1, ui_string_get(4011), 385, 346);
                    ARGS_HI0();
                    frontend_render_3d_preview(0, 0, FB(0x43C08000), FB(0x43AA0000), FB(0x4059999A),
                                  FB(0x3C8EFA35) * u32_to_f32(*(u32 *)(m + 224) % 360U), 0.0f, 0.0f); KEEP();
                }
            }
            ARGS_HI0();
            ui_draw_help_banner(0, *(u32 *)(ps2_gp + 5040 + 72), 33, 400, 36, 474);
            if (MS8(1992) == -1 && *(s16 *)(ps2_gp + 4868) != -1) {
                ARGS_HI0();
                ui_draw_rect(25, 65, 0, 31, 175, 127, 194, 0);
                ARGS_HI0();
                ui_draw_frame_border(SW(324), SW(328), SW(332), 30, 174, 126, 194, 2);
                ARGS_HI0();
                ui_text_select_font(1);
                ARGS_HI0();
                ui_text_draw(230, 230, 230, ui_string_get(2902), 33, 173, 0);
            } else if (MS8(1992) > 0 && MS8(1992) < 8) {
                u32 t;
                ARGS_HI0();
                ui_draw_rect(25, 65, 0, 36, 172, 137, 192, 0);
                ARGS_HI0();
                ui_draw_frame_border(SW(324), SW(328), SW(332), 34, 172, 137, 192, 0);
                ARGS_HI0();
                ui_text_select_font(1);
                ARGS_HI0();
                t = ui_string_get(2903);
                ARGS_HI0();
                sprintf(SPB(128), D_001E8C40, t, MS8(1992));
                ARGS_HI0();
                ui_text_draw(230, 230, 230, (u32)SPB(128), 83, 171, 1);
                ARGS_HI0();
                ui_draw_help_banner(0, *(u32 *)(ps2_gp + 5116), 24, 201, 0, 0);
                if (D_0022871B != 6 && D_0022871B != 14) {
                    ARGS_HI0();
                    ui_draw_help_banner(0, *(u32 *)(ps2_gp + 5084), 24, 221, 0, 0);
                }
            }
            continue;
        }

        /* ---- split screen panel ---- */
        s5 = (s1 != 0) ? -9 : 0;
        ARGS_HI0();
        gs_ot_select_layer(*(s32 *)(*(u8 **)(ps2_gp - 26184) + 9028) - 1);
        ARGS_HI0();
        gs_ot_set_mode(2, 0.0f);
        {
            u8 *gs = *(u8 **)(ps2_gp - 31568);
            u64 sc = (u64)(s64)(s32)0 | ((u64)(s64)(s32)511 << 16) | ((u64)(s64)(s32)0 << 32) |
                     ((u64)(s64)(s32)223 << 48);
            *(u64 *)(gs + 656) = sc;
            *(u64 *)(gs + 816) |= 0x400;
            *(u64 *)(gs + 848) = sc;
            *(u64 *)(gs + 1008) |= 0x400;
        }
        ARGS_HI0();
        render_flush_dirty_state();
        {
            u8 *gs = *(u8 **)(ps2_gp - 31568);
            if (*(s32 *)(gs + 1544) != 0) {
                ARGS_HI0();
                gs_ot_add_copy(*(s32 *)(gs + 1396), *(s32 *)(gs + 1544));
                gs = *(u8 **)(ps2_gp - 31568);
                *(s32 *)(gs + 1552) = *(s32 *)(gs + 1552) + *(s32 *)(gs + 1544);
                gs = *(u8 **)(ps2_gp - 31568);
                *(s32 *)(gs + 1396) = *(s32 *)(gs + 1392) + *(s32 *)(gs + 1556) * 160000 + (*(s32 *)(gs + 1552) << 4);
                *(s32 *)(*(u8 **)(ps2_gp - 31568) + 1544) = 0;
            }
        }
        if (MS8(1992 + s1) != -1) {
            if (MS8(1992 + s1) == 100 || M16(4) == 1200) {
                ARGS_HI0();
                ui_set_global_alpha(FB(0x3F2CCCCD));
            } else {
                ARGS_HI0();
                ui_set_global_alpha(FB(0x3F59999A));
            }
            {
                f32 y = (f32)(s5 + 102);
                ARGS_HI0();
                ui_draw_sprite_quad(4.0f, y, FB(0x42E947AE), FB(0x42E147AE) + y, 1.0f, s1 + 8);
            }
            ARGS_HI0();
            ui_set_global_alpha(1.0f);
        }
        ARGS_HI0();
        ui_draw_frame_border(half(SW(324)) + 82, half(SW(328)) + 82, half(SW(332)) + 92, 265, s5 + 26, 352, s5 + 81, 2);
        s0 = s5 + 34 * M8(1934 + s1);
        ARGS_HI0();
        ui_draw_rect(140, 142, 142, 33, s0 + 33, 120, s0 + 55, -201);
        ARGS_HI0();
        ui_draw_frame_border(SW(324), SW(328), SW(332), 33, s0 + 33, 119, s0 + 55, 2);
        ARGS_HI0();
        ui_text_select_font(1);
        ARGS_HI0();
        ui_text_set_shadow(2.0f, FB(0x3F733333));
        ARGS_HI0();
        ui_text_draw(230, 230, 230, CARNAME(e[1964]), 136, s5 + 85, 0);
        ARGS_HI0();
        ui_text_select_font(1);
        s4 = (M8(1934 + s1) == 0) ? 10 : 230;
        ARGS_HI0();
        ui_text_draw(230, 230, s4, ui_string_get(4008), 38, s5 + 34, 0);
        s4 = (M8(1934 + s1) == 1) ? 10 : 230;
        ARGS_HI0();
        ui_text_draw(230, 230, s4, ui_string_get(4009), 38, s5 + 68, 0);
        s4 = (M8(1934 + s1) == 2) ? 10 : 230;
        ARGS_HI0();
        ui_text_draw(230, 230, s4, ui_string_get(4010), 38, s5 + 102, 0);
        ARGS_HI0();
        ui_text_set_shadow(0.0f, 0.0f);
        if (MS8(1992 + s1) == 0) {
            s4 = 17;
        } else if (MS8(1992 + s1) == 100) {
            s4 = 14;
        } else {
            s4 = 18;
        }
        if (s4 != -1) {
            ARGS_HI0();
            ui_draw_help_banner(s1, *(u32 *)(ps2_gp + 5040 + s4 * 4), 33, s5 + 200, 36, ((s4 == 18) ? 35 : 9) + 474);
        }
        if (MS8(1992 + s1) == -1) {
            ARGS_HI0();
            ui_draw_rect(25, 65, 0, 30, s5 + 154, 123, s5 + 176, 0);
            ARGS_HI0();
            ui_draw_frame_border(SW(324), SW(328), SW(332), 29, s5 + 154, 123, s5 + 176, 2);
            ARGS_HI0();
            ui_text_select_font(1);
            ARGS_HI0();
            ui_text_draw(255, 255, 255, ui_string_get(2902), 32, s5 + 154, 0);
        }
        if (MS8(1992 + s1) != 100 && M16(4) != 1200) {

            ARGS_HI0();
            frontend_render_car_preview(s1, 2, 1);
            if (MS8(1984 + s1) == 0) {
                if ((frontend_get_car_unlock(M8(1932 + s1), M8(1934 + s1)) & 0xFF) == 0) {
                    M8(1950 + s1) = 0xFF;
                    M8(1948 + s1) = 1;
                } else {
                    M8(1950 + s1) = 1;
                }
                if (MS8(1950 + s1) == 1 && M32(1952 + s1 * 4) == 0) {
                    M8(1948 + s1) = 0;
                }
            }
            if (M8(1948 + s1) != 0) {
                ARGS_HI0();
                frontend_render_3d_preview(s1, 4, 0.0f, -((f32)(15000 - M32(1952 + s1 * 4)) / FB(0x459C4000)), 1.0f, 0.0f, 0.0f,
                              0.0f); KEEP();
            }

            ARGS_HI0();
            frontend_render_3d_scene(s1, 2, 0);

            ARGS_HI0();
            frontend_render_car_preview(s1, 2, 0);
            ARGS_HI0();
            prim_set_viewport_from_cam(M32(216 + s1 * 4));
            if ((frontend_get_car_unlock(M8(1932 + s1), M8(1934 + s1)) & 0xFF) == 0 && M32(1940 + s1 * 4) == 15000) {
                ARGS_HI0();
                ui_draw_button_box(1, ui_string_get(4011), 425, s5 + 163);
                ARGS_HI0();
                frontend_render_3d_preview(s1, 0, FB(0x43D48000), (f32)(s5 + 157), FB(0x4039999A),
                              FB(0x3C8EFA35) * u32_to_f32(*(u32 *)(m + 224) % 360U), 0.0f, 0.0f); KEEP();
            }
        } else if (pad_get_type(s1) >= 2) {
            ARGS_HI0();
            ui_text_select_font(1);
            ARGS_HI0();
            ui_text_draw(half(SW(324)) + 65, half(SW(328)) + 65, 20, ui_string_get(2904), 260, s5 + 144, 0);
            ARGS_HI0();
            ui_draw_frame_border(0, 0, 0, 255, s5 + 141, 333, s5 + 169, 1);
        }
        if (pad_get_type(s1) < 2) {
            u32 t = ui_string_get(((pad_get_type(s1) == -1) ? 1 : 0) + 4002);
            ARGS_HI0();
            sprintf(SPB(192), D_001E8C48, t, s1 + 1);
            ARGS_HI0();
            ui_draw_button_box(1, (u32)SPB(192), 254, 130);
        }
        if (s1 == 0) {
            ARGS_HI0();
            ui_draw_line(85, 100, 85, 0, 223, 512, 223, 1, 0);
        }
    }

    /* ---------------- per player input ---------------- */
    for (s1 = 0; s1 < (s32)M8(1121); s1++) {
        NOHOIST();
        s5 = s1;
        if (s1 == 0 && M8(1121) == 1 && NPL == 2) {
            s5 = -1;
        }
        if (MS8(1992 + s1) != 100) {
            ARGS_HI0();
            frontend_select_car_slot(s1, -1, -1);
            if (ui_pad_button_hit(0x2000, s5, 0) != 0) {
                if (MS8(1984 + s1) == 0) {
                    M8(1984 + s1) = (u8)-8;
                    M16(1986 + s1 * 2) = 0;
                    e[1969] = M8(1934 + s1);
                    if (M8(1932 + s1) >= 34) {
                        e[1970] = (u8)-(34 - MS8(1932 + s1));
                    } else {
                        e[1970] = (u8)(MS8(1932 + s1) + 2);
                    }
                    ARGS_HI0();
                    ui_load_cari_to_slot(MODEL(e[1970], e[1969]), e[1971]);
                    ARGS_HI0();
                    audio_play_ui_sfx(71, -1);
                }
                M8(1990 + s1) = 0;
            } else if (ui_pad_button_hit(0x8000, s5, 0) != 0) {
                if (MS8(1984 + s1) == 0) {
                    u8 a, b, c;
                    M8(1984 + s1) = 8;
                    M16(1986 + s1 * 2) = (s16)-s3;
                    s0 = e[1971];
                    a = e[1966]; b = e[1967]; c = e[1968];
                    e[1969] = a; e[1970] = b; e[1971] = c;
                    a = e[1963]; b = e[1964]; c = e[1965];
                    e[1966] = a; e[1967] = b; e[1968] = c;
                    a = e[1960]; b = e[1961]; c = e[1962];
                    e[1963] = a; e[1964] = b; e[1965] = c;
                    e[1962] = (u8)s0;
                    e[1960] = M8(1934 + s1);
                    if (M8(1932 + s1) < 2) {
                        e[1961] = (u8)(MS8(1932 + s1) + 34);
                    } else {
                        e[1961] = (u8)(MS8(1932 + s1) - 2);
                    }
                    ARGS_HI0();
                    ui_load_cari_to_slot(MODEL(e[1961], e[1960]), e[1962]);
                    ARGS_HI0();
                    audio_play_ui_sfx(71, -1);
                }
                M8(1990 + s1) = 0;
            } else {
                s4 = 0;
                if (ui_pad_button_hit(4096, s5, 1) != 0) {
                    s4 = -1;
                } else if (ui_pad_button_hit(16384, s5, 1) != 0) {
                    s4 = 1;
                }
                if (s4 != 0) {
                    s4 = M8(1934 + s1) + s4;
                    if (s4 < 0) {
                        s4 = 0;
                    } else if (s4 >= 3) {
                        s4 = 2;
                    }
                    if (s4 != M8(1934 + s1)) {
                        M8(1936 + s1) = 0;
                        M8(1934 + s1) = (u8)s4;
                        for (s0 = 0; s0 < 4; s0++) {
                            u8 *sl = e + 3 * s0;
                            u32 col = M8(1934 + s1);
                            s32 mdl = MODEL(sl[1961], col);
                            sl[1960] = (u8)col;
                            ARGS_HI0();
                            ui_load_cari_to_slot(mdl, sl[1962]);
                        }
                        ARGS_HI0();
                        audio_play_ui_sfx(70, -1);
                        ARGS_HI0();
                        frontend_preview_request_car(s1, e[1964], M8(1934 + s1));
                    }
                }
            }
        }

        /* accept */
        if (ui_pad_button_hit(64, s5, 1) != 0) {
            if (MS8(1984 + s1) == 0) {
                s32 st;
                if ((frontend_get_car_unlock(M8(1932 + s1), M8(1934 + s1)) & 0xFF) != 1) {
                    ARGS_HI0();
                    audio_play_ui_sfx(76, -1);
                    continue;
                }
                if (MS8(1992 + s1) != 100) {
                    ARGS_HI0();
                    audio_play_ui_sfx(72, -1);
                }
                st = MS8(1992 + s1);
                if (st == 0) {
                    u8 *g = m + 8 * s1;
                    g[1122] = (u8)s1;
                    g[1123] = M8(1932 + s1);
                    g[1124] = M8(1934 + s1);
                    g[1125] = (u8)s1;
                } else if (st == -1) {
                    m[1122 + 8 * (s1 + NPL)] = 0xFF;
                    m[1123 + 8 * (s1 + NPL)] = M8(1932 + s1);
                    m[1124 + 8 * (s1 + NPL)] = M8(1934 + s1);
                    m[1125 + 8 * (s1 + NPL)] = (u8)s1;
                } else if (st > 0 && st < 8) {
                    s32 base = M8(2587) ? NPL * 2 : NPL;
                    u8 *g;
                    s0 = (MS8(1992 + s1) - 1) + base;
                    g = m + 8 * s0;
                    g[1122] = 0xFF;
                    g[1123] = M8(1932 + s1);
                    g[1124] = M8(1934 + s1);
                    g[1125] = (u8)s0;
                    if (MS8(1992 + s1) == (s32)M8(2589)) {
                        M8(1992 + s1) = 100;
                    } else {
                        s32 n;
                        M8(1992) = (u8)(MS8(1992) + 1);
                        n = MS8(1992);
                        ARGS_HI0();
                        frontend_select_car_slot(0, D_002288A1[n], D_002288A8[n]);
                    }
                }
                st = MS8(1992 + s1);
                if (st == 0) {
                    if (M8(2587) != 0) {
                        M8(1992 + s1) = 0xFF;
                        ARGS_HI0();
                        frontend_select_car_slot(s1, D_0022889E[s1], D_002288A0[s1]);
                    } else {
                        M8(1992 + s1) = 100;
                    }
                } else if (st == -1) {
                    M8(1992 + s1) = 100;
                }
                if (M8(1120) != 1 && MS8(1992) == 100 && MS8(1993) == 100 && M8(2588) != 0 && M8(2589) != 0) {
                    M8(1992) = 1;
                    M8(1120) = 1;
                    if (NPL == 1) {
                        ARGS_HI0();
                        frontend_select_car_slot(0, D_002288A2[0], D_002288A9[0]);
                    } else {
                        M16(4) = 1200;
                        ARGS_HI0();
                        audio_clear_engine_flag_b();
                    }
                }
                if (MS8(1992) == 100 && MS8(1993) == 100) {
                    M16(4) = 1300;
                }
                continue;
            }
        }

        /* back */
        if (ui_pad_button_hit(16, s5, 1) != 0) {
            s32 st;
            if (MS8(1992 + s1) == 0) {
                ARGS_HI0();
                audio_play_ui_sfx(72, -1);
            } else {
                ARGS_HI0();
                audio_play_ui_sfx(92, -1);
            }
            st = MS8(1992 + s1);
            if (st == 0) {
                M16(4) = 200;
            } else if (st == -1) {
                M8(1992 + s1) = 0;
                ARGS_HI0();
                frontend_select_car_slot(s1, D_0022889A[s1], D_0022889C[s1]);
            } else if (st == 100) {
                if (M8(2587) != 0) {
                    M8(1992 + s1) = 0xFF;
                    ARGS_HI0();
                    frontend_select_car_slot(s1, D_0022889E[s1], D_002288A0[s1]);
                } else {
                    M8(1992 + s1) = 0;
                    ARGS_HI0();
                    frontend_select_car_slot(s1, D_0022889A[s1], D_0022889C[s1]);
                }
            } else if (M8(1120) == 1) {
                if (MS8(1992) >= 2) {
                    s32 base, n;
                    M8(1992) = (u8)(MS8(1992) - 1);
                    base = M8(2587) ? NPL * 2 : NPL;
                    s0 = (MS8(1992 + s1) - 1) + base;
                    m[1125 + 8 * s0] = 100;
                    n = MS8(1992);
                    ARGS_HI0();
                    frontend_select_car_slot(0, D_002288A1[n], D_002288A8[n]);
                } else if (NPL == 2) {
                    if (M8(2587) != 0) {
                        M8(1993) = 0xFF;
                        M8(1992) = 0xFF;
                    } else {
                        M8(1993) = 0;
                        M8(1992) = 0;
                    }
                    M8(1120) = 0;
                    M16(4) = 1200;
                    ARGS_HI0();
                    audio_clear_engine_flag_b();
                } else if (M8(2587) != 0) {
                    M8(1992) = 0xFF;
                    ARGS_HI0();
                    frontend_select_car_slot(0, D_0022889E[0], D_002288A0[0]);
                    M8(1120) = 0;
                } else {
                    M8(1992) = 0;
                    ARGS_HI0();
                    frontend_select_car_slot(0, D_0022889A[0], D_0022889C[0]);
                    M8(1120) = 0;
                }
            }
            continue;
        }

        /* fill the remaining grid slots with random cars */
        if (ui_pad_button_hit(128, s5, 1) != 0) {
            s32 st = MS8(1992 + s1);
            if (st > 0 && st < 8) {
                for (s0 = st; !((s32)M8(2589) < s0); s0++) {
                    s4 = s0 + (M8(2587) ? NPL * 2 : NPL) - 1;
                    m[1122 + 8 * s4] = 0xFF;
                    m[1125 + 8 * s4] = 100;
                }
                M8(1992 + s1) = 100;
                M16(4) = 1300;
            }
            continue;
        }

        /* fill the remaining grid slots with this car */
        if (ui_pad_button_hit(32, s5, 1) != 0) {
            s32 st;
            if (D_0022871B == 6 || D_0022871B == 14) {
                continue;
            }
            st = MS8(1992 + s1);
            if (!(st > 0 && st < 8)) {
                continue;
            }
            if ((frontend_get_car_unlock(M8(1932 + s1), M8(1934 + s1)) & 0xFF) != 1) {
                ARGS_HI0();
                audio_play_ui_sfx(76, -1);
                continue;
            }
            for (s0 = MS8(1992 + s1); !((s32)M8(2589) < s0); s0++) {
                u8 *g;
                s4 = s0 + (M8(2587) ? NPL * 2 : NPL) - 1;
                g = m + 8 * s4;
                g[1122] = 0xFF;
                g[1123] = M8(1932 + s1);
                g[1124] = M8(1934 + s1);
                g[1125] = (u8)s0;
            }
            M8(1992 + s1) = 100;
            M16(4) = 1300;
            continue;
        }

        /* jump to the next / previous car class */
        if (ui_pad_button_hit(8, s5, 1) != 0) {
            u32 car;
            if (MS8(1984 + s1) != 0 || MS8(1992 + s1) == 100) {
                continue;
            }
            car = M8(1932 + s1);
            if (car < 11) {
                s0 = 11;
            } else if (car < 14) {
                s0 = 14;
            } else if (car < 18) {
                s0 = 18;
            } else if (car < 22) {
                s0 = 22;
            } else if (car < 36) {
                s0 = 0;
            }
            ARGS_HI0();
            frontend_select_car_slot(s1, s0, M8(1934 + s1));
            ARGS_HI0();
            audio_play_ui_sfx(80, -1);
            continue;
        }
        if (ui_pad_button_hit(4, s5, 1) != 0) {
            u32 car;
            if (MS8(1984 + s1) != 0 || MS8(1992 + s1) == 100) {
                continue;
            }
            car = M8(1932 + s1);
            if (car < 11) {
                s0 = 22;
            } else if (car < 14) {
                s0 = 0;
            } else if (car < 18) {
                s0 = 11;
            } else if (car < 22) {
                s0 = 14;
            } else if (car < 36) {
                s0 = 18;
            }
            ARGS_HI0();
            frontend_select_car_slot(s1, s0, M8(1934 + s1));
            ARGS_HI0();
            audio_play_ui_sfx(79, -1);
        }
    }

    ARGS_HI0();
    ui_pad_update_repeat();
    *(u32 *)(m + 224) = *(u32 *)(m + 224) + 1;
    for (s1 = 0; s1 < (s32)M8(1121); s1++) {
        s32 v = MS8(1984 + s1);
        if (v > 0) {
            M8(1984 + s1) = (u8)(s32)(0.5f * (f32)GPW(3012));
        } else if (v < 0) {
            M8(1984 + s1) = (u8)(s32)(0.5f * (f32)(-GPW(3012)));
        }
    }
    if (m[7] != 0) {
        ARGS_HI0();
        gs_ot_init_frame_tags();
        if (M16(4) != 1200) {
            ARGS_HI0();
            audio_clear_engine_flag_b();
            ARGS_HI0();
            frontend_music_fade_control(1);
            ARGS_HI0();
            frontend_showroom_setup_views(M8(1121), 1, 1, 0.0f, 0.0f);
        }
    }
}
