/* @orig func_0019A3A0 0x0019A3A0 */
#include "ps2types.h"

extern void ui_select_bimg(s32); /* func_001A0090 */
extern void frontend_showroom_poll_slots(s32); /* func_001A64B0 */
extern void frontend_preview_request_car(s32, u8, u8); /* func_001A6960 */
extern void strcpy(char *, char *); /* func_0011AF44 */
extern void frontend_showroom_setup_views(f32, f32, s32, s32, s32); /* func_001C5E30 */
extern void ui_draw_wave_background(s32); /* func_001A0180 */
extern void ui_draw_help_banner(s32, u32, s32, s32, s32, s32); /* func_001A27A0 */
extern void frontend_showroom_update(s32); /* func_001C67F0 */
extern void frontend_render_3d_scene(s32, s32, s32); /* func_001C76E0 */
extern void ui_text_select_font(s32); /* func_001A4C50 */
extern void ui_text_set_shadow(f32, f32); /* func_001A4D30 */
extern char *ui_string_get(s32); /* func_001A75A0 */
extern void ui_text_draw(s32, s32, s32, char *, s32, s32, s32); /* func_001A32F0 */
extern void ui_text_set_outline(f32); /* func_001A4DD0 */
extern void ui_draw_rect(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A1CF0 */
extern void ui_draw_frame_border(s32, s32, s32, s32, s32, s32, s32, s32); /* func_001A2C50 */
extern u8 *ui_string_resolve(u8 *); /* func_001A4A30 */
extern void ui_text_draw_time(s32, s32, s32, s32, s32, u32); /* func_001A2130 */
extern void frontend_render_car_preview(s32, s32, s32); /* func_001C74D0 */
extern void prim_set_viewport_from_cam(void *); /* func_001703C0 */
extern void frontend_render_3d_preview(f32, f32, f32, f32, f32, f32, s32, s32); /* func_001C6A90 */
extern void ui_pad_poll(void); /* func_00188ED0 */
extern s32 ui_pad_button_hit(s32, s32, s32); /* func_00189090 */
extern u16 frontend_advance_state(void); /* func_00185960 */
extern void ui_pad_update_repeat(void); /* func_00189190 */
extern void gs_ot_init_frame_tags(void); /* func_0012C3F0 */

extern u8 D_0022871A;
extern u8 D_002288B2;
extern u8 D_00228640[];

void frontend_screen_unlock_reward(void) {
    u8 *base;
    u8 idx;
    u8 *entry;
    u8 *rec_base;
    s32 i, j, off, pad_id, x_end;
    /* $s1 as in the original, live across 001C6A90: 001542E0 -> 00121FA0 spills it, and 0012DF70 / 00168580 copy that
     * uninitialised slot to the matrix stack and the draw packet (tree 0019A3A0). */
    register s32 y_pos __asm__("$17");

    base = (u8 *)GP32(0x120C);
    idx = base[0xA36];

    if (base[6] != 0) {
        ui_select_bimg(7);
        *(u16 *)(base + 0xC4) = D_0022871A;
        if (base[0xA36] != 0) {
            frontend_showroom_poll_slots(1);
            D_0022871A = 1;
            idx = base[0xA36] - 1;
            base[0xA36] = idx;
            entry = base + (u32)idx * 0x20;
            if (entry[0xA38] != 0) {
                D_0022871A = 2;
            }
            base[0x78C] = entry[0xA42];
            base[0x78E] = entry[0xA43];
            frontend_preview_request_car(0, entry[0xA42], entry[0xA43]);
            if (entry[0xA38] != 0) {
                base[0x78D] = entry[0xA4D];
                base[0x78F] = entry[0xA4E];
                frontend_preview_request_car(1, entry[0xA4D], entry[0xA4E]);
            }
            if (entry[0xA38] == 0) {
                rec_base = D_00228640 + (u32)D_002288B2 * 100;
                i = 0;
                while (*(u32 *)(rec_base + i * 0x14 + 0x1A10) != 0) {
                    if ((s32)entry[0xA54] < (s32)*(s8 *)(rec_base + i * 0x14 + 0x1A0C) ||
                        (*(u32 *)(entry + 0xA50) < *(u32 *)(rec_base + i * 0x14 + 0x1A10) &&
                         (s32)entry[0xA54] == (s32)*(s8 *)(rec_base + i * 0x14 + 0x1A0C))) {
                        break;
                    }
                    i++;
                    if (i > 4) break;
                }
                if (i < 5) {
                    if (i < 4) {
                        j = 4;
                        off = 0x50;
                        do {
                            rec_base = D_00228640 + (u32)D_002288B2 * 100;
                            strcpy((char *)(rec_base + off + 0x1A14), (char *)(rec_base + (j - 1) * 0x14 + 0x1A14));
                            rec_base = D_00228640 + (u32)D_002288B2 * 100 + off;
                            j--;
                            rec_base[0x1A0C] = rec_base[0x19F8];
                            *(u32 *)(rec_base + 0x1A10) = *(u32 *)(rec_base + 0x19FC);
                            off -= 0x14;
                        } while (i < j);
                    }
                    off = i * 0x14;
                    rec_base = D_00228640 + (u32)D_002288B2 * 100 + off;
                    strcpy((char *)(rec_base + 0x1A14), (char *)(entry + 0xA39));
                    rec_base[0x1A0C] = entry[0xA54];
                    *(u32 *)(rec_base + 0x1A10) = *(u32 *)(entry + 0xA50);
                }
            } else if (entry[0xA38] == 1) {
                rec_base = D_00228640 + (u32)D_002288B2 * 0x8C;
                i = 0;
                while (*(u32 *)(rec_base + i * 0x1C + 0x1F24) != 0) {
                    if ((s32)entry[0xA54] < (s32)*(s8 *)(rec_base + i * 0x1C + 0x1F20) ||
                        (*(u32 *)(entry + 0xA50) < *(u32 *)(rec_base + i * 0x1C + 0x1F24) &&
                         (s32)entry[0xA54] == (s32)*(s8 *)(rec_base + i * 0x1C + 0x1F20))) {
                        break;
                    }
                    i++;
                    if (i > 4) break;
                }
                if (i < 5) {
                    if (i < 4) {
                        j = 4;
                        off = 0x70;
                        do {
                            j--;
                            rec_base = D_00228640 + (u32)D_002288B2 * 0x8C + off;
                            off -= 0x1C;
                            *(u32 *)(rec_base + 0x1F20) = *(u32 *)(rec_base + 0x1F04);
                            *(u32 *)(rec_base + 0x1F24) = *(u32 *)(rec_base + 0x1F08);
                            *(u32 *)(rec_base + 0x1F28) = *(u32 *)(rec_base + 0x1F0C);
                            *(u32 *)(rec_base + 0x1F2C) = *(u32 *)(rec_base + 0x1F10);
                            *(u32 *)(rec_base + 0x1F30) = *(u32 *)(rec_base + 0x1F14);
                            *(u32 *)(rec_base + 0x1F34) = *(u32 *)(rec_base + 0x1F18);
                            *(u32 *)(rec_base + 0x1F38) = *(u32 *)(rec_base + 0x1F1C);
                        } while (i < j);
                    }
                    off = i * 0x1C;
                    rec_base = D_00228640 + (u32)D_002288B2 * 0x8C + off;
                    strcpy((char *)(rec_base + 0x1F28), (char *)(entry + 0xA39));
                    strcpy((char *)(rec_base + 0x1F31), (char *)(entry + 0xA44));
                    rec_base[0x1F20] = entry[0xA54];
                    *(u32 *)(rec_base + 0x1F24) = *(u32 *)(entry + 0xA50);
                }
            }
            *(u16 *)(base + 0x968) = 0x92;
            *(s32 *)(base + 0x8F0) = 25000;
            frontend_showroom_setup_views(0.5235988f, 0.0f, 1, D_0022871A, 0);
        } else {
            *(u16 *)(base + 4) = 200;
        }
    }

    pad_id = (*(s16 *)(base + 0xC4) == 2) ? -1 : 0;
    frontend_showroom_poll_slots(0);
    ui_draw_wave_background(0x800);
    ui_draw_help_banner(pad_id, GP32(0x13D4), 0x21, 400, 0x24, 0x1DA);
    frontend_showroom_update(1);
    frontend_render_3d_scene(0, 1, 1);
    ui_text_select_font(3);
    ui_text_set_shadow(2.0f, 0.9f);
    ui_text_draw(0xE6, 0xE6, 0xE6, ui_string_get(D_002288B2 + 0x13D8), 0x133, 0x37, 1);
    ui_text_select_font(1);
    ui_text_set_outline(1.0f);
    ui_text_set_shadow(3.0f, 0.9f);

    entry = base + (u32)idx * 0x20;
    ui_text_draw(0xE6, 0xE6, 0xE6, ((char **)&GP8(0x1320))[entry[0xA54]], 0x132, 0x56, 1);
    ui_text_set_outline(0.0f);
    ui_text_set_shadow(2.0f, 0.9f);

    x_end = (entry[0xA38] == 0) ? 0x78 : 0x6E;
    y_pos = 0xD2;
    ui_draw_rect(0x6A, 0x6C, 0xDC, -100, 0xD2, x_end - *(s16 *)(base + 0x968), 0xF0, -0x97);
    ui_draw_frame_border(100, 100, 100, -100, 0xD2, x_end - *(s16 *)(base + 0x968), 0xF0, 1);
    ui_text_draw(0xE6, 0xE6, 0xE6, (char *)ui_string_resolve(entry + 0xA39), (x_end - *(s16 *)(base + 0x968)) - 8, 0xD7, 2);

    if (entry[0xA38] == 1) {
        y_pos = 0xFC;
        x_end += 0x2B;
        ui_draw_rect(0x6A, 0x6C, 0xDC, -100, 0xFC, x_end - *(s16 *)(base + 0x968), 0x11A, -0x97);
        ui_draw_frame_border(100, 100, 100, -100, 0xFC, x_end - *(s16 *)(base + 0x968), 0x11A, 1);
        ui_text_draw(0xE6, 0xE6, 0xE6, (char *)ui_string_resolve(entry + 0xA44), (x_end - *(s16 *)(base + 0x968)) - 8, 0x103, 2);
    }

    ui_text_select_font(0);
    ui_draw_rect(0x6A, 0x6C, 0xDC, -100, y_pos + 0x2A, (x_end + 2) - *(s16 *)(base + 0x968), y_pos + 0x48, -0x97);
    ui_draw_frame_border(100, 100, 100, -100, y_pos + 0x2A, (x_end + 2) - *(s16 *)(base + 0x968), y_pos + 0x42, 0);
    ui_text_draw_time(0xE6, 0xE6, 0xE6, (x_end - 0x42) - *(s16 *)(base + 0x968), y_pos + 0x2F, *(u32 *)(entry + 0xA50));
    frontend_render_car_preview(0, 1, 0);
    ui_text_set_shadow(0.0f, 0.0f);
    prim_set_viewport_from_cam(*(void **)(base + 0xD8));
    __asm__ volatile("" : "+r"(y_pos));
    frontend_render_3d_preview(107.0f, 167.0f, 1.21f, (f32)(u32)(*(s32 *)(base + 0xE0) % 360) * 0.017453292f, 0.0f, 0.0f, 0, 3 - (u32)entry[0xA54]);
    __asm__ volatile("" :: "r"(y_pos));   /* still in $s1 */
    ui_pad_poll();

    if (ui_pad_button_hit(0x40, pad_id, 1) != 0) {
        if (base[0xA36] == 0) {
            *(u16 *)(base + 4) = frontend_advance_state();
        } else {
            *(u16 *)(base + 4) = 0x6A4;
        }
    }
    ui_pad_update_repeat();

    if (GP16(0x1304) == 0 && *(s32 *)(base + 0x8F0) > 0) {
        *(s32 *)(base + 0x8F0) -= (s32)GP32(0xBC4) * 400;
        if (*(s32 *)(base + 0x8F0) < 0) {
            *(s32 *)(base + 0x8F0) = 0;
        }
    }
    if (*(s16 *)(base + 0x968) > 0) {
        *(s16 *)(base + 0x968) -= (s16)GP32(0xBC4);
        if (*(s16 *)(base + 0x968) < 0) {
            *(s16 *)(base + 0x968) = 0;
        }
    }
    if (base[7] != 0) {
        if (*(s16 *)(base + 4) != 0x6A4) {
            gs_ot_init_frame_tags();
            frontend_showroom_setup_views(0.0f, 0.0f, D_0022871A, 1, 1);
        }
        D_0022871A = base[0xC4];
    }
    *(s32 *)(base + 0xE0) += 2;
}
