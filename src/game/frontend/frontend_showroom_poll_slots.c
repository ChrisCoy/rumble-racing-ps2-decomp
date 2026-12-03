/* @orig func_001A64B0 0x001A64B0 */
#include "ps2types.h"

/* Forward declarations */
extern s32 race_voice_trigger_slot(s32 id, s32 param_2); /* func_00164BB0 */
extern void audio_play_ui_sfx(s32 arg0, s32 arg1); /* func_001AB7D0 */
extern void frontend_showroom_set_slot(s32 arg0, s32 arg1); /* func_001C5BF0 */

extern u8 D_001F2B2C;
extern u8 D_001ECC30;
extern u8 *D_001F28FC;
extern u8 D_001F2B2E;
extern u8 D_001F30D0;
extern s32 D_001F22B4;

/**
 * func_001A64B0
 *
 * Updates or resets state timers, modes, and properties related to
 * car/racer slots and channels.
 */
void frontend_showroom_poll_slots(s32 reset) {
    D_001F2B2C = 1;

    if (reset == 0) {
        s32 i;
        s32 offset;

        D_001ECC30 = (D_001F28FC[7] != 0);

        for (i = 0, offset = 0; i < 3; i++, offset += 0x14) {
            if (D_001F28FC[offset + 0x730] == 2 && D_001F28FC[offset + 0x72E] == 0) {
                break;
            }
        }

        if (i == 3 && D_001F2B2E == 0) {
            for (i = 0, offset = 0; i < 3; i++, offset += 0x14) {
                if (D_001F28FC[offset + 0x730] == 1 && D_001F28FC[offset + 0x72E] == 0) {
                    s32 j;
                    s32 clr_off;

                    for (j = 0, clr_off = 0; j <= 0; j += 2, clr_off += 0x28) {
                        D_001F28FC[clr_off + 0x72F] = 0;
                        D_001F28FC[clr_off + 0x743] = 0;
                    }

                    for (; j < 3; j++) {
                        D_001F28FC[j * 0x14 + 0x72F] = 0;
                    }

                    D_001F2B2E = 1;
                    D_001F30D0 = (u8)i;
                    D_001F28FC[i * 0x14 + 0x730] = 2;

                    {
                        u8 idx0 = D_001F28FC[i * 0x14 + 0x731];
                        u8 idx1 = D_001F28FC[i * 0x14 + 0x732];
                        s16 val = *(s16 *)(D_001F28FC + (idx0 * 0x12) + (idx1 * 6) + 0x4A4);

                        if (race_voice_trigger_slot(val, 0) == 0) {
                            D_001F28FC[i * 0x14 + 0x730] = 1;
                            D_001F2B2E = 0;
                        }
                    }
                    break;
                }
            }
        }

        if (D_001F28FC[7] != 0) {
            D_001F2B2E = 0;
        }

        {
            s32 ch;
            s32 byte_idx = 0;
            s32 word_idx = 0;

            for (ch = 0; ch < 2; ch++, byte_idx += 1, word_idx += 4) {
                f32 rate;
                s32 *val_ptr;
                s32 val;
                s8 flag;

                if ((s8)D_001F28FC[byte_idx + 0x79E] <= 0) {
                    rate = -1.5f; /* 0xBFC00000 */
                } else {
                    rate = 0.2399999946f; /* 0x3E75C28F */
                }

                val_ptr = (s32 *)(D_001F28FC + word_idx + 0x7A0);
                val = (s32)((f32)*val_ptr - (f32)(D_001F22B4 * 28) * rate);
                if (val < 0) {
                    val = 0;
                } else if (val >= 15001) {
                    val = 15000;
                }
                *val_ptr = val;

                flag = (s8)D_001F28FC[byte_idx + 0x790];
                if (flag != 0) {
                    s32 *timer_ptr = (s32 *)(D_001F28FC + word_idx + 0x794);

                    if (flag <= 0 || *timer_ptr != 15000) {
                        if (flag < 0 && *timer_ptr == 0) {
                            audio_play_ui_sfx(0x53, -1LL);
                        }
                    }

                    if (flag <= 0) {
                        rate = -2.0f; /* 0xC0000000 */
                    } else {
                        rate = 0.2399999946f; /* 0x3E75C28F */
                    }

                    val = (s32)((f32)*timer_ptr - (f32)(D_001F22B4 * 28) * rate);
                    *timer_ptr = val;

                    if (val < 0) {
                        *timer_ptr = 0;
                        D_001F28FC[byte_idx + 0x790] = 0;
                    } else if (val >= 15001) {
                        *timer_ptr = 15000;
                        if ((s8)D_001F28FC[byte_idx + 0x790] == -2) {
                            D_001F28FC[byte_idx + 0x790] = 1;
                        } else {
                            D_001F28FC[byte_idx + 0x790] = 0;
                        }
                    }
                }
            }
        }
    } else {
        s32 i;
        s32 offset;

        for (i = 0, offset = 0; i < 3; i++, offset += 0x14) {
            frontend_showroom_set_slot(i, 1);
            D_001F28FC[offset + 0x730] = 0;
            D_001F28FC[offset + 0x72E] = 0;
            D_001F28FC[offset + 0x72D] = 0;
            D_001F28FC[offset + 0x72C] = 0;
        }

        D_001F28FC[i * 0x14 + 0x72E] = 0;

        {
            s32 ch;
            s32 byte_idx = 0;
            s32 word_idx = 0;

            for (ch = 0; ch < 2; ch++, byte_idx += 1, word_idx += 4) {
                *(s32 *)(D_001F28FC + word_idx + 0x794) = 15000;
                D_001F28FC[byte_idx + 0x790] = 0;
                D_001F28FC[byte_idx + 0x79C] = 1;
                D_001F28FC[byte_idx + 0x79E] = 1;
                *(s32 *)(D_001F28FC + word_idx + 0x7A0) = 0;
                *(s32 *)(D_001F28FC + word_idx + 0x780) = 0;
            }
        }
    }

    D_001F2B2C = 0;
}
