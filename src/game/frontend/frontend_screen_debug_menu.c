/* @orig func_0019B7D0 0x0019B7D0 */
#include "ps2types.h"

/* Menu state block at the pointer stored in $gp+0x120c (the "puVar1" base). */
struct MenuState {
    s16 timer;              /* 0x000 */
    u8  pad02[4];
    u8  active;             /* 0x006 */
    u8  pad07;
    u8  selected;           /* 0x008 */
    u8  pad09[7];
    s32 result;             /* 0x010 */
    u8  pad14[0xfe0 - 0x14];
    struct {
        u32 pad0;
        u32 pad4;
        u32 text;           /* 0xfe8 + i*0x20 */
        u8  rest[0x14];
    } items[4];             /* 0xfe0 */
};

/* Accessed via fixed offsets that don't fit above neatly. */
#define MENU_STATE_CHOICE(m) (*(s8 *)((u8 *)(m) + 0xafc))

#define g_menu ((struct MenuState *)GP32(0x120C))
extern u8  D_00228723;
extern u32 D_001F2B0C;
extern s32 D_001F29F0;                /* gp+0x1300 */
extern s16 D_001F29F4;                /* gp+0x1304 */
extern u32 D_001F2C1C;                /* gp+0x141c */

extern void sprintf(void *dst, u32 a, u32 b, u32 c);
extern void ui_pad_poll(void);
extern void ui_pad_update_repeat(void);
extern void ui_draw_menu_item(s32 sel_x, s32 sel_y, s32 sel_z, void *items, s32 index);
extern s8   ui_menu_navigate(void *items, s32 count);
extern void ui_menu_init_items(void *items, s32 count);
extern void ui_select_bimg(s32 a);
extern void ui_draw_wave_background(s32 a);
extern void ui_draw_help_banner(s32 arg0, const char *arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
extern void ui_highlight_pulse(s32 *a, s32 *b, s32 *c, s32 d);
extern void frontend_showroom_poll_slots(s32 a);
extern void audio_set_pause(s32 mode);
extern void mpeg_sys_init(void);
extern void mpeg_play_file(void *a, u32 b, void *c, s32 d);
extern void mpeg_sys_shutdown(void);

/* Draws/updates a menu screen: picks the entry count (3 or 2), handles the
   confirm/cancel state and renders each entry, or on cancel builds a string
   and resets the menu state. */
void frontend_screen_debug_menu(void)
{
    struct MenuState *m = g_menu;
    s32 count = 3 - (D_00228723 == 0);
    s32 sp_a, sp_b, sp_c;
    s32 flag;
    u8 buf[64];
    s32 i;
    s8 r;
    s32 doCancel = 0;

    if (m->active != 0) {
        ui_select_bimg(0x11);
        frontend_showroom_poll_slots(1);
        if (MENU_STATE_CHOICE(m) == -1) {
            m->selected = 2;
            doCancel = 2;
        } else if (MENU_STATE_CHOICE(m) == -2) {
            sprintf(buf, 0x1E8C70, 0x1E8C80, 0x1E8C88);
            doCancel = 1;
        } else {
            ui_menu_init_items(&m->items, count);
        }
    }

    if (doCancel == 0) {
        ui_pad_poll();
        r = ui_menu_navigate(&m->items, count);
        if (r != -1) {
            ui_draw_wave_background(0x800);
            if (MENU_STATE_CHOICE(m) == 0) {
                ui_draw_help_banner(0, (const char *)m->items[m->selected].text, 0x21, 400, 0x24, 0x1DA);
            } else {
                ui_draw_help_banner(0, (const char *)D_001F2B0C, 0x21, 400, 0x24, 0x1DA);
            }
            for (i = 0; i < count; i++) {
                ui_highlight_pulse(&sp_a, &sp_b, &sp_c, i == m->selected);
                ui_draw_menu_item(sp_a, sp_b, sp_c, &m->items, i); /* original also sets $t1=count (unused by callee) */
            }
            ui_pad_update_repeat();
            return;
        }
        flag = 0;
    }

    if (doCancel != 1) {
        if (m->selected == 1) {
            sprintf(buf, 0x1E8CA0, 0x1E8C80, 0x1E8CB0);
        } else if (m->selected == 2) {
            sprintf(buf, 0x1E8CC0, 0x1E8C80, 0x1E8CB0);
        } else {
            sprintf(buf, 0x1E8C70, 0x1E8C80, 0x1E8C88);
        }
    }

    audio_set_pause(0);
    mpeg_sys_init();
    mpeg_play_file(buf, 0x1A7650, &flag, 2);
    mpeg_sys_shutdown();
    if (MENU_STATE_CHOICE(m) < -1) {
        m->timer = 100;
    }
    MENU_STATE_CHOICE(m) = 0;
    m->result = -1;
    ui_select_bimg(0x11);
    D_001F29F0 = 0;
    D_001F29F4 = 1;
    ui_pad_update_repeat();
}
