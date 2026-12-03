/* @orig func_0018A360 0x0018A360 */
#include "ps2types.h"

/* Forward declaration / target definition first */
void frontend_screen_options(void);

/* Unknown callees */
extern void sprintf(void *dst, ...);
extern void ui_pad_poll(void);
extern s32 ui_pad_button_hit(u32 mask, s32 pad_idx, s32 mode);
extern void ui_pad_update_repeat(void);
extern void ui_draw_menu_item(s32 x, s32 y, s32 z, void *entry, s32 idx);
extern void ui_draw_menu_widget(s32 x, s32 y, s32 z, void *entry, void *text);
extern void ui_draw_info_box(s32 x, s32 y, u32 res);
extern s32 ui_menu_navigate(void *entries, s32 count);
extern void ui_menu_init_items(void *entries, s32 count);
extern void ui_select_bimg(u32 id);
extern void ui_draw_wave_background(u32 mask);
extern void ui_draw_help_banner(s32 a0, u32 a1, s32 a2, s32 a3, s32 t0, s32 t1);
extern void ui_highlight_pulse(s32 *out_x, s32 *out_y, s32 *out_z, s32 is_selected);
extern const char *ui_string_get(u32 string_id);

/* Globals */
extern u8 D_0022871A;
extern u8 *D_001F28FC;
extern char D_001E89C4[];
extern u8 D_001EC9E0[];
extern u8 D_001EC9F0[];

struct MenuEntry {
    u32 unk00;
    u32 unk04;
    u32 unk08;
    void *sub_data;
    u32 unk10;
    u32 unk14;
    u32 unk18;
    u32 unk1C;
};

struct SubData {
    u32 unk00;
    s16 scale_x;
    s16 scale_y;
};

/*
 * Menu display and navigation update function.
 * Handles menu item layout, label generation, directional pad input handling,
 * and value wrapping/cycling for configuration options.
 */
void frontend_screen_options(void) {
    u8 *ctx;
    u32 mode;
    s32 pad_index;
    u8 selected_index;
    struct MenuEntry *entries;
    s32 count;
    s32 scale;
    struct SubData *sub;
    char *val_array;
    s32 offset;
    s32 i;
    s32 x, y, z;
    char text_buf[20];
    s32 dir;
    const char *str;
    u8 *limits;
    s32 cur_val;

    mode = D_0022871A;
    if (mode == 1) {
        pad_index = 0;
    } else {
        pad_index = -1;
    }

    ctx = D_001F28FC;
    selected_index = ctx[8];

    if (mode == 1) {
        entries = (struct MenuEntry *)(ctx + 0xD20);
        count = 3;
    } else {
        entries = (struct MenuEntry *)(ctx + 0xD80);
        count = 4;
    }

    if (ctx[6] != 0) {
        ui_select_bimg(0xB);   /* a0=0x800 in the branch delay slot is overwritten by the jal delay slot */
        ui_menu_init_items(entries, count);
    }
    ui_draw_wave_background(0x800);

    ui_draw_help_banner(0, entries[selected_index].unk08, 0x21, 0x190, 0x24, 0x1DA);

    scale = *(s16 *)(ctx + 0xD0);
    if (scale >= 0x1F) {
        sub = (struct SubData *)entries[selected_index].sub_data;
        if (sub != NULL) {
            s32 calc_x = scale * (s32)sub->scale_x;
            s32 calc_y = scale * (s32)sub->scale_y;
            if (calc_x < 0) {
                calc_x += 0x3FF;
            }
            if (calc_y < 0) {
                calc_y += 0x3FF;
            }
            ui_draw_info_box(calc_x >> 10, calc_y >> 10, sub->unk00);
        }
    }

    if (mode == 1) {
        val_array = (char *)0x00228891;
    } else {
        val_array = (char *)0x00228895;
    }

    offset = (mode - 1) * 2;

    for (i = 0; i < count; i++) {
        ui_highlight_pulse(&x, &y, &z, (i == selected_index));
        ui_draw_menu_item(x, y, z, entries, i);

        if (i <= (s16)D_001EC9E0[offset]) {
            sprintf(text_buf, D_001E89C4, val_array[i]);
        } else if (i == (s16)D_001EC9E0[offset + 1]) {
            if (val_array[i] == 0) {
                str = ui_string_get(0xFA6);
            } else {
                str = ui_string_get(0xFA5);
            }
            sprintf(text_buf, str);
        }

        ui_draw_menu_widget(x, y, z, &entries[i], text_buf);
    }

    ui_pad_poll();

    if ((s8)ui_menu_navigate(entries, count) == 0) {
        if (ui_pad_button_hit(0x8000, pad_index, 1) != 0) {
            dir = -1;
        } else if (ui_pad_button_hit(0x2000, pad_index, 1) != 0) {
            dir = 1;
        } else {
            dir = 0;
        }

        if (dir != 0) {
            char *cur_val_ptr = &val_array[selected_index];
            limits = &D_001EC9F0[(mode - 1) * 10 + selected_index * 2];
            cur_val = (s16)*cur_val_ptr + (s16)dir;

            if ((s16)cur_val < (s16)limits[0]) {
                cur_val = (limits[1] + 1) - ((s32)limits[0] - (s16)cur_val);
            } else if ((s16)cur_val >= (s16)(limits[1] + 1)) {
                cur_val = limits[0] + ((s16)cur_val - (limits[1] + 1));
            }

            *cur_val_ptr = (char)cur_val;
            ctx[0xC] = 1;
        }
    }

    ui_pad_update_repeat();
}
