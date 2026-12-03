/* @orig func_00173F60 0x00173F60 */
#include "ps2types.h"

/*
 * func_00173F60
 *
 * Controller / input processing function for vehicles or players.
 * Reads digital and analog inputs, computes steering and throttle/brake
 * values, sets state flags, updates input timers/counters, and triggers
 * sound/force feedback events.
 */

/* Callee prototypes */
extern void car_powerup_reset_all(void *obj);
extern s32 ctos_pick_cue(s32 id, s32 param_2);
extern void stream_voice_enqueue(s32 handle, void *obj, s32 param_3);

/* Global variables (GP-relative in original binary) */
extern s32 D_00174000;
extern u32 D_001F22B8; /* gp + 0x0bc8: timer / frame counter */
extern s8  D_001F2145; /* gp + 0x0a55: audio / vibration flag */
extern void *D_001F21C0; /* gp + 0x0ad0: game state pointer */
extern u32 D_001F2328[]; /* gp + 0x0c38: counter array indexed by controller port */
extern u32 D_001F2800[]; /* gp + 0x1110: button mask table */
extern u32 D_001F2804[]; /* gp + 0x1114: button mask table */
extern u32 D_001F2808[]; /* gp + 0x1118: button mask table */
extern u32 D_001F280C[]; /* gp + 0x111c: button mask table */
extern u32 D_001F2810[]; /* gp + 0x1120: button mask table */
extern u32 D_001F2814[]; /* gp + 0x1124: button mask table */
extern u32 D_001F2818[]; /* gp + 0x1128: button mask table */
extern u32 D_001F2828[]; /* gp + 0x1138: button mask table */

