/* @orig func_00184A60 0x00184A60 */
#include "ps2types.h"

/* Extern declarations for functions called by func_00184A60 */
extern u32 heap_alloc(u32 size, s32 mode, u32 alignment);
extern s32 math_rand_next_a(void);
extern s32 camera_create(s32);
extern s16 frontend_advance_state(void);
extern void frontend_textbox_create(s32, void *, s32, s32);
extern void frontend_reset_records(s32 mode, s32 validFlag);
extern void ui_sprite_slot_bind_tex(s32, s32, s32, s32, s32, s32, s32, s32);
extern s32 ui_string_get(s32);
extern u8 audio_get_output_mode(void);
extern u8 audio_get_ch1_volume(void);
extern void audio_get_ch2_volume(void);
extern u8 audio_get_ch4_volume(void);
extern u8 audio_get_ch5_volume(void);

/* Extern declarations for global variables and structs */
extern u8 *D_001F28FC;         /* gp + 0x120c: POINTER to the FrontEnd context (lw then use; not an array) */
extern s32 D_001F2AA0[];       /* gp + 0x13b0 */
extern u8 D_001EC470[];        /* gp - 0x5280 */
extern u8 D_001EC550[];        /* gp - 0x51a0 */
extern u8 D_001EC5F0[];        /* gp - 0x5100 */
extern u8 D_001EC690[];        /* gp - 0x5060 */
extern u8 D_001EC6F0[];        /* gp - 0x5000 */
extern u8 D_001EC770[];        /* gp - 0x4f80 */
extern u8 D_001EC830[];        /* gp - 0x4ec0 */
extern u8 D_001EC8F0[];        /* gp - 0x4e00 */
extern u8 D_001EC950[];        /* gp - 0x4da0 */
extern s32 D_001F2920[];       /* gp + 0x1230 */
extern s32 D_001F2A80[];       /* gp + 0x1390 */
extern s32 D_001F2A78[];       /* gp + 0x1388 */
extern s32 D_001F2A74[];       /* gp + 0x1384 */
extern s32 D_001F2A70[];       /* gp + 0x1380 */
extern s32 D_001F2A68[];       /* gp + 0x1378 */
extern s32 D_001F2A60[];       /* gp + 0x1370 */
extern s32 D_001F2A58[];       /* gp + 0x1368 */
extern s32 D_001F2A50[];       /* gp + 0x1360 */
extern s32 D_001F2A48[];       /* gp + 0x1358 */
extern s32 D_001F2A40[];       /* gp + 0x1350 */
extern s32 D_001F2A30[];       /* gp + 0x1340 */
extern s32 D_001F2A20[];       /* gp + 0x1330 */
extern s32 D_001F2A10[];       /* gp + 0x1320 */

extern u8 D_00228640;
extern u8 D_00228879;
extern u8 D_00228878;
extern u8 D_00228877;
extern u8 D_00228880;
extern u8 D_00228875;
extern u8 D_00228876;
extern u8 D_00228723;
extern u8 D_0022887A;
extern u8 D_0022887D;
extern u8 D_002288B0;
extern u8 D_002288B1;
extern u8 D_002288B2;
extern u8 D_002288B3;
extern u8 D_002288B4;
extern u8 D_002288B5;
extern u8 D_002288B6;
extern u8 D_002288B7;
extern u8 D_002288B8;
extern u8 D_0022A048;
extern u8 D_0022A049;
extern u8 D_0022A03E;
extern u8 D_0022A03C;
extern u8 D_0022A03F;
extern u8 D_0022A03D;
extern u8 D_0022A041;
extern u8 D_0022A040;
extern u8 D_00228891;
extern u8 D_00228892;
extern u8 D_00228893;
extern u8 D_00228895;
extern u8 D_00228896;
extern u8 D_00228897;
extern u8 D_00228898;

extern s16 D_001EBA20[];       /* gp - 0x5cd0 */
extern s32 D_001EBA24;         /* gp - 0x5ccc */
extern s32 D_001EBA28;         /* gp - 0x5cc8 */
extern s32 D_001EBA2C;         /* gp - 0x5cc4 */
extern s32 D_001EBA30;         /* gp - 0x5cc0 */
extern s32 D_001EBA34;         /* gp - 0x5cbc */

