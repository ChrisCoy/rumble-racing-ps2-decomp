/* @orig func_001B3CD0 0x001B3CD0 */
#include "ps2types.h"

/* Unknown callees */
extern void race_sync_player_status_bytes(void);
extern void audio_play_ui_sfx(s32 arg0, s32 arg1);
extern void audio_stop_ui_sfx(void);
extern void audio_set_output_mode(s32 arg0);
extern s32  audio_get_output_mode(void);
extern void audio_set_ch1_volume(s32 arg0);
extern s32  audio_get_ch1_volume(void);
extern void audio_set_ch2_volume(s32 arg0);
extern s32  audio_get_ch2_volume(void);
extern void audio_set_ch4_volume(s32 arg0);
extern s32  audio_get_ch4_volume(void);
extern void audio_set_ch5_volume(s32 arg0);
extern s32  audio_get_ch5_volume(void);
extern void hud_pause_draw_options(void *player_ctrl, s32 max_menu_items);

/* Globals */
extern s8 D_00228887;     /* cRam00228887: lui 0x23, -0x7779 */
extern s8 D_001F2140;     /* gp[0x0a50] */
extern s8 D_001F2141;     /* gp[0x0a51] */
extern s8 D_001F2142;     /* gp[0x0a52] */
extern s8 D_001F2143;     /* gp[0x0a53] */
extern s8 D_001F2144;     /* gp[0x0a54] */
extern s8 D_001F2145;     /* gp[0x0a55] */
extern u8 D_001F21B2;     /* gp[0x0ac2] */
extern u8 D_001F21B3;     /* gp[0x0ac3] */
extern u8 D_001F21B4;     /* gp[0x0ac4] */
extern void *D_001F21C0;  /* gp[0x0ad0] */
extern u8 D_001F21E4;     /* gp[0x0af4] */
extern void *D_001F22A0[];/* gp[0x0bb0] */

/* Jump table at 0x001E9470: lui 0x1f, addiu -0x6b90 */
extern void *D_001E9470[];

/*
 * func_001B3CD0:
 * Handles options menu navigation and input processing (buttons/dpad for
 * menu selection, cycling settings, and playing sound effects).
 */
