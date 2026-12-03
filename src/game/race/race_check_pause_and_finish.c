/* @orig func_00165C80 0x00165C80 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 scePadGetState(s32 port, s32 slot); /* func_0010EC70 */
extern s32 pad_get_buttons(s32); /* func_00123110 */
extern void pad_stop_all_vibration(void); /* func_00123370 */
extern void race_finalize_standings(void); /* func_0017BB00 */
extern void audio_play_ui_sfx(s32 id, s32 arg); /* func_001AB7D0 */
extern void audio_set_pause(s32); /* func_001ABF60 */
extern void audio_reset_all(void); /* func_001ABFA0 */
extern void replay_finalize_streams(void); /* func_001C7BE0 */

/*
 * Forward declarations of global variables located relative to $gp or absolute memory.
 * Addresses correspond to offsets from the small data section / symbols.
 */
extern s32 D_001F20BC;
extern u8  D_001F2130;
extern u8  D_001F2131;
extern s32 D_001F2134;
extern u32 D_001F2138[];
extern u8  D_001F2140;
extern u8  D_001F2141;
extern u8  D_001F2142;
extern u8  D_001F2143;
extern s8  D_001F2144;
extern s8  D_001F2145;
extern u8  D_001F2170;
extern s32 D_001F21D0;
extern s32 D_001F21DC;
extern void *D_001F21C0;
extern u8  D_001F21E4;
extern u8  D_001F21B1;
extern u8  D_001F21B2;
extern u8  D_001F21B3;
extern u8  D_001F21B4;
extern void *D_001F22A0[];
extern s32 D_001F22A8;
extern s32 D_001F22AC;
extern s32 D_001F22B0;
extern s32 D_001F22B4;
extern s32 D_001F22B8;
extern u8  D_001F2800[];

struct EntityInner {
    u8 id;
    u8 pad[3];
    u32 unk4;
    u32 unk8;
    u32 flags0C;
    u32 flags10;
    u32 flags14;
};

struct Entity {
    u8 pad[0x158];
    struct EntityInner *inner;
};

struct Struct228640 {
    u8 pad0[4];
    u8 byte4;
    u8 pad5[3];
    u32 word8;
    u32 wordC;
    u8 pad10[8];
};

struct Ad0Struct {
    u8 pad0[0x20];
    s32 field20;
    u8 pad24[8];
    s32 field2C;
};

/*
 * func_00165C80:
 * State update / transition logic for game entities or input controllers.
 */
void race_check_pause_and_finish(void)
{
    s32 i;
    struct Ad0Struct *ad0;

    if (D_001F2145 < 0 || D_001F2144 >= 0 || D_001F21B2 != 0 || D_001F21B1 != 0 || D_001F2134 >= 72000) {
        if (D_001F21E4 == 4 && D_001F21DC > 0) {
            /* countdown running */
            D_001F21DC -= D_001F22B4;
            if (D_001F21DC <= 0) {
                D_001F21DC = -1;
                if (D_001F21D0 == 0) {
                    D_001F21E4 = 11;
                } else {
                    pad_stop_all_vibration();
                    D_001F21E4 = 13;
                    D_001F2130 = 0;
                    D_001F2131 = 1;
                }
            }
        } else if (D_001F21E4 != 13) {
            if (D_001F2145 < 0) {
                D_001F22A8 += D_001F22B4;
                if (D_001F22A8 > 0x1627e0) {
                    race_finalize_standings();
                    D_001F21E4 = 5;
                }
            }
        }

        for (i = 0; i < D_001F21D0; i++) {
            if (scePadGetState(i, 0) == 0) {
                D_001F21B2 |= (u8)(1 << i);
                if (D_001F2145 < 0 && D_001F21E4 != 13) {
                    goto trigger_switch;
                }
            } else {
                D_001F21B2 &= (u8)~(1 << i);
            }
        }

        if (D_001F21E4 == 4 && D_001F2145 < 0) {
            if (D_001F21D0 == 0) {
                if (pad_get_buttons(0) != 0 || pad_get_buttons(1) != 0) {
                    audio_play_ui_sfx(0x22, -1);
                    D_001F21E4 = 5;
                }
            } else {
                for (i = 0; i < D_001F21D0; i++) {
                    struct Entity *ent = (struct Entity *)D_001F22A0[i];
                    if (ent != NULL) {
                        struct EntityInner *inner = ent->inner;
                        if ((inner->flags0C & 0x800) && !(inner->flags10 & 0x800)) {
                            goto trigger_switch;
                        }
                    }
                }
            }
        }
    } else {
        D_001F2145 = -1;
        D_001F22B8 = D_001F22B0;
        D_001F22B4 = D_001F22AC;
        audio_set_pause(1);

        for (i = 0; i < D_001F21D0; i++) {
            struct Entity *ent = (struct Entity *)D_001F22A0[i];
            if (ent != NULL) {
                struct EntityInner *inner = ent->inner;
                u32 idx = inner->id;
                u32 tableVal = *(u32 *)(&D_001F2800[0x2c + idx * 52]);
                inner->flags0C = D_001F2138[i] | tableVal | 0x800;
                inner->flags14 |= tableVal | 0x800;
            }
        }
    }

finalize:
    ad0 = (struct Ad0Struct *)D_001F21C0;
    if (ad0->field2C == 0) {
        D_001F20BC = ad0->field20;
    } else {
        ad0->field20 = D_001F20BC;
    }

    if (D_001F21B3 != 0) {
        struct Struct228640 *arr = (struct Struct228640 *)0x00228640;
        for (i = 0; i < (s32)(u32)D_001F2170; i++) {
            ((struct Ad0Struct *)D_001F21C0)->field2C = 0;
            arr[i].wordC = 0;
            arr[i].byte4 = 0;
            arr[i].word8 = 0;
        }
    }

    if (D_001F21B4 != 0) {
        if (((struct Ad0Struct *)D_001F21C0)->field2C == 0) {
            replay_finalize_streams();
        }
        ((struct Ad0Struct *)D_001F21C0)->field2C = 1;
        D_001F21B3 = 1;
    }
    return;

trigger_switch:
    pad_stop_all_vibration();
    audio_reset_all();

    {
        struct Entity *ent = (struct Entity *)D_001F22A0[i];
        D_001F2145 = (s8)ent->inner->id;
    }
    D_001F2141 = 0xff;
    D_001F2144 = 0;
    D_001F2143 = 0;
    D_001F2142 = 0;
    D_001F2140 = 0;

    for (i = 0; i < D_001F21D0; i++) {
        struct Entity *ent = (struct Entity *)D_001F22A0[i];
        if (ent != NULL) {
            D_001F2138[i] = ent->inner->flags0C;
        }
    }

    D_001F22B0 = D_001F22B8;
    D_001F22AC = D_001F22B4;

    if (D_001F21B2 == 0) {
        audio_play_ui_sfx(0x22, -1);
    }
    goto finalize;
}