extern u8 D_002287BE;
extern u8 *D_001F21C0;         /* gp + 0x0ad0 */
extern u8 D_00228721;
extern u8 D_00228722;
extern u8 D_0022871D;
extern u16 D_0022871E;

extern u32 D_0022AC80;
extern f32 D_0022873C;
extern u8 D_00228720;
extern u32 D_001F2900;         /* gp + 0x1210 */
extern u8 D_00228874;
extern u32 D_001F29F0;         /* gp + 0x1300 */
extern u16 D_001F29F4;         /* gp + 0x1304 */
extern u32 D_001F22B8;         /* gp + 0x0bc8 */
extern u8 D_001F30D0;          /* gp + 0x19e0 */

extern u8 D_001EAC80[];        /* gp - 0x6a70 */
extern s32 D_001EB9C0[];       /* gp - 0x5d30 */
extern s32 g_ui_text_icon_slots[];       /* gp - 0x4ab0 */
extern u8 *D_001ED0E0;         /* gp - 0x4610 */
extern f32 D_001F2454;         /* gp + 0x0d64 */
extern u8 D_001F2458;          /* gp + 0x0d68 */
extern u8 D_001F21E4;          /* gp + 0x0af4 */

/*
 * func_00184A60:
 * Initializes UI/HUD layout tables, sound/resource handles, game state arrays,
 * and passes visual component definitions to func_001A5C30.
 */