void hud_pause_update_options(void)
{
    s32 max_items;
    s32 i;
    u8 *player_ctrl;
    u8 *ctrl_sub;
    u32 btn_held;
    u32 btn_pressed;
    s32 play_nav_sound;
    s32 stop_sound;
    s32 delta;
    s32 sound_id;
    s32 sound_type;
    s32 val;

    if (D_001F2144 < 0) {
        return;
    }

    if (D_001F2144 == 1) {
        max_items = 7;
    } else {
        max_items = 6;
        if (D_00228887 != 0) {
            max_items--;
        }
        if (*(s32 *)((u8 *)D_001F21C0 + 0x2c) == 0) {
            max_items--;
        }
        if (D_00228887 == 0 && D_001F2143 == 3 && D_001F2142 != 0 && D_001F21B2 != 0) {
            D_001F2142 = 0;
        }
    }

    player_ctrl = NULL;
    for (i = 0; i < 2; i++) {
        if (D_001F2145 == i && D_001F22A0[i] != NULL) {
            player_ctrl = (u8 *)D_001F22A0[i];
            break;
        }
    }

    hud_pause_draw_options(player_ctrl, max_items);

    if (player_ctrl != NULL) {
        ctrl_sub = *(u8 **)(player_ctrl + 0x158);
        u8 *active_sub = *(u8 **)((u8 *)D_001F22A0[i] + 0x158);
        btn_held = *(u32 *)(active_sub + 0xc);
        btn_pressed = *(u32 *)(active_sub + 0x10);
    }

    play_nav_sound = 0;
    stop_sound = 0;

    if (D_001F21B2 != 0 || player_ctrl == NULL || D_001F2140 != 0) {
        goto finish;
    }

    if (D_001F2144 == 0) {
        if ((btn_held & 0x8000) != 0 && (btn_pressed & 0x8000) == 0) {
            play_nav_sound = 1;
        }
        if ((btn_held & 0x2000) != 0 && (btn_pressed & 0x2000) == 0) {
            play_nav_sound = 2;
        }
        if (D_001F2143 == max_items - 1 && D_001F2142 == 0 && play_nav_sound != 0) {
            play_nav_sound = 1;
        }
    }

    /* Up / D-pad Up */
    if ((btn_held & 0x1000) != 0) {
        if ((btn_pressed & 0x1000) == 0) {
            play_nav_sound = 1;
            stop_sound = 1;
            D_001F2143--;
            if (D_001F2143 < 0) {
                D_001F2143 = max_items - 1;
            }
            D_001F2142 = 0;
            goto finish;
        }
    }

    /* Down / D-pad Down */
    if ((btn_held & 0x4000) != 0) {
        if ((btn_pressed & 0x4000) == 0) {
            play_nav_sound = 1;
            stop_sound = 1;
            D_001F2143++;
            if (D_001F2143 >= max_items) {
                D_001F2143 = 0;
            }
            D_001F2142 = 0;
            goto finish;
        }
    }

    /* Cross button (0x40) */
    if ((btn_held & 0x40) != 0) {
        if ((btn_pressed & 0x40) == 0) {
            if (D_001F2144 == 0) {
                play_nav_sound = 1;
                if (D_001F2143 == max_items - 1) {
                    if (D_001F2142 == 2) {
                        D_001F21E4 = (*(s32 *)((u8 *)D_001F21C0 + 0x2c) == 0) ? 5 : 0xb;
                    } else if (D_001F2142 == 1) {
                        D_001F2142 = 0;
                    } else if (D_001F2142 == 0) {
                        D_001F2142 = 1;
                    }
                    goto finish;
                }

                if (D_001F2143 == 4) {
                    if (D_001F2142 == 2) {
                        D_001F21B4 = 1;
                        D_001F21E4 = 5;
                    } else if (D_001F2142 == 1) {
                        D_001F2142 = 0;
                    } else if (D_001F2142 == 0) {
                        D_001F2142 = 1;
                    }
                    goto finish;
                }

                if (D_001F2143 == 3) {
                    if (D_001F2142 == 2) {
                        if (D_00228887 != 0) {
                            D_001F21B4 = 1;
                            D_001F21E4 = 5;
                        } else {
                            D_001F21B3 = 1;
                            D_001F21E4 = 5;
                        }
                    } else if (D_001F2142 == 1) {
                        D_001F2142 = 0;
                    } else if (D_001F2142 == 0) {
                        D_001F2142 = 1;
                    }
                    goto finish;
                }

                if (D_001F2143 == 2) {
                    play_nav_sound = 0;
                    goto finish;
                }

                if (D_001F2143 == 1) {
                    D_001F2144 = 1;
                    D_001F2143 = 0;
                    goto finish;
                }

                if (D_001F2143 == 0) {
                    D_001F2140 = 1;
                    goto finish;
                }

                goto finish;
            }

            if (D_001F2144 == 1) {
                if ((u32)D_001F2143 < 7) {
                    if (D_001F2143 == 6) {
                        play_nav_sound = 1;
                        stop_sound = 1;
                        D_001F2144 = 0;
                        D_001F2143 = 0;
                    } else {
                        play_nav_sound = 0;
                    }
                }
                goto finish;
            }
        }
    }

    /* Triangle (0x10) or Start/Circle (0x800) */
    if (((btn_held & 0x10) != 0 && (btn_pressed & 0x10) == 0) ||
        ((btn_held & 0x800) != 0 && (btn_pressed & 0x800) == 0)) {
        play_nav_sound = 1;
        if ((btn_held & 0x800) != 0) {
            D_001F2140 = 1;
            goto finish;
        }
        if (D_001F2144 == 1) {
            stop_sound = 1;
            D_001F2144 = 0;
            D_001F2143 = 0;
            goto finish;
        }
        D_001F2140 = 1;
        goto finish;
    }

    /* Continuous Left / Right held (Audio Options volume sliders) */
    if ((btn_held & 0x2000) != 0 && (btn_pressed & 0x2000) != 0) {
        delta = 2;
    } else if ((btn_held & 0x8000) != 0 && (btn_pressed & 0x8000) != 0) {
        delta = -2;
    } else {
        delta = 0;
    }

    if (delta != 0) {
        if (D_001F2144 != 1) {
            goto finish;
        }

        sound_id = -1;
        switch (D_001F2143) {
        case 0:
            sound_type = 1;
            audio_set_ch1_volume(audio_get_ch1_volume() + delta);
            sound_id = 0x120;
            break;
        case 1:
            sound_type = 5;
            audio_set_ch5_volume(audio_get_ch5_volume() + delta);
            sound_id = 0x120;
            break;
        case 2:
            sound_type = 2;
            audio_set_ch2_volume(audio_get_ch2_volume() + delta);
            sound_id = 0x120;
            break;
        case 3:
            sound_type = 4;
            audio_set_ch4_volume(audio_get_ch4_volume() + delta);
            sound_id = 0x120;
            break;
        default:
            break;
        }

        if (sound_id != -1 && D_001F2141 == -1) {
            audio_play_ui_sfx((s16)sound_id, (s8)sound_type);
            D_001F2141 = 1;
        }
        goto finish;
    }

    if ((btn_held & 0x2000) != 0 && (btn_pressed & 0x2000) == 0) {
        delta = 1;
    } else if ((btn_held & 0x8000) != 0 && (btn_pressed & 0x8000) == 0) {
        delta = -1;
    } else {
        goto finish;
    }

    if (D_001F2144 == 1) {
        if (D_001F2143 == 5) {
            val = audio_get_output_mode() + delta;
            if (val > 2) {
                val = 2;
            } else if (val < 0) {
                val = 0;
            }
            audio_set_output_mode(val);
            play_nav_sound = 1;
        } else if (D_001F2143 == 4) {
            s32 *pSetting = (s32 *)((u8 *)D_001F21C0 + 0x34);
            val = *pSetting + delta;
            if (val > 2) {
                val = -1;
            } else if (val < -1) {
                val = 2;
            }
            *pSetting = val;
            play_nav_sound = 1;
        }
    } else if (D_001F2144 == 0) {
        play_nav_sound = 1;
        if (D_001F2143 == 2) {
            val = (s32)ctrl_sub[1] + delta;
            if (val < 0) {
                val = 0;
            } else if (val > 2) {
                val = 2;
            }
            ctrl_sub[1] = (u8)val;
            race_sync_player_status_bytes();
        } else if (D_001F2142 > 0) {
            D_001F2142 = 3 - D_001F2142;
        } else {
            play_nav_sound = 0;
        }
    }

finish:
    if (play_nav_sound != 0 && player_ctrl != NULL) {
        audio_play_ui_sfx(0x22, -1);
    }
    if (stop_sound != 0 && D_001F2141 != -1) {
        audio_stop_ui_sfx();
        D_001F2141 = -1;
    }
    if (D_001F2140 != 0) {
        D_001F2140 = 0;
        D_001F2144 = -1;
    }
}
