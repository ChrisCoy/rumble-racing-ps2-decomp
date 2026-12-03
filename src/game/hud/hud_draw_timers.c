/* @orig func_001D1F90 0x001D1F90 */
#include "ps2types.h"

/*
 * func_001D1F90
 * Updates animation/visual state based on flags and timers.
 */

/* Forward declarations */
void hud_draw_timers(f32 arg0, void *arg1);

extern s32 hud_is_player_mode_alt(void *obj); /* func_001D0210 */
extern u8 hud_get_player_mode(void *obj);  /* naked asm callee, reads a0 */
extern s32 hud_noop_zero(void); /* func_001D0240 */
extern void hud_format_time(void *out, u32 id); /* func_001D1AA0 */
extern char *hud_get_timer_label(s32 mode); /* func_001D0180 */
extern void hud_draw_shadowed_text(f32 x, f32 y, f32 scale, u32 unused, u8 mode, u32 color_idx); /* func_001D67A0 */

typedef struct TargetStruct {
    u8 pad0[0xc46];
    u8 idx;           /* 0xc46 */
    u8 flag_c47;      /* 0xc47 */
    u32 id_c48;       /* 0xc48 */
    u32 id_c4c;       /* 0xc4c */
    u32 id_c50;       /* 0xc50 */
    u8 flag_c54;      /* 0xc54 */
    u8 flag_c55;      /* 0xc55 */
    u8 flag_c56;      /* 0xc56 */
    u8 pad_c57[5];
    f32 timer_c5c;    /* 0xc5c */
    f32 timer_c60;    /* 0xc60 */
} TargetStruct;

void hud_draw_timers(f32 delta_time, void *obj_ptr) {
    TargetStruct *obj = (TargetStruct *)obj_ptr;
    u8 stack_arr1[16];
    u8 stack_arr2[16];
    char *str;
    s32 cond1;
    s32 cond2;
    u8 mode;
    u32 off256;
    u32 color;

    cond2 = 1;

    mode = hud_get_player_mode(obj_ptr);
    {
        const u32 *flags_tbl = (const u32 *)(ps2_gp - 0x3BB0);
        if (mode < 3) {
            if ((flags_tbl[obj->flag_c47] & 8) == 0) {
                return;
            }
        } else {
            if ((flags_tbl[obj->flag_c47] & 0x800) == 0) {
                return;
            }
        }
    }

    off256 = (u32)obj->idx << 8;
    if (hud_is_player_mode_alt(obj_ptr) != 0) {
        f32 x = *(const f32 *)(ps2_gp - 0x3B58 + off256);
        f32 y = *(const f32 *)(ps2_gp - 0x3B54 + off256);
        f32 sc = *(const f32 *)(ps2_gp - 0x3B50 + off256);
        hud_format_time(stack_arr1, obj->id_c48);
        str = hud_get_timer_label(2);
        hud_draw_shadowed_text(x, y, sc, (u32)(uintptr_t)str, 2, 0);
    } else if (hud_noop_zero() != 0) {
        f32 x = *(const f32 *)(ps2_gp - 0x3B58 + off256);
        f32 y = *(const f32 *)(ps2_gp - 0x3B54 + off256);
        f32 sc = *(const f32 *)(ps2_gp - 0x3B50 + off256);
        hud_format_time(stack_arr1, obj->id_c4c);
        str = hud_get_timer_label(1);
        hud_draw_shadowed_text(x, y, sc, (u32)(uintptr_t)str, 2, 0);
    } else {
        f32 x = *(const f32 *)(ps2_gp - 0x3B58 + off256);
        f32 y = *(const f32 *)(ps2_gp - 0x3B54 + off256);
        f32 sc = *(const f32 *)(ps2_gp - 0x3B50 + off256);
        hud_format_time(stack_arr1, obj->id_c48);
        str = hud_get_timer_label(0);
        hud_draw_shadowed_text(x, y, sc, (u32)(uintptr_t)str, 2, 0);
    }

    /* time text: blinks (color 3) when c55 is set, steady color 1 when c56 is set */
    cond1 = 1;
    color = 0;
    if (obj->flag_c55 != 0) {
        f32 t = obj->timer_c60 + delta_time;
        f32 scaled;
        obj->timer_c60 = t;
        scaled = t * 2.0f;
        color = 3;
        cond1 = (scaled - (f32)(s32)scaled) < 0.5f;
    } else if (obj->flag_c56 != 0) {
        obj->timer_c60 += delta_time;
        color = 1;
    }

    if (cond1 != 0) {
        f32 x = *(const f32 *)(ps2_gp - 0x3B4C + off256);
        f32 y = *(const f32 *)(ps2_gp - 0x3B48 + off256);
        f32 sc = *(const f32 *)(ps2_gp - 0x3B44 + off256);
        hud_draw_shadowed_text(x, y, sc, (u32)(uintptr_t)stack_arr1, 2, color);
    }

    if (hud_get_player_mode(obj_ptr) >= 3) {
        return;
    }

    {
        f32 x = *(const f32 *)(ps2_gp - 0x3B40 + off256);
        f32 y = *(const f32 *)(ps2_gp - 0x3B3C + off256);
        f32 sc = *(const f32 *)(ps2_gp - 0x3B38 + off256);
        str = hud_get_timer_label(3);
        hud_draw_shadowed_text(x, y, sc, (u32)(uintptr_t)str, 2, 0);
    }

    color = 0;
    if (obj->flag_c54 != 0) {
        f32 t = obj->timer_c5c + delta_time;
        f32 scaled;
        obj->timer_c5c = t;
        scaled = t * 2.0f;
        color = 1;
        cond2 = (scaled - (f32)(s32)scaled) < 0.5f;
    }

    hud_format_time(stack_arr2, obj->id_c50);
    if (cond2 != 0) {
        f32 x = *(const f32 *)(ps2_gp - 0x3B34 + off256);
        f32 y = *(const f32 *)(ps2_gp - 0x3B30 + off256);
        f32 sc = *(const f32 *)(ps2_gp - 0x3B2C + off256);
        hud_draw_shadowed_text(x, y, sc, (u32)(uintptr_t)stack_arr2, 2, color);
    }
}
