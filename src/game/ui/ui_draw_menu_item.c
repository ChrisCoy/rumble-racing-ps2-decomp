/* @orig func_0019BA90 0x0019BA90 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void ui_draw_focus_particles(f32 x, f32 y);
extern void ui_text_draw(s32 a0, s32 a1, s32 a2, s32 a3, s32 t0, s32 t1, s32 t2);
extern void ui_text_select_font(s32 a0);
extern void ui_text_set_shadow(f32 f12, f32 f13);
extern void ui_text_set_outline(f32 f12);
extern void audio_play_ui_sfx(s32 a0, s32 a1);

/*
 * Globals
 */
#define D_0019BA90_gp120c (*(u8 **)(ps2_gp + 0x120C))
#define D_0019BA90_gp0bc4 (*(s16 *)(ps2_gp + 0xBC4))

/*
 * R5900 struct representing elements passed in a3
 */
struct Item {
    u32 unk0;
    s16 x;
    s16 y;
    u8 pad8[0x18 - 8];
    u8 active;
    u8 pad19;
    s16 counter;
    u8 pad1c;
    u8 state;
    u8 pad1e[2];
};

struct GpData {
    u8 pad0[10];
    s16 offset_x;
    u8 padC[0x1c - 12];
    s32 anim_val;
};

/*
 * func_0019BA90
 *
 * Renders or updates a HUD/menu item or gauge based on position/selection state.
 */
void ui_draw_menu_item(s32 sel_x, s32 sel_y, s32 sel_z, struct Item *items, s32 index) {
    struct GpData *gpData;
    struct Item *item;
    s32 is_valid;
    s32 item_y;
    s32 diff_x;

    gpData = (struct GpData *)*(u32 *)((u8 *)&D_0019BA90_gp120c);

    if (sel_x == -1) {
        if (sel_y == -1 && sel_z == -1) {
            is_valid = 0;
        } else {
            is_valid = 1;
        }
    } else {
        is_valid = 1;
    }

    item = &items[index];
    item_y = item->y + 3;
    diff_x = item->x - gpData->offset_x;

    if (sel_x == 0x15 && sel_y == 0x15 && sel_z == 0) {
        item->state = 0;
    } else {
        item->state = 1;
    }

    ui_text_select_font(1);

    if ((sel_x == 0x15 && sel_y == 0x15 && sel_z == 0) || !is_valid) {
        s32 mod_val;
        s32 span_offset;
        f32 scale;
        s32 color;

        mod_val = (s32)((f32)gpData->anim_val * 1.5f) % 42000 - 40000;

        if (is_valid) {
            ui_text_set_shadow(2.0f, 0.95f);
        } else {
            ui_text_set_shadow(2.0f, 0.45f);
        }

        span_offset = index * 200;
        if (is_valid && mod_val >= span_offset - 200 && mod_val < span_offset + 400) {
            s32 delta = mod_val - span_offset - 300;
            if (delta < 0) {
                delta = -delta;
            }
            ui_text_set_outline(((f32)delta / 300.0f) * 1.5f + 1.0f);
        } else {
            if (is_valid) {
                scale = 1.0f;
            } else {
                scale = 0.8f;
            }
            ui_text_set_outline(scale);
        }

        if (is_valid) {
            color = 0xe6;
        } else {
            color = 0x5f;
        }

        ui_text_draw(color, color, color, item->unk0, diff_x, item_y, 0);
        ui_text_set_outline(0.0f);
        ui_text_set_shadow(0.0f, 0.0f);

        if (item->active == 1 && item->counter > 0) {
            item->counter -= *(s16 *)((u8 *)&D_0019BA90_gp0bc4) * 65;
            if (item->counter < 0) {
                item->counter = 0;
            }
        }
    } else {
        ui_draw_focus_particles((f32)(diff_x - 3), (f32)(item->y + 13));
        ui_text_draw(0, 0, 0, item->unk0, diff_x + 3, item_y + 2, 0);
        ui_text_draw((sel_x / 3 + 0x15) * 8, (sel_y / 3 + 0x15) * 8, 0x18, item->unk0, diff_x + 1, item_y, 0);

        if (item->active == 1 && item->counter < 10000) {
            if (item->counter == 0) {
                audio_play_ui_sfx(0x51, -1);
            }
            item->counter += *(s16 *)((u8 *)&D_0019BA90_gp0bc4) * 65;
            if (item->counter > 10000) {
                item->counter = 10000;
            }
        }
    }
}
