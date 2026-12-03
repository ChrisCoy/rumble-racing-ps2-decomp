/* @orig func_001AD080 0x001AD080 */
#include "ps2types.h"

/* Forward declarations */
extern s32 D_001F28FC;
extern s32 D_001F31CC;
extern s32 D_001F31D0;
extern s32 D_001F31D4;
extern s32 D_001F31C8;
extern u8 D_001F36C2;
extern u8 D_001F2172[];
extern u8 D_001EAC8A[];

/*
 * func_001AD080 - Updates per-vehicle/entity telemetry/state slots in the global array.
 * Converts positions, velocities, damage, and audio/object states into fixed-point
 * and status bytes.
 */
void audio_update_car_telemetry(void)
{
    s32 stackPos[3];
    s32 *pStackPos;
    s32 **vList;
    s32 i;
    u8 numVehicles;
    u8 *slot;

    vList = (s32 **)(D_001F28FC + 0x780);

    /* 0x4a7a0000 as float is 4096000.0f, cvt.w.s gives 0x003e8000 (4096000) */
    stackPos[0] = (s32)4096000.0f;
    stackPos[1] = (s32)4096000.0f;
    stackPos[2] = (s32)4096000.0f;

    pStackPos = NULL;

    if (D_001F31CC == 0) {
        if (D_001F31D0 == 0) {
            return;
        }
        D_001F31D0 = 0;
        pStackPos = stackPos;
    } else {
        if (D_001F36C2 == 1) {
            if (*vList == NULL) {
                return;
            }
        }
        if (D_001F36C2 == 2) {
            if (*vList == NULL) {
                return;
            }
            if (vList[1] == NULL) {
                return;
            }
        }
        D_001F31D0 = 1;
    }

    *(u8 *)(0x2400D4 + D_001F31D4 * 0xCC0) = 1;

    numVehicles = D_001F36C2;
    for (i = 0; i < (s32)numVehicles; i++) {
        slot = (u8 *)(0x2400C0 + D_001F31D4 * 0xCC0 + i * 0x40 + 0xA40);
        slot[0] = 1;

        if (pStackPos != NULL) {
            *(s32 *)&slot[4] = pStackPos[0];
            *(s32 *)&slot[8] = pStackPos[1];
            *(s32 *)&slot[0xC] = pStackPos[2];
            *(s16 *)&slot[0x10] = 0;
            slot[2] = 0;
            *(s32 *)&slot[0x14] = 0;
            slot[3] = 0;
            slot[1] = 0;
            *(s16 *)&slot[0x12] = 0;
            *(s32 *)&slot[0x18] = 0;
            *(s32 *)&slot[0x1C] = 0;
            slot[0x20] = 0;
            slot[0x2A] = 0;
            slot[0x2B] = 0;
            slot[0x21] = (u8)-1;
            *(s32 *)&slot[0x24] = 0;
            *(s32 *)&slot[0x38] = 0;
        } else {
            s32 *veh = vList[i];
            s32 *posPtr = (s32 *)veh[3]; /* offset 0xC */

            *(s32 *)&slot[4] = (s32)(*(f32 *)((u8 *)posPtr + 0xD0) * 4096.0f);
            *(s32 *)&slot[8] = (s32)(*(f32 *)((u8 *)posPtr + 0xD4) * 4096.0f);
            *(s32 *)&slot[0xC] = (s32)(*(f32 *)((u8 *)posPtr + 0xD8) * 4096.0f);
            *(s16 *)&slot[0x10] = 0;
            slot[2] = *(u8 *)((u8 *)veh + 0x150);
            *(s32 *)&slot[0x14] = (s32)((*(f32 *)((u8 *)veh + 0x144) / 60.0f) * 256.0f);
            slot[3] = (*(f32 *)((u8 *)veh + 0x170) == 0.0f) ? 0 : 1;
            slot[1] = 0;
            *(s16 *)&slot[0x12] = 0;
            *(s32 *)&slot[0x18] = 0;
            *(s32 *)&slot[0x1C] = 0;

            slot[0x20] = (s8)(s32)((*(f32 *)((u8 *)veh + 0x6C0) +
                                    *(f32 *)((u8 *)veh + 0x6C4) +
                                    *(f32 *)((u8 *)veh + 0x6C8) +
                                    *(f32 *)((u8 *)veh + 0x6CC)) * 64.0f);

            slot[0x2A] = (s8)(s32)((*(f32 *)((u8 *)veh + 0x6D0) +
                                    *(f32 *)((u8 *)veh + 0x6D4) +
                                    *(f32 *)((u8 *)veh + 0x6D8) +
                                    *(f32 *)((u8 *)veh + 0x6DC)) * 128.0f);

            slot[0x2B] = (s8)(s32)(*(f32 *)((u8 *)veh + 0x6AC) * 255.0f);

            if (*(u8 *)((u8 *)veh + 0x6B0) == 0) {
                slot[0x21] = (u8)-1;
            } else {
                s32 *pSub = (s32 *)veh[4]; /* 0x10 */
                pSub = (s32 *)pSub[3];    /* 0xC */
                if (pSub[0] != 0) {
                    slot[0x21] = *(u8 *)((u8 *)pSub[0] + 0xB);
                } else {
                    slot[0x21] = 0;
                }
            }

            *(s32 *)&slot[0x24] = 0;
            *(s32 *)&slot[0x38] = *(s32 *)((u8 *)vList[i] + 0x9F4);
        }

        if (D_001F31C8 == 0) {
            s32 *veh = vList[i];
            s32 *subObj = (s32 *)veh[0x282]; /* 0xA08 */
            u16 index = (u16)(*(s16 *)((u8 *)subObj + 0xC0) - 10000);
            u8 lutVal = D_001F2172[index * 8];
            s32 *subVel;
            u8 val137;

            slot[0x22] = 1;
            slot[0x3C] = D_001EAC8A[lutVal * 28];

            subVel = (s32 *)veh[0x1F]; /* 0x7C */
            *(s32 *)&slot[0x30] = (s32)((*(f32 *)((u8 *)subVel + 4) / 60.0f) * 256.0f);
            *(s32 *)&slot[0x34] = (s32)((*(f32 *)((u8 *)subVel + 8) / 60.0f) * 256.0f);

            val137 = *(u8 *)((u8 *)subObj + 0x137);
            lutVal = D_001F2172[val137 * 8];

            if (lutVal == 0x1F || lutVal == 0x22) {
                slot[0x23] = 1;
            } else {
                slot[0x23] = 0;
            }
        } else {
            slot[0x22] = 0;
            slot[0x3C] = 0;
        }
    }

    D_001F31C8 = 1;
}
