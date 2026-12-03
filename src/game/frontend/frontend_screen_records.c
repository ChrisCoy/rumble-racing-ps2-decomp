/* @orig func_0018FA40 0x0018FA40 */
#include "ps2types.h"

/* Globals (address-named, resolved at link time). */
extern u8 D_0022A048;   /* current player/profile index */
extern u8 D_0022A049;   /* list mode: 0 = short entries, 1 = long entries */
extern u8 D_0022A050[]; /* mode 0 entry table, 100 bytes per profile, 20 per entry */
extern u8 D_0022A560[]; /* mode 1 entry table, 0x8c bytes per profile, 28 per entry */

extern u8 D_001E8C20[]; /* placeholder string (0x1F0000 - 0x73E0) */
#define gp_1320      ((s32 *)(ps2_gp + 0x1320))
#define g_menu       ((struct MenuState *)GP32(0x120C))
#define g_scrollStep ((s16)GP16(0xBC4))
#define g_textTarget (GP32(0x13BC))

struct MenuState {
    u8 pad0[2];
    s16 field2;
    s16 field4;
    u8 flag6;
    u8 pad7[0xBD];
    s16 fieldC4;
    u8 padC6[0x8A2];
    s16 scroll;
};

extern void ui_select_bimg(s32 a);
extern void ui_draw_wave_background(s32 a);
extern void ui_draw_help_banner(s32 a, u32 b, s32 c, s32 d, s32 e, s32 f);
extern void ui_text_select_font(s32 a);
extern void ui_text_set_shadow(f32 a, f32 b);
extern u8 *ui_string_get(s32 id);
extern void ui_text_draw(s32 r, s32 g, s32 b, u8 *str, s32 x, s32 y, s32 flag);
extern void ui_text_draw_int(s32 r, s32 g, s32 b, s32 n, s32 x, s32 y, s32 flag);
extern void ui_text_draw_time(s32 r, s32 g, s32 b, s32 x, s32 y, s32 val);
extern u8 *ui_string_resolve(u8 *str);
extern void ui_pad_poll(void);
extern s32 ui_pad_button_hit(s32 a, s32 b, s32 c);
extern void ui_pad_update_repeat(void);

/* Draws the 5-row list screen (two layouts selected by D_0022A049),
   handles popup confirm and scroll-step update. */
void frontend_screen_records(void)
{
    struct MenuState *m = g_menu;
    s32 i, y1, y2, y3, y4, lim;
    s32 off;
    s32 yoff;

    if (m->flag6 != 0) {
        ui_select_bimg(8);
        m->fieldC4 = -1;
        m->scroll = 6;
    }
    ui_draw_wave_background(0x800);
    ui_draw_help_banner(0, g_textTarget, 0x21, 400, 0x24, 0x1da);
    ui_text_select_font(3);
    ui_text_set_shadow(3.0f, 0.75f);
    ui_text_draw(0xe6, 0xe6, 0xe6, ui_string_get(D_0022A048 + 0x13d8), 0xff, 0x34, 1);
    ui_text_select_font(1);
    ui_text_set_shadow(2.0f, 0.75f);

    yoff = D_0022A049 ? 0x2f : 0x27;
    ui_text_draw(0xe0, 0xe0, 10, ui_string_get(0xa37), 0x57, 0x98 - yoff, 0);
    yoff = D_0022A049 ? 0x2f : 0x27;
    ui_text_draw(0xe0, 0xe0, 10, ui_string_get(0xa39), 0xea, 0x98 - yoff, 0);
    yoff = D_0022A049 ? 0x2f : 0x27;
    ui_text_draw(0xe0, 0xe0, 10, ui_string_get(0xa30), 0x169, 0x98 - yoff, 0);
    ui_text_set_shadow(1.0f, 1.0f);

    if (D_0022A049 == 0) {
        lim = m->scroll + 0x9e;
        y1 = 0xa1; y2 = 0x95; y3 = 0x98; y4 = 0x96;
        off = 0;
        for (i = 0; i < 5; i++) {
            if (y1 >= lim) break;
            ui_text_select_font(0);
            ui_text_draw_int(0xe6, 0xe6, 0xe6, i + 1, 0x38, y2, 2);
            u8 *e = D_0022A050 + D_0022A048 * 100 + off;
            if (*(s32 *)e == 0) {
                ui_text_select_font(0);
                ui_text_draw(0xe6, 0xe6, 0xe6, D_001E8C20, 0x5a, y4, 0);
                ui_text_draw(0xe6, 0xe6, 0xe6, D_001E8C20, 0xed, y4, 0);
                ui_text_draw(0xe6, 0xe6, 0xe6, D_001E8C20, 0x16c, y4, 0);
            } else {
                ui_text_select_font(4);
                ui_text_draw(0xe6, 0xe6, 0xe6, e + 4, 0x58, y2, 0);
                ui_text_select_font(0);
                ui_text_draw_time(0xe6, 0xe6, 0xe6, 0xeb, y3, *(s32 *)e);
                ui_text_draw(0xe6, 0xe6, 0xe6, (u8 *)gp_1320[(s8)e[-4]], 0x16a, y3, 0);
            }
            y1 += 0x2a; y2 += 0x2a; y3 += 0x2a; y4 += 0x2a;
            off += 0x14;
        }
    } else if (D_0022A049 == 1) {
        lim = m->scroll + 0x9c;
        y1 = 0x9f; y2 = 0x93; y3 = 0x8a; y4 = 0x9c;
        s32 y5 = 0x96, y6 = 0x94;
        off = 0;
        for (i = 0; i < 5; i++) {
            if (y1 >= lim) break;
            ui_text_select_font(0);
            ui_text_draw_int(0xe6, 0xe6, 0xe6, i + 1, 0x38, y2, 2);
            u8 *e = D_0022A560 + D_0022A048 * 0x8c + off;
            if (*(s32 *)(e + 4) == 0) {
                ui_text_select_font(0);
                ui_text_select_font(0);
                ui_text_draw(0xe6, 0xe6, 0xe6, D_001E8C20, 0x5a, y6, 0);
                ui_text_draw(0xe6, 0xe6, 0xe6, D_001E8C20, 0xed, y6, 0);
                ui_text_draw(0xe6, 0xe6, 0xe6, D_001E8C20, 0x16c, y6, 0);
            } else {
                ui_text_select_font(4);
                ui_text_draw(0xe6, 0xe6, 0xe6, ui_string_resolve(e + 8), 0x58, y3, 0);
                ui_text_draw(0xe6, 0xe6, 0xe6, ui_string_resolve(e + 0x11), 0x58, y4, 0);
                ui_text_select_font(0);
                ui_text_draw_time(0xe6, 0xe6, 0xe6, 0xeb, y5, *(s32 *)(e + 4));
                ui_text_draw(0xe6, 0xe6, 0xe6, (u8 *)gp_1320[(s8)e[0]], 0x16a, y5, 0);
            }
            y1 += 0x2f; y2 += 0x2f; y3 += 0x2f; y4 += 0x2f; y5 += 0x2f; y6 += 0x2f;
            off += 0x1c;
        }
    }

    ui_text_set_shadow(0.0f, 0.0f);
    ui_pad_poll();
    if (ui_pad_button_hit(0x10, -1, 1) != 0) {
        if (m->field2 == 0x514) {
            m->field4 = 0x514;
        } else {
            m->field4 = 0x384;
        }
    }
    ui_pad_update_repeat();
    if (m->scroll < 0x168) {
        m->scroll = m->scroll + g_scrollStep;
        if (m->scroll > 0x168) {
            m->scroll = 0x168;
        }
    }
}
