/* @orig func_001ACC30 0x001ACC30 */
#include "ps2types.h"

/*
 * func_001ACC30: Updates telemetry / racer state records into a global table.
 * Translates racer dynamic variables, vehicle parameters, and control states.
 */

extern u8 D_00000A80;
extern u32 D_00001AE4;
extern s32 D_00000B80;
extern void *D_00000B90[];
extern u8 D_002400D4[];
extern u8 D_002400C0[];
extern s8 D_00000A81[];
extern u8 D_00000A82[];
extern u16 D_FFFFB724[];
extern u16 D_FFFFB726;
extern s32 D_00001AD8;

extern u8 cam_director_is_car_visible_copy(s8, void *);

void audio_update_car_engines(void) {
    s32 i;
    s32 racerIdx;
    u8 *racerSlot;
    u8 *car;
    u8 *spec;
    s8 trackState;
    f32 sum1;
    f32 sum2;

    if (D_00000A80 == 0) {
        return;
    }

    D_002400D4[D_00001AE4 * 0xCC0] = 1;

    for (i = 0; i < D_00000B80; i++) {
        car = (u8 *)D_00000B90[i];
        spec = *(u8 **)(car + 0xA8);
        racerIdx = (s32)*(u8 *)(car + 0x137);

        racerSlot = &D_002400C0[D_00001AE4 * 0xCC0 + (racerIdx << 6) + 0xA40];

        racerSlot[0] = 1;

        *(s32 *)(racerSlot + 0x04) = (s32)(*(f32 *)(*(u8 **)(spec + 0x0C) + 0xD0) * 4096.0f);
        *(s32 *)(racerSlot + 0x08) = (s32)(*(f32 *)(*(u8 **)(spec + 0x0C) + 0xD4) * 4096.0f);
        *(s32 *)(racerSlot + 0x0C) = (s32)(*(f32 *)(*(u8 **)(spec + 0x0C) + 0xD8) * 4096.0f);
        *(s16 *)(racerSlot + 0x10) = (s16)((s32)(*(f32 *)(car + 0xD8) * 4096.0f) >> 8);
        racerSlot[0x02] = *(u8 *)(spec + 0x150);
        *(s32 *)(racerSlot + 0x14) = (s32)((*(f32 *)(spec + 0x144) / 60.0f) * 256.0f);

        if (*(f32 *)(spec + 0x170) == 0.0f) {
            racerSlot[0x03] = 0;
        } else {
            racerSlot[0x03] = 1;
        }

        trackState = *(s8 *)((u8 *)D_00000A81 + (racerIdx << 3));
        if (trackState == -1) {
            racerSlot[0x01] = 0;
        } else {
            racerSlot[0x01] = cam_director_is_car_visible_copy(trackState, spec);
        }

        sum1 = *(f32 *)(spec + 0x6C0) + *(f32 *)(spec + 0x6C4) + *(f32 *)(spec + 0x6C8) + *(f32 *)(spec + 0x6CC);
        racerSlot[0x20] = (s8)(s32)(sum1 * 64.0f);

        sum2 = *(f32 *)(spec + 0x6D0) + *(f32 *)(spec + 0x6D4) + *(f32 *)(spec + 0x6D8) + *(f32 *)(spec + 0x6DC);
        racerSlot[0x2A] = (s8)(s32)(sum2 * 128.0f);

        racerSlot[0x2B] = (s8)(s32)(*(f32 *)(spec + 0x6AC) * 255.0f);

        if (*(u8 *)(spec + 0x6B0) == 0) {
            racerSlot[0x21] = 0xFF;
        } else {
            u8 *node = **(u8 ***)(*(u8 **)(spec + 0x10) + 0x0C);
            if (node == NULL) {
                racerSlot[0x21] = 0;
            } else {
                racerSlot[0x21] = *(u8 *)(node + 0x0B);
            }
        }

        *(s32 *)(racerSlot + 0x24) = (s32)(*(f32 *)(*(u8 **)(spec + 0x0C) + 0x168) * 4096.0f);

        if (trackState < 0) {
            *(s16 *)(racerSlot + 0x12) = 0;
        } else {
            *(s16 *)(racerSlot + 0x12) = D_FFFFB724[trackState];
            *(s32 *)(racerSlot + 0x18) = (s32)(*(f32 *)(spec + 0xA0C) * 4096.0f);
            *(s32 *)(racerSlot + 0x1C) = (s32)(*(f32 *)(*(u8 **)(spec + 0x0C) + 0x150) * 4096.0f);
        }

        if (D_00001AD8 == 0) {
            u8 typeVal;
            u8 *targetCar;

            racerSlot[0x22] = 1;
            *(u16 *)(racerSlot + 0x28) = *(u16 *)(car + 0xC0);
            *(s32 *)(racerSlot + 0x2C) = *(s32 *)(car + 0xB0);

            *(s32 *)(racerSlot + 0x30) = (s32)((*(f32 *)(*(u8 **)(spec + 0x7C) + 0x04) / 60.0f) * 256.0f);
            *(s32 *)(racerSlot + 0x34) = (s32)((*(f32 *)(*(u8 **)(spec + 0x7C) + 0x08) / 60.0f) * 256.0f);

            targetCar = *(u8 **)(spec + 0xA08);
            typeVal = *(u8 *)((u8 *)D_00000A82 + ((s32)*(u8 *)(targetCar + 0x137) << 3));
            if (typeVal == 0x1F || typeVal == 0x22) {
                racerSlot[0x23] = 1;
            } else {
                racerSlot[0x23] = 0;
            }
        } else {
            racerSlot[0x22] = 0;
        }

        racerSlot[0x3C] = 0;
        *(s32 *)(racerSlot + 0x38) = *(s32 *)(spec + 0x9F4);

        if (*(f32 *)(spec + 0x918) == 0.0f) {
            *(u32 *)(racerSlot + 0x38) &= ~0x80000;
            racerSlot[0x3D] = 0xFF;
        } else {
            *(u32 *)(racerSlot + 0x38) |= 0x80000;
            racerSlot[0x3D] = *(u8 *)(*(u8 **)(spec + 0x10) + 0xA3);
        }
    }

    D_FFFFB726 = 0;
    D_FFFFB724[0] = 0;
    D_00001AD8 = 1;
}