void car_process_player_input(void *car, u8 *out, s32 deltaTime)
{
    u8 *inputData;
    u32 buttons;
    u32 prevButtons;
    u8 *subState;
    s32 isAutopilot;
    u32 isResetActive;
    u8 port;
    s32 index;
    s32 rawX;
    s32 absX;
    s32 signX;
    f32 fSteer;
    f32 fThrottle;
    s32 rawY;
    s32 absY;
    s32 signY;
    s32 val;

    *out = 0;
    inputData = *(u8 **)((u8 *)car + 0x158);
    buttons = *(u32 *)(inputData + 0x0c);
    prevButtons = *(u32 *)(inputData + 0x10);

    subState = *(u8 **)((u8 *)car + 0xec);
    if (subState != NULL) {
        *(subState + 0xa14) = 0;
        *(subState + 0xa15) = 0;
        *(subState + 0xa16) = 0;
        *(subState + 0xa17) = 0;
    }

    isAutopilot = 0;
    port = inputData[0];
    index = (port * 12 + port); /* 13 * port */

    if (*(s32 *)((u8 *)car + 0x10c) == 0 && (inputData[3] & 1)) {
        if ((buttons & D_001F2828[index]) != 0) {
            rawX = (s32)inputData[4] - 0x80;
            absX = (rawX ^ (rawX >> 31)) - (rawX >> 31);
            if (absX < 0x30) {
                fSteer = 0.0f;
            } else {
                if (rawX < 0) {
                    signX = -1;
                } else if (rawX > 0) {
                    signX = 1;
                } else {
                    signX = 0;
                }
                fSteer = (f32)(rawX - signX * 0x30) / 79.0f;
            }

            rawY = (s32)(inputData[5] << 1) - 0x80;
            absY = (rawY ^ (rawY >> 31)) - (rawY >> 31);
            if (absY < 0x30) {
                fThrottle = 0.0f;
            } else {
                if (rawY < 0) {
                    signY = -1;
                } else if (rawY > 0) {
                    signY = 1;
                } else {
                    signY = 0;
                }
                fThrottle = (f32)(rawY - signY * 0x30) / 79.0f;
            }

            if (fThrottle > 0.25f) {
                *(s8 *)(subState + 0xa15) = -1;
            } else if (fThrottle < -0.25f) {
                *(s8 *)(subState + 0xa15) = 1;
            }

            if ((buttons & 0x80) == 0) {
                if (fSteer > 0.25f) {
                    *(s8 *)(subState + 0xa14) = 1;
                } else if (fSteer < -0.25f) {
                    *(s8 *)(subState + 0xa14) = -1;
                }
            } else {
                if (fSteer > 0.25f) {
                    *(s8 *)(subState + 0xa16) = 1;
                } else if (fSteer < -0.25f) {
                    *(s8 *)(subState + 0xa16) = -1;
                }
            }

            *(s8 *)(subState + 0xa17) = 1;
        } else {
            u8 rawSteer = inputData[4];
            if (rawSteer >= 0x95) {
                *out |= 1;
                fSteer = (f32)((s32)rawSteer - 0x94) * 0.009345794f;
                *(f32 *)(out + 4) = fSteer * fSteer;
            } else if (rawSteer < 0x6c) {
                fSteer = 1.0f - (f32)rawSteer * 0.009259259f;
                *out |= 1;
                *(f32 *)(out + 4) = -(fSteer * fSteer);
            }
        }
    }

    if (*(s32 *)((u8 *)car + 0x10c) == 0 && (inputData[3] & 2)) {
        u32 rawPedal = (u32)inputData[7] << 1;
        if (rawPedal >= 0xa1) {
            fThrottle = (f32)((s32)rawPedal - 0xa0) * 0.010526316f;
            *out |= 4;
            *(f32 *)(out + 8) = fThrottle * fThrottle;
        } else if (rawPedal < 0x60) {
            fThrottle = 1.0f - (f32)rawPedal * 0.010416667f;
            *out |= 8;
            *(f32 *)(out + 12) = fThrottle * fThrottle;
        }
    }

    if (buttons != 0 && *(s32 *)((u8 *)car + 0x10c) == 0) {
        if ((buttons & D_001F2828[index]) != 0) {
            if (buttons & 0x1000) {
                *(s8 *)(subState + 0xa15) = 1;
            } else if (buttons & 0x4000) {
                *(s8 *)(subState + 0xa15) = -1;
            }

            if ((buttons & 0x80) != 0) {
                if (buttons & 0x8000) {
                    *(s8 *)(subState + 0xa16) = -1;
                } else if (buttons & 0x2000) {
                    *(s8 *)(subState + 0xa16) = 1;
                }
            } else {
                if (buttons & 0x8000) {
                    *(s8 *)(subState + 0xa14) = -1;
                } else if (buttons & 0x2000) {
                    *(s8 *)(subState + 0xa14) = 1;
                }
            }

            *(s8 *)(subState + 0xa17) = 1;
        } else {
            if (buttons & D_001F2808[index]) {
                *out |= 1;
                *(f32 *)(out + 4) = 1.0f;
            } else if (buttons & D_001F2804[index]) {
                *out |= 1;
                *(f32 *)(out + 4) = -1.0f;
            }
        }

        if (buttons & D_001F2814[index]) {
            *out |= 4;
            *(f32 *)(out + 8) = 1.0f;
        } else if (buttons & D_001F2810[index]) {
            *out |= 2;
            *(f32 *)(out + 8) = 1.0f;
        }

        if (buttons & D_001F280C[index]) {
            *out |= 8;
            *(f32 *)(out + 12) = 1.0f;
        }

        if (D_001F22B8 > 0xe10) {
            u32 mask = D_001F2818[index];
            if ((buttons & mask) != 0 && (prevButtons & mask) == 0) {
                s32 cIndex = (s32)port * 23;
                D_001F2328[cIndex]++;
                car_powerup_reset_all(car);
                *out |= 0x10;
                if (D_001F2145 < 0) {
                    s32 snd = ctos_pick_cue(0x36, 0);
                    if (snd >= 0) {
                        stream_voice_enqueue(snd, car, 1);
                    }
                }
            }
        }

        if (*(s32 *)((u8 *)D_001F21C0 + 0x2c) == 0) {
            if ((buttons & D_001F2800[index]) != 0 && (buttons & D_001F2828[index]) == 0) {
                isAutopilot = 1;
            }
        }
    }

    subState = *(u8 **)((u8 *)car + 0xec);
    if (subState == NULL || *(s8 *)(subState + 0xa17) == 0) {
        if (*(s32 *)(subState + 0xa18) != 0) {
            *(s32 *)(subState + 0xa18) = 0;
        }
    } else {
        if (*(u8 *)(subState + 0x6b0) != 0) {
            *(s32 *)(subState + 0xa18) += deltaTime;
        } else if (*(s8 *)(subState + 0xa14) == 0 && *(s8 *)(subState + 0xa15) == 0) {
            *(s32 *)(subState + 0xa18) += deltaTime;
        }
    }

    if (isAutopilot) {
        u32 *flags = (u32 *)(*(u8 **)((u8 *)car + 0xec) + 0x9f4);
        if ((*flags & 0x20000000) == 0) {
            *flags |= 0x20000000;
        }
    } else {
        u32 *flags = (u32 *)(*(u8 **)((u8 *)car + 0xec) + 0x9f4);
        if ((*flags & 0x20000000) != 0) {
            *flags &= ~0x20000000;
        }
    }
}
