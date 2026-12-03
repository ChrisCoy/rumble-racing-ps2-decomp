/* @orig func_0018CEC0 0x0018CEC0 */
#include "ps2types.h"

extern s8 ui_menu_navigate(void *, s32); /* func_0019F880 */
extern void audio_play_ui_sfx(s16, u8); /* func_001AB7D0 */
extern s32 memcard_prepare_save_dir(void); /* func_0018C120 */
extern s8 memcard_get_status(void); /* func_001C3060 */
extern s8 memcard_close(u32); /* func_001C41A0 */
extern s8 memcard_read(u32, void *, s32, void *); /* func_001C4220 */
extern u32 memcard_write(u32, void *, s32, void *, u32); /* func_001C42F0 */
extern s8 memcard_open(u32, s32, const char *, u32, void *); /* func_001C40A0 */
extern s8 memcard_delete(u32, s32, const char *); /* func_001C4440 */
extern s8 memcard_mkdir(u32, s32, const char *); /* func_001C4520 */
extern void sprintf(char *, const char *, const char *, void *); /* func_0011AA40 */
extern char *ui_string_get(s32); /* func_001A75A0 */
extern s32 ui_dialog_prompt(s32, s32, char *, void *, s32); /* func_001A2240 */
extern s32 memcard_open_save_file(void); /* func_0018C950 */
extern s32 memcard_get_rescan_state(void); /* func_001C4C90 */
extern s32 memcard_is_save_filename(void *); /* func_0018CE10 */
extern u32 memcard_calc_save_clusters(s32 *); /* func_001C4BF0 */

extern u8 D_0022871A;
extern u8 D_0022B1D9;
extern s8 D_0022B1D8;
extern u8 D_0022AC7D;
extern s8 D_0022B1CD;
extern u32 D_0022B1D0;
extern u8 D_0022B200[];
extern u32 D_0022B1D4;
extern u32 D_0022AC80;
extern u8 D_0022ACE0[];
extern u8 D_0022B1DA;
extern u8 D_0022B1DB;
extern u8 D_0022B1CC;
extern s32 D_0022B1C0;
extern u8 D_0022AD60[];
extern u8 D_0022ADA0[];
extern u8 D_0022ADE0[];
extern u8 D_0022AE20[];
extern u8 D_0022AE60[];
extern s32 D_0022AE50;
extern s32 D_0022AE10;
extern s32 D_0022ADD0;
extern s32 D_0022AD50;
extern s32 D_0022AD90;
extern u8 D_00228640[];

extern const char D_001E8A30[];
extern const char D_001E8B30[];
extern const char D_001E8B10[];
extern const char D_001E8AF0[];
extern const char D_001E8AD0[];
extern const char D_001E8A10[];
extern const char D_001E8A28[];

