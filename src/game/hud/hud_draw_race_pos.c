/* @orig func_001D1DB0 0x001D1DB0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 hud_get_player_mode(u8 *obj);   /* naked leaf: returns (s8)obj[0xc46] */
extern void hud_format_digit(void *out, s32 val);
extern void hud_format_digit_copy(void *obj, s32 digit);
extern void hud_format_slash_digit(void *out, s32 val);
extern void hud_draw_shadowed_text(f32 x, f32 y, f32 z, void *dst, s32 type, s32 flag);

/*
 * Global tables / data structures (relative to gp)
 */
extern u32 D_FFFFC450[];      /* $gp-0x3bb0 (0x001EDB40): flag words indexed by obj[0xc47] */
extern u8 D_FFFFC4E4[];       /* $gp-0x3b1c (0x001EDBD4): per-player 0x100-byte layout tables (f32 x,y,scale) */
extern u8 D_001E95FC;         /* 0x001E95FC: address 0x1f0000 - 0x6a04 */

/*
 * func_001D1DB0:
 * Checks flags and state in the object, formats text or handles UI HUD elements
 * using func_001D1950/func_001D19A0/func_001D19F0, and places 3D elements/strings
 * via func_001D67A0 using position offsets from global tables indexed by obj->unk_c46.
 */
void hud_draw_race_pos(u8 *obj)
{
    u8 str_a8[4];
    u8 str_ac[4];
    u8 buf_20[136];
    s32 flag;
    s32 idx;
    f32 *pos;

    if ((D_FFFFC450[obj[0xc47]] & 4) == 0) {
        return;
    }

    if (*(s32 *)(obj + 0xc74) == 1) {
        return;
    }

    if ((hud_get_player_mode(obj) & 0xff) >= 3) {
        return;
    }

    hud_format_digit(str_a8, *(s32 *)(obj + 0xc6c));
    hud_format_slash_digit(str_ac, *(s32 *)(obj + 0xc74));

    if (*(s32 *)(obj + 0xc6c) == 1) {
        flag = 2;
    } else if (*(s32 *)(obj + 0xc6c) == *(s32 *)(obj + 0xc74)) {
        flag = 4;
    } else {
        flag = 0;
    }

    idx = (s32)obj[0xc46] << 8;

    /* Pos at gp - 0x3b1c (-3b1c, -3b18, -3b14) */
    pos = (f32 *)(D_FFFFC4E4 + idx);
    hud_draw_shadowed_text( pos[0], pos[1], pos[2], str_a8, 4, flag);

    /* Pos at gp - 0x3b10 (-3b10, -3b0c, -3b08) */
    pos = (f32 *)(D_FFFFC4E4 + 0xc + idx);
    hud_draw_shadowed_text( pos[0], pos[1], pos[2], str_ac, 5, 0);

    if (*(s32 *)(obj + 0xc70) != 0) {
        hud_format_digit_copy(buf_20, *(s32 *)(obj + 0xc70));

        /* Pos at gp - 0x3ac4, -3ac0, -3abc */
        pos = (f32 *)(D_FFFFC4E4 + 0x58 + idx);
        hud_draw_shadowed_text( pos[0], pos[1], pos[2], &D_001E95FC, 7, 0);

        if (*(s32 *)(obj + 0xc70) == 1) {
            flag = 2;
        } else if (*(s32 *)(obj + 0xc70) == *(s32 *)(obj + 0xc74)) {
            flag = 4;
        } else {
            flag = 0;
        }

        /* Pos at gp - 0x3ad0, -3acc, -3ac8 */
        pos = (f32 *)(D_FFFFC4E4 + 0x4c + idx);
        hud_draw_shadowed_text( pos[0], pos[1], pos[2], buf_20, 7, flag);
    }
}