void frontend_init_screens(void) {
    s32 i, j, k;
    u8 *ctx;
    u8 *base;
    s32 seed;

    for (i = 0; i < 0x1f; i++) {
        D_001F2AA0[i] = ui_string_get(i + 3000);
    }

    ctx = (u8 *)D_001F28FC;

    for (i = 0; i < 7; i++) {
        frontend_textbox_create((s32)(ctx + i * 0x20 + 0xb00), &D_001EC470[i * 0x20], 0x48, 0x90 + i * 0x20);
    }
    for (i = 0; i < 5; i++) {
        frontend_textbox_create((s32)(ctx + i * 0x20 + 0xbe0), &D_001EC550[i * 0x20], 0x48, 0xab + i * 0x20);
    }
    for (i = 0; i < 5; i++) {
        frontend_textbox_create((s32)(ctx + i * 0x20 + 0xc80), &D_001EC5F0[i * 0x20], 0x48, 0xba + i * 0x20);
    }
    for (i = 0; i < 3; i++) {
        frontend_textbox_create((s32)(ctx + i * 0x20 + 0xd20), &D_001EC690[i * 0x20], 0x48, 0xc3 + i * 0x20);
    }
    for (i = 0; i < 4; i++) {
        frontend_textbox_create((s32)(ctx + i * 0x20 + 0xd80), &D_001EC6F0[i * 0x20], 0x48, 0xb9 + i * 0x20);
    }
    for (i = 0; i < 6; i++) {
        frontend_textbox_create((s32)(ctx + i * 0x20 + 0xe00), &D_001EC770[i * 0x20], 0x48, 0x9e + i * 0x20);
    }
    for (i = 0; i < 6; i++) {
        frontend_textbox_create((s32)(ctx + i * 0x20 + 0xec0), &D_001EC830[i * 0x20], 0x48, 0xa7 + i * 0x20);
    }
    for (i = 0; i < 3; i++) {
        frontend_textbox_create((s32)(ctx + i * 0x20 + 0xf80), &D_001EC8F0[i * 0x20], 0x55, 0x8c + i * 0x20);
    }
    for (i = 0; i < 3; i++) {
        frontend_textbox_create((s32)(ctx + i * 0x20 + 0xfe0), &D_001EC950[i * 0x20], 0x50, 0x8c + i * 0x20);
    }

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 2; j++) {
            D_001F2920[i * 2 + j] = ui_string_get(0x1389 + i * 10 + j);
        }
    }

    for (i = 0; i < 5; i++) {
        D_001F2A80[i] = ui_string_get(i + 0x7a);
    }
    for (i = 0; i < 2; i++) {
        D_001F2A78[i] = ui_string_get(i + 0x84);
    }
    for (i = 0; i < 1; i++) {
        D_001F2A74[i] = ui_string_get(i + 0xcb);
    }
    for (i = 0; i < 1; i++) {
        D_001F2A70[i] = ui_string_get(i + 0xd6);
    }
    for (i = 0; i < 2; i++) {
        D_001F2A68[i] = ui_string_get(i + 0x130);
    }
    for (i = 0; i < 2; i++) {
        D_001F2A60[i] = ui_string_get(i + 0x13a);
    }
    for (i = 0; i < 2; i++) {
        D_001F2A58[i] = ui_string_get(i + 0x264);
    }
    for (i = 0; i < 2; i++) {
        D_001F2A50[i] = ui_string_get(i + 0x26e);
    }
    for (i = 0; i < 2; i++) {
        D_001F2A48[i] = ui_string_get(i + 0x278);
    }
    for (i = 0; i < 2; i++) {
        D_001F2A40[i] = ui_string_get(i + 0x282);
    }
    for (i = 0; i < 4; i++) {
        D_001F2A30[i] = ui_string_get(i + 0x2e6);
    }
    for (i = 0; i < 3; i++) {
        D_001F2A20[i] = ui_string_get(i + 0x2f0);
    }
    for (i = 0; i < 3; i++) {
        D_001F2A10[i] = ui_string_get(i + 0xa2d);
    }

    *(s16 *)(ctx + 0) = 2000;
    *(s16 *)(ctx + 2) = -1;
    *(u8 *)(ctx + 0xaa8) = 0;

    base = &D_00228640;

    if (D_00228640 == 0) {
        D_00228879 = 0;
        D_00228878 = 0;
        D_00228877 = 0;
        D_00228880 = 1;
        D_00228875 = 0;
        D_00228876 = 1;
        D_00228723 = 0;
        D_0022887A = 2;
        D_0022887D = 3;

        for (i = 0; i < 2; i++) {
            base[0x25a + i] = 1;
            base[0x25c + i] = 0;
            base[0x25e + i] = 1;
            base[0x260 + i] = 0;
            base[0x243 + i] = 0;
            base[0x241 + i] = 0;
            base[0x1a02 + i] = 0xff;
            base[0x1a04 + i] = 0;
            base[0x1a06 + i] = 1;
            base[0xcd + i * 11] = 0;
            base[0xc4 + i * 11] = 0;
            base[0x23b + i] = 2;
            base[0x23e + i] = 3;
        }

        for (i = 0; i < 7; i++) {
            base[0x262 + i] = 1;
            base[0x269 + i] = 0;
        }

        D_002288B0 = 0;
        D_002288B1 = 0;
        D_002288B2 = 0;
        D_002288B3 = 0;
        D_002288B4 = 0;
        D_002288B5 = 0;
        D_002288B6 = 0;
        D_002288B7 = 0;
        D_002288B8 = 0;
        D_0022A048 = 0;
        D_0022A049 = 0;

        audio_get_ch2_volume();
        D_0022A03E = audio_get_ch1_volume();
        D_0022A03C = audio_get_ch4_volume();
        D_0022A03F = audio_get_ch5_volume();
        D_0022A03D = audio_get_output_mode();
        D_0022A041 = 0;
        D_0022A040 = 1;

        D_00228891 = 8;
        D_00228892 = 3;
        D_00228893 = 0;
        D_00228895 = 8;
        D_00228896 = 4;
        D_00228897 = 3;
        D_00228898 = 0;

        for (i = 0; i < 0x24; i++) {
            base[0x102 + i * 3] = (i < 0xb) ? 0 : 1;
            base[0x103 + i * 3] = 0;
            base[0x104 + i * 3] = 0;
        }

        for (i = 0; i < 8; i++) {
            for (j = 0; j < 2; j++) {
                base[0x16e + i * 2 + j] = 0;
            }
        }

        for (i = 0; i < 0xd; i++) {
            base[0x17e + i * 0xe] = 0;
            for (j = 0; j < 3; j++) {
                *(s16 *)(base + 0x180 + i * 0xe + j * 2) = D_001EBA20[i * 16 + j * 4];
                *(s16 *)(base + 0x186 + i * 0xe + j * 2) = D_001EBA20[i * 16 + j * 4 + 2];
            }
        }

        D_002287BE = 1;
        *(u8 *)(base + 0x16d + (s32)D_001EBA20[0] * 2 + D_001EBA24) = 1;
        *(u8 *)(base + 0x16d + D_001EBA28 * 2 + D_001EBA2C) = 1;
        *(u8 *)(base + 0x16d + D_001EBA30 * 2 + D_001EBA34) = 1;

        frontend_reset_records(-1, 1);

        *(s32 *)(D_001F21C0 + 0x20) = 0;
        *(s16 *)(ctx + 4) = 100;

        D_00228721 = 0;
        D_00228722 = 0;
        D_0022871D = 1;
        D_0022871E = 0;
        D_00228640 = 1;
    } else if (D_00228640 == 1) {
        audio_get_ch2_volume();
        D_0022A03E = audio_get_ch1_volume();
        D_0022A03C = audio_get_ch4_volume();
        D_0022A03F = audio_get_ch5_volume();
        D_0022A03D = audio_get_output_mode();
        D_0022A041 = 0;
        D_0022A040 = *(u8 *)(D_001F21C0 + 0x34) + 1;

        if (D_00228722 == 0) {
            *(s16 *)(ctx + 4) = frontend_advance_state();
        } else {
            D_00228722 = 0;
            *(s16 *)(ctx + 4) = 100;
        }
    } else {
        *(s16 *)(ctx + 4) = 100;
        D_00228721 = 0;
        D_00228722 = 0;
        D_0022871D = 1;
        D_0022871E = 0;
        D_00228640 = 1;
    }

    *(u8 *)(ctx + 0xf7) = 0;
    *(u8 *)(ctx + 0xf6) = 0;

    *(s32 *)(ctx + 0xd8) = camera_create(-1);
    *(s32 *)(ctx + 0xdc) = camera_create(-1);

    D_0022AC80 = -1;
    D_0022873C = 1.0f;
    D_00228720 = 0;
    D_001F2900 = 0;
    *(s32 *)(ctx + 0xaec) = 0;
    *(u8 *)(ctx + 0x22) = 0;
    *(s32 *)(ctx + 0x10) = 0xff;

    seed = math_rand_next_a() & 3;
    if (seed != 0) {
        *(s32 *)(ctx + 0x14) = seed + 0x13;
    } else {
        *(s32 *)(ctx + 0x14) = 0;
    }

    *(u8 *)(ctx + 6) = 1;
    *(u8 *)(ctx + 7) = 0;
    *(u8 *)(ctx + 0xc) = 0;
    *(u8 *)(ctx + 9) = 0;
    *(u8 *)(ctx + 8) = 0;

    if (D_00228874 != 0) {
        *(u8 *)(ctx + 0xb3d) = 1;
        D_00228874 = 0;
    }

    D_001F29F0 = 0x100;
    D_001F29F4 = 0xffff;
    *(s16 *)(ctx + 0xa) = 0;
    *(s16 *)(ctx + 0xd0) = (s16)0xf000;
    *(u8 *)(ctx + 0xd2) = 1;
    *(s32 *)(ctx + 0x974) = 0;
    *(s32 *)(ctx + 0x970) = 0;
    *(s32 *)(ctx + 0x914) = -1;
    *(s32 *)(ctx + 0xd4) = 0;
    *(s32 *)(ctx + 0xe0) = 0;
    *(u32 *)(ctx + 0xf0) = D_001F22B8;
    *(u32 *)(ctx + 0xec) = D_001F22B8;
    *(s32 *)(ctx + 0x18) = 0;
    *(s32 *)(ctx + 0x1c) = 0;
    *(u8 *)(ctx + 0xd3) = 0;
    *(u8 *)(ctx + 0x978) = 0;
    *(u8 *)(ctx + 0xafc) = 0;
    *(u8 *)(ctx + 0xf9) = 0;
    D_001F30D0 = 0;

    for (i = 0; i < 3; i++) {
        *(u8 *)(ctx + i * 0x14 + 0x730) = 0;
        *(u8 *)(ctx + i * 0x14 + 0x72e) = 0;
        *(s32 *)(ctx + i * 0x14 + 0x734) = 0;
        *(s32 *)(ctx + i * 0x14 + 0x738) = 0;
        *(s32 *)(ctx + i * 0x14 + 0x73c) = 0;
    }

    for (i = 0; i < 2; i++) {
        *(s32 *)(ctx + i * 4 + 0x780) = 0;
        *(u32 *)(ctx + i * 4 + 0xec) = D_001F22B8;
    }

    *(u32 *)(ctx + 0x45c) = heap_alloc(0x90, 2, 0);
    *(u32 *)(ctx + 0x8e0) = heap_alloc(0x90, 2, 0);

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 0x24; j++) {
            u8 val = D_001EAC80[j * 0x1c + 6];
            *(u16 *)(ctx + 0x4a2 + i * 6 + j * 0x12) = (u16)(i + val * 3);
            *(u16 *)(ctx + 0x4a4 + i * 6 + j * 0x12) = (u16)(i + val * 3);
            *(s16 *)(ctx + 0x4a6 + i * 6 + j * 0x12) = (s16)(i + j * 3);
        }
    }

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 2; j++) {
            *(s32 *)(ctx + 0x7cc + i * 0x20 + j * 0x10) = D_001F2920[i * 2 + j];
            *(s32 *)(ctx + 0x7d0 + i * 0x20 + j * 0x10) = D_001EB9C0[i * 3 + j];
            *(s16 *)(ctx + 0x7d4 + i * 0x20 + j * 0x10) = (s16)i;
            *(s16 *)(ctx + 0x7d6 + i * 0x20 + j * 0x10) = -1;
            *(s16 *)(ctx + 0x7d8 + i * 0x20 + j * 0x10) = (s16)(j - 1 + 1000 + i * 3);
            *(s16 *)(ctx + 0x7da + i * 0x20 + j * 0x10) = (s16)(i * 4 + j);
        }
    }

    ui_sprite_slot_bind_tex(0, 0, 1, 10, 0x20, 0x20, 0x20, 0x20);
    ui_sprite_slot_bind_tex(0x40, 0, 1, 0xb, 0x10, 0x10, 6, 6);
    ui_sprite_slot_bind_tex(0x60, 0x10, 1, 0xc, 0x10, 0x10, 0xc, 0xc);
    ui_sprite_slot_bind_tex(0x40, 0x20, 1, 0xd, 0x40, 0x20, 0x2c, 0x20);
    ui_sprite_slot_bind_tex(0x40, 0x40, 1, 0xe, 0x40, 0x20, 0x2d, 0x20);
    ui_sprite_slot_bind_tex(0x50, 0, 1, 0xf, 0x10, 0x10, 5, 6);
    ui_sprite_slot_bind_tex(0x40, 0x10, 1, 0x10, 0x10, 0x10, 6, 5);
    ui_sprite_slot_bind_tex(0x50, 0x10, 1, 0x11, 0x10, 0x10, 5, 9);
    ui_sprite_slot_bind_tex(0x60, 0, 1, 0x12, 0x10, 0x10, 10, 5);
    ui_sprite_slot_bind_tex(0x70, 0, 1, 0x13, 0x10, 0x10, 5, 5);
    ui_sprite_slot_bind_tex(0x80, 0, 1, 0x14, 0x10, 0x10, 0x10, 9);
    ui_sprite_slot_bind_tex(0x70, 0x10, 1, 0x15, 0x10, 0x10, 4, 4);
    ui_sprite_slot_bind_tex(0x80, 0x10, 1, 0x16, 0x10, 0x10, 4, 4);

    for (i = 0; i < 10; i++) {
        s32 *cfg = &g_ui_text_icon_slots[i * 11];
        ui_sprite_slot_bind_tex(cfg[0], cfg[1], cfg[2], cfg[3], cfg[4], cfg[5], cfg[6], cfg[7]);
    }

    *(f32 *)(D_001ED0E0 + 0x4fc) = 0.4f;
    *(s32 *)(D_001ED0E0 + 0x50c) = 0;
    *(s32 *)(D_001ED0E0 + 0x510) = 0;

    D_001F2454 = 0.5f;
    D_001F2458 = 1;
    D_001F21E4 = 4;
}