void memcard_ui_update_dialogs(s32 arg0) {
    u8 *base;
    s32 pad_id, res, idx, i;
    s8 st;
    u32 flags;
    s32 list_buf[20];

    base = (u8 *)GP32(0x120C);
    pad_id = (D_0022871A == 1) ? 0 : -1;

    switch (D_0022B1D9) {
    case 0:
        if (arg0 == 0) {
            return;
        }
        if (base[0x978] == 0) {
            if (ui_menu_navigate(base + 0xF80, 3) != -1) {
                return;
            }
            audio_play_ui_sfx(0x48, 0xFF);  /* original: $a1 = -1 left over from the compare */
            if (base[8] == 0 && D_0022B1D8 == 1) {
                D_0022AC7D = 0;
                D_0022B1D9 = 4;
                return;
            }
            if (base[8] != 1) {
                return;
            }
        }
do_save_start:
        base[0x978] = 0;
        if (D_0022B1D8 == 1) {
            D_0022B1D9 = 3;
            D_0022AC7D = 0;
        } else {
            D_0022B1D9 = (memcard_prepare_save_dir() == 0) ? 0xFD : 2;
        }
        break;

    case 1:
        st = memcard_get_status();
        if (st == 4) {
            D_0022B1CD -= 1;
            if (D_0022B1CD == 0) {
                D_0022B1D9 = 0xFA;
                return;
            }
            if (D_0022B1CD == 1) {
                st = memcard_close(D_0022B1D0);
            } else {
                if (D_0022B1CD != 2) {
                    return;
                }
                st = memcard_read(D_0022B1D0, D_0022B200, 0x2544, &D_0022B1D4);
            }
            if (st == 0) {
                return;
            }
        } else if (st != 3) {
            return;
        }
        D_0022B1D8 = -1;
        D_0022B1D9 = 0xFC;
        break;

    case 2:
        st = memcard_get_status();
        if (st != 4) {
            if (st != 3) {
                return;
            }
            D_0022B1D8 = -2;
            D_0022B1D9 = 0xFD;
            return;
        }
        D_0022B1CD -= 1;
        if (D_0022B1CD == 0) {
            D_0022B1D8 = 1;
            D_0022B1D9 = 0xFB;
            return;
        }
        idx = D_0022B1CD - 0x10;
        switch (D_0022B1CD) {
        case 1:
            st = memcard_close(D_0022B1D0);
            break;
        case 2:
            st = (s8)memcard_write(D_0022B1D0, D_0022B200, 0x2544, &D_0022B1D4, 0);
            break;
        case 3:
            flags = (D_0022B1D8 == 1) ? 2 : 0x202;
            st = memcard_open(D_0022AC80, 0, D_001E8A30, flags, &D_0022B1D0);
            break;
        case 4:
            st = memcard_close(D_0022B1D0);
            break;
        case 5:
            st = (s8)memcard_write(D_0022B1D0, *(void **)(base + 0x984), *(s32 *)(base + 0x990), &D_0022B1D4, 0);
            break;
        case 6:
            flags = (D_0022B1D8 == 1) ? 2 : 0x202;
            st = memcard_open(D_0022AC80, 0, D_001E8B30, flags, &D_0022B1D0);
            break;
        case 7:
            st = memcard_close(D_0022B1D0);
            break;
        case 8:
            st = (s8)memcard_write(D_0022B1D0, *(void **)(base + 0x980), *(s32 *)(base + 0x98C), &D_0022B1D4, 0);
            break;
        case 9:
            flags = (D_0022B1D8 == 1) ? 2 : 0x202;
            st = memcard_open(D_0022AC80, 0, D_001E8B10, flags, &D_0022B1D0);
            break;
        case 10:
            st = memcard_close(D_0022B1D0);
            break;
        case 11:
            st = (s8)memcard_write(D_0022B1D0, *(void **)(base + 0x97C), *(s32 *)(base + 0x988), &D_0022B1D4, 0);
            break;
        case 12:
            flags = (D_0022B1D8 == 1) ? 2 : 0x202;
            st = memcard_open(D_0022AC80, 0, D_001E8AF0, flags, &D_0022B1D0);
            break;
        case 13:
            st = memcard_close(D_0022B1D0);
            break;
        case 14:
            st = (s8)memcard_write(D_0022B1D0, *(void **)(base + 0x998), 0x3C4, &D_0022B1D4, 0);
            break;
        case 15:
            flags = (D_0022B1D8 == 1) ? 2 : 0x202;
            st = memcard_open(D_0022AC80, 0, D_001E8AD0, flags, &D_0022B1D0);
            break;
        default:
            if (idx < 2) {
                if (idx == 1) {
                    st = memcard_delete(D_0022AC80, 0, D_001E8A10);
                } else {
                    st = memcard_mkdir(D_0022AC80, 0, D_001E8A10);
                }
            } else {
                sprintf((char *)(base + 0x99C), D_001E8A28, D_001E8A10, D_0022ACE0 + idx * 0x40);
                st = memcard_delete(D_0022AC80, 0, (const char *)(base + 0x99C));
            }
            break;
        }
        if (st != 0) {
            D_0022B1D8 = -2;
            D_0022B1D9 = 0xFD;
        }
        break;

    case 3:
        res = 1;
        if (arg0 != 0) {
            res = ui_dialog_prompt(0, 0x96, ui_string_get(0x961), &D_0022AC7D, pad_id);
        }
        if (res == -1) {
            *(u16 *)(base + 0x968) = 1;
        } else if (res == 0) {
            D_0022B1D9 = 0;
            D_0022B1DA = 0;
            D_0022B1DB = 0xF7;
        } else {
            D_0022B1D9 = (memcard_prepare_save_dir() == 0) ? 0xFD : 2;
        }
        break;

    case 4:
        res = 1;
        if (arg0 != 0) {
            res = ui_dialog_prompt(0, 0x96, ui_string_get(0x962), &D_0022AC7D, pad_id);
        }
        if (res == -1) {
            *(u16 *)(base + 0x968) = 1;
        } else if (res == 0) {
            D_0022B1D9 = 0;
            D_0022B1DA = 0;
            D_0022B1DB = 0xF6;
        } else {
            if (memcard_open_save_file() == 0) {
                D_0022B1D8 = -1;
                D_0022B1D9 = 0xFC;
            } else {
                D_0022B1D9 = 1;
            }
        }
        break;

    case 0xF8:
    case 0xF9:
        D_0022B1D9 = 0;
        break;

    case 0xFA:
    case 0xFB:
    case 0xFC:
    case 0xFD:
        D_0022B1D9 = 0;
        *(u16 *)(GP32(0x120C) + 0xC4) = 0x1E;
        break;

    case 0xFE:
        D_0022B1CC = 0;
        break;

    case 0xFF:
        if (memcard_get_rescan_state() != 0) {
            return;
        }
        st = memcard_get_status();
        if (st == 4) {
            D_0022B1D8 = 1;
            if (D_0022B1C0 == 7) {
                s32 s0 = *(s32 *)(base + 0x988);
                s32 s1 = *(s32 *)(base + 0x98C);
                s32 s2 = *(s32 *)(base + 0x990);
                if (memcard_is_save_filename(D_0022AD60) == 0 ||
                    memcard_is_save_filename(D_0022ADA0) == 0 ||
                    memcard_is_save_filename(D_0022ADE0) == 0 ||
                    memcard_is_save_filename(D_0022AE20) == 0 ||
                    memcard_is_save_filename(D_0022AE60) == 0 ||
                    (s2 + s0 + 0x2908 + s1 != D_0022AE50 + D_0022AE10 + D_0022ADD0 + D_0022AD50 + D_0022AD90)) {
                    D_0022B1D8 = -2;
                }
            } else {
                D_0022B1D8 = -2;
            }
            list_buf[0] = D_0022B1C0 - 2;
            if (list_buf[0] >= 0) {
                for (i = 0; i < list_buf[0]; i++) {
                    list_buf[i + 1] = *(s32 *)(D_00228640 + 10000 + i * 0x40);
                }
            }
            *(u32 *)(base + 0x9DC) = (list_buf[0] >= 0) ? memcard_calc_save_clusters(list_buf) : 0;
            if (arg0 == 0 || base[0x978] == 0) {
                D_0022B1D9 = (D_0022B1D8 != 1) ? 0xF8 : 0xF9;
                return;
            }
        } else {
            if (st != 3) {
                return;
            }
            D_0022B1D8 = -1;
            list_buf[0] = D_0022B1C0 - 2;
            if (list_buf[0] >= 0) {
                D_0022B1D8 = -2;
                for (i = 0; i < list_buf[0]; i++) {
                    list_buf[i + 1] = *(s32 *)(D_00228640 + 10000 + i * 0x40);
                }
            }
            *(u32 *)(base + 0x9DC) = (list_buf[0] >= 0) ? memcard_calc_save_clusters(list_buf) : 0;
            if (*(s32 *)(*(s32 *)(base + 0x994) + 0x0C) - 2 < *(s32 *)(GP32(0x120C) + 0x9E0) - *(s32 *)(base + 0x9DC)) {
                D_0022B1D9 = 0xFE;
                return;
            }
            if (arg0 == 0 || base[0x978] == 0) {
                D_0022B1D9 = 0xF8;
                return;
            }
        }
        goto do_save_start;
    }
}
