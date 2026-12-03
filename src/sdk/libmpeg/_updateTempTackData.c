/* @orig func_00105BF8 0x00105BF8 */
#include "ps2types.h"

/*
 * Addresses calculated from lui 0x1e (0x001e0000) with sign-extended 16-bit offsets:
 *   -0x4884 -> 0x001db77c
 *   -0x4888 -> 0x001db778
 *   -0x4a88 -> 0x001db578
 *   -0x4a8c -> 0x001db574
 *   -0x4ac8 -> 0x001db538
 *   -0x4ac0 -> 0x001db540
 *   -0x47c8 -> 0x001db838
 *   -0x4ac4 -> 0x001db53c
 */

extern s32 D_001DB77C;
extern s32 D_001DB778;
extern s32 D_001DB578;
extern s32 D_001DB574;
extern s32 D_001DB538;
extern s32 D_001DB540;
extern s32 D_001DB838;
extern s32 D_001DB53C;

/*
 * func_00105BF8 (_updateTempTackData)
 * Updates temporary tachometer/track data based on state transitions and wrap-around.
 */
void _updateTempTackData(void) {
    s32 curVal;
    s32 prevVal;
    s32 total;

    if (D_001DB77C != 3) {
        curVal = D_001DB778;
        prevVal = D_001DB578;
        if (curVal != prevVal) {
            if (D_001DB574 != 0) {
                D_001DB574 = 0;
                D_001DB538 += 0x400;
            }
            if (curVal < prevVal) {
                if (D_001DB540 == 0) {
                    D_001DB574 = 1;
                }
            }
            D_001DB540 = 0;
            D_001DB578 = D_001DB778;
        }
    }

    total = D_001DB538 + D_001DB778;
    D_001DB838 = total;

    if (D_001DB574 != 0) {
        if (D_001DB578 >= D_001DB778) {
            D_001DB838 = total + 0x400;
        }
    }

    if (D_001DB53C < D_001DB838) {
        D_001DB53C = D_001DB838;
    }
}
