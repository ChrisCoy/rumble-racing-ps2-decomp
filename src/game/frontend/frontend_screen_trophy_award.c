/* @orig func_0019AE10 0x0019AE10 */
#include "ps2types.h"

extern void ui_select_bimg(s32); /* func_001A0090 */
extern void *heap_alloc(s32, s32, s32); /* func_00120E60 */
extern void frontend_showroom_poll_slots(s32); /* func_001A64B0 */
extern void frontend_showroom_setup_views(f32, f32, s32, s32, s32); /* func_001C5E30 */
extern char *ui_string_get(s32); /* func_001A75A0 */
extern void strcpy(char *, char *); /* func_0011AF44 */
extern void ui_name_set_default(s32); /* func_001A4E60 */
extern void frontend_preview_request_car(s32, u8, u8); /* func_001A6960 */
extern void heap_free(void *); /* func_00121230 */
extern void ui_draw_wave_background(s32); /* func_001A0180 */
extern void ui_draw_help_banner(s32, u32, s32, s32, s32, s32); /* func_001A27A0 */
extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A1CF0 */
extern void ui_draw_frame_border(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A2C50 */
extern void ui_text_select_font(s32); /* func_001A4C50 */
extern void ui_text_draw(s32, s32, s32, char *, s32, s32, s32); /* func_001A32F0 */
extern void ui_text_set_shadow(f32, f32); /* func_001A4D30 */
extern void frontend_showroom_update(s32); /* func_001C67F0 */
extern void frontend_render_3d_scene(s32, s32, s32); /* func_001C76E0 */
extern void ui_text_set_outline(f32); /* func_001A4DD0 */
extern s32 ui_load_cimg_to_slot(s32 slot, s32 index); /* func_001A5A10 */
extern void ui_draw_sprite_quad(f32, f32, f32, f32, f32, s32); /* func_001A0F20 */
extern void strcat(char *, char *); /* func_0011ACD4 */
extern void ui_draw_button_box(s32, char *, s32, s32); /* func_001A3C90 */
extern void frontend_draw_3d_icon(s32, s32, f32, f32); /* func_001C71D0 */
extern void frontend_render_car_preview(s32, s32, s32); /* func_001C74D0 */
extern void prim_set_viewport_from_cam(void *); /* func_001703C0 */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern s32 ui_pad_button_hit(s32, s32, s32); /* func_00189090 */
extern u16 frontend_advance_state(void); /* func_00185960 */
extern void ui_pad_update_repeat(void); /* func_00189190 */
extern void gs_ot_init_frame_tags(void); /* func_0012C3F0 */

extern u8 D_0022871A;
extern u8 D_002288B2;
extern u8 D_0022889C;
extern u8 D_0022889D;
extern u8 D_00228744;
extern u8 D_00228743;
extern u8 D_0022889C_ARR[];

void frontend_screen_trophy_award(void) {
    u8 *base;
    s32 pad_id;
    s32 val, i;
    u8 tier;
    char buf[48];
    char *strs[3];
    s16 mode;

    base = (u8 *)GP32(0x120C);
    pad_id = (D_0022871A == 2) ? -1 : 0;

    if (base[6] != 0) {
        ui_select_bimg(0x13);
        *(u32 *)(base + 0xE0) = 0;
        *(u32 *)(base + 0xC8) = 0;
        *(u32 *)(base + 0xCC) = 0;
        if (*(s16 *)(base + 2) == 0x708) {
            return;
        }
        *(void **)(base + 0xAEC) = heap_alloc(0x80, 1, 0);
        goto init_unlock;
    }

    for (;;) {
        frontend_showroom_poll_slots(0);
        ui_draw_wave_background(0x800);
        ui_draw_help_banner(0, GP32(0x13D4), 0x21, 400, 0x24, 0x1DA);
        ui_draw_rect(10, 10, 10, 0x2D, 0x68, 0x1B2, 0x87, -0xC9);
        ui_draw_frame_border(0x94, 0x94, 0xA0, 0x2C, 0x68, 0x1B2, 0x87, 1);
        ui_text_select_font(0);
        ui_text_draw(0xE0, 0xE0, 10, *(char **)(base + 0xAEC), 0xEF, 0x70, 1);
        ui_text_select_font(3);
        ui_text_set_shadow(2.0f, 1.0f);
        ui_text_draw(0xE6, 0xE6, 0xE6, ui_string_get(0xA8C), 0xEF, 0x37, 1);
        ui_text_set_shadow(0.0f, 0.0f);

        if (base[7] == 0) {
            frontend_showroom_update(1);
            frontend_render_3d_scene(0, 1, 1);
            mode = *(s16 *)(base + 0xAF0);
            if (mode == 1) {
                val = *(s32 *)(base + 0xAAC);
                ui_text_select_font(1);
                ui_text_set_shadow(2.0f, 0.5f);
                ui_text_set_outline(1.0f);
                ui_text_draw(0xE6, 0xE6, 0xE6, ui_string_get(0x13D7 - val), 0xFD, 0xB8, 1);
                ui_text_set_outline(0.0f);
                ui_text_set_shadow(0.0f, 0.0f);
                if (*(s32 *)(base + 0xCC) == 0) {
                    ui_load_cimg_to_slot(D_002288B2, 0);
                    *(s32 *)(base + 0xCC) = 1;
                }
                ui_draw_sprite_quad(197.0f, 232.0f, 312.0f, 304.0f, 0.0f, 0);
                ui_draw_frame_border(0, 0, 0, 0xC5, 0xE8, 0x138, 0x130, 1);
                strcpy(buf, ui_string_get(0x837));
                strcat(buf, (char *)(base + 0x9EF));
                ui_draw_button_box(2, buf, 0x103, 0x161);
            } else if (mode == 2) {
                ui_text_select_font(1);
                ui_text_set_shadow(2.0f, 0.5f);
                ui_text_set_outline(1.0f);
                ui_text_draw(0xE6, 0xE6, 0xE6, ui_string_get(*(s32 *)(base + 0xAF8) + *(s32 *)(base + 0xAF4) * 10 + 5000), 0xFD, 0xA4, 1);
                ui_text_set_outline(0.0f);
                *(u32 *)(base + 0x8E8) = 0x5DC;
                frontend_draw_3d_icon(*(s32 *)(base + 0xAF4), *(s32 *)(base + 0xAF8) - 1, 0.0f, 0.32f);
                if (*(s32 *)(base + 0xAF4) == (s32)GP32(-0x5B30) && *(s32 *)(base + 0xAF8) == (s32)GP32(-0x5B2C)) {
                    strcpy(buf, ui_string_get(0x837));
                    strcat(buf, (char *)(base + 0x9EF));
                    ui_draw_button_box(2, buf, 0x103, 0x161);
                }
            } else if (mode == 3) {
                strs[0] = ui_string_get(0xABF);
                strs[1] = ui_string_get(0xAC0);
                strs[2] = ui_string_get(0xAC1);
                val = (D_00228743 == 1) + (D_00228744 == 1);
                ui_text_select_font(1);
                ui_text_set_shadow(2.0f, 0.5f);
                ui_text_set_outline(1.0f);
                ui_text_draw(0xE6, 0xE6, 0xE6, strs[val], 0xFD, 0xAA, 1);
                ui_text_set_outline(0.0f);
            } else if (mode == 4) {
                ui_text_select_font(1);
                ui_text_set_shadow(2.0f, 0.5f);
                ui_text_set_outline(1.0f);
                ui_text_draw(0xE6, 0xE6, 0xE6, *(char **)(&GP8(-0x6A70) + *(s32 *)(base + 0xAF4) * 0x1C), 0xFD, 0x9C, 1);
                ui_text_set_outline(0.0f);
                if (base[0x9EF] != 0) {
                    strcpy(buf, ui_string_get(0x839));
                    strcat(buf, (char *)(base + 0x9EF));
                    ui_draw_button_box(2, buf, 0xFD, 0xC0);
                }
            }
            frontend_render_car_preview(0, 1, 0);
            ui_text_set_shadow(0.0f, 0.0f);
            prim_set_viewport_from_cam(*(void **)(base + 0xD8));
        }

        ui_pad_poll();
        if (ui_pad_button_hit(0x40, pad_id, 1) != 0) {
            if (base[0x918] < 2) {
                *(u16 *)(base + 4) = frontend_advance_state();
            } else {
                *(u16 *)(base + 4) = 0;
            }
        }
        ui_pad_update_repeat();

        if (base[7] == 0) {
            *(s32 *)(base + 0xE0) += 1;
            return;
        }
        gs_ot_init_frame_tags();
        frontend_showroom_setup_views(0.5235988f, 0.0f, 1, 1, 1);
        if (base[0x918] == 0) {
            *(s32 *)(base + 0xE0) += 1;
            return;
        }
        *(s32 *)(base + 0xC8) = 1;

init_unlock:
        frontend_showroom_poll_slots(1);
        frontend_showroom_setup_views(0.5235988f, 0.0f, 1, 1, 0);
        base[0x918] = 0;
        *(u16 *)(base + 0xAF0) = 0;

        if (*(s32 *)(base + 0xAAC) >= 0) {
            if (*(s16 *)(base + 0xAF0) == 0) {
                *(u16 *)(base + 0xAF0) = 1;
                strcpy(*(char **)(base + 0xAEC), ui_string_get(0xA96));
                val = *(s32 *)(base + 0xAAC);
                if (val < 0) {
                    val += 0xD;
                } else if (val > 0xC) {
                    val -= 0xD;
                }
                D_002288B2 = (u8)val;
                *(s32 *)(base + 0xAAC) = -(*(s32 *)(base + 0xAAC) + 1);
                ui_name_set_default(-1);
            }
            base[0x918] += 1;
        }

        if (*(s32 *)(base + 0xAB0) >= 0 && *(s32 *)(base + 0xAB4) != 0) {
            if (*(s16 *)(base + 0xAF0) == 0) {
                *(u16 *)(base + 0xAF0) = 2;
                *(u32 *)(base + 0xAF4) = *(u32 *)(base + 0xAB0);
                *(u32 *)(base + 0xAF8) = *(u32 *)(base + 0xAB4);
                strcpy(*(char **)(base + 0xAEC), ui_string_get(0xAA0));
                *(s32 *)(base + 0xAB4) = -1;
                *(s32 *)(base + 0xAB0) = -1;
                if (*(s32 *)(base + 0xAF4) == (s32)GP32(-0x5B30) && *(s32 *)(base + 0xAF8) == (s32)GP32(-0x5B2C)) {
                    ui_name_set_default(-1);
                }
            }
            base[0x918] += 1;
        }

        if (*(s32 *)(base + 0xABC) >= 0) {
            if (*(s16 *)(base + 0xAF0) == 0) {
                *(u16 *)(base + 0xAF0) = 3;
                strcpy(*(char **)(base + 0xAEC), ui_string_get(0xAB4));
                *(u32 *)(base + 0xAF4) = *(u32 *)(base + 0xABC);
                *(s32 *)(base + 0xABC) = -1;
                if (D_0022889C < (*(u32 *)(base + 0xAF4) & 0xFF)) {
                    D_0022889C = (u8)*(u32 *)(base + 0xAF4);
                }
                if (D_0022871A == 2 && D_0022889D < (*(u32 *)(base + 0xAF4) & 0xFF)) {
                    D_0022889D = (u8)*(u32 *)(base + 0xAF4);
                }
                base[0x78E] = base[0xAF4];
                frontend_preview_request_car(0, base[0x78C], base[0xAF4]);
            }
            base[0x918] += 1;
        }

        if (*(s32 *)(base + 0xAC0) > 0) {
            if (*(s16 *)(base + 0xAF0) == 0) {
                tier = (D_00228743 == 1) + (D_00228744 == 1);
                *(u16 *)(base + 0xAF0) = 4;
                *(s32 *)(base + 0xAC0) -= 1;
                *(u32 *)(base + 0xAF4) = *(u32 *)(base + 0xAC4);
                for (i = 0; i < *(s32 *)(base + 0xAC0); i++) {
                    *(u32 *)(base + 0xAC4 + i * 4) = *(u32 *)(base + 0xAC8 + i * 4);
                }
                strcpy(*(char **)(base + 0xAEC), ui_string_get(0xABE));
                base[0x78C] = base[0xAF4];
                base[0x78E] = tier;
                frontend_preview_request_car(0, base[0xAF4], tier);
                if (*(s32 *)(base + 0xAF4) < 0x16) {
                    base[0x9EF] = 0;
                } else {
                    ui_name_set_default(*(s32 *)(base + 0xAF4));
                }
            }
            base[0x918] += base[0xAC0] + 1;
        }

        if (base[0x918] == 0) {
            heap_free(*(void **)(base + 0xAEC));
            *(u32 *)(base + 0xAEC) = 0;
            if ((s8)base[0xAFC] > 0) {
                for (i = 0; i < (s32)D_0022871A; i++) {
                    *((u8 *)0x22889C + i) = 0;
                }
            }
            return;
        } else if (*(s32 *)(base + 0xC8) != 0) {
            *(u16 *)(base + 4) = 0x708;
            return;
        }
        return;
    }
}
