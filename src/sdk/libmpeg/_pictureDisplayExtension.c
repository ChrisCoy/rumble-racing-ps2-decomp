/* @orig func_00105E70 0x00105E70 */
#include "ps2types.h"

/* Extern declarations */
extern u32 _nextBit(u32);

extern s32 D_001DB748;
extern s32 D_001DB7AC;
extern s32 D_001DB7B0;
extern s32 D_001DB7C0;
extern u32 D_001DB7E8[];
extern u32 D_001DB7F8[];

/*
 * func_00105E70 (_pictureDisplayExtension)
 *
 * Configures display extension parameters based on video/display mode state globals,
 * then reads values in a loop into D_001DB7E8 and D_001DB7F8 arrays.
 */
void _pictureDisplayExtension(void) {
    s32 count;
    s32 i;

    if (D_001DB748 != 0) {
        if (D_001DB7C0 != 0) {
            count = D_001DB7B0 ? 3 : 2;
        } else {
            count = 1;
        }
    } else {
        if (D_001DB7AC == 3) {
            count = D_001DB7C0 ? 3 : 2;
        } else {
            count = 1;
        }
    }

    if (count > 0) {
        for (i = 0; i < count; i++) {
            /* asm: the store in the delay slot of the second call saves the FIRST call's v0 (0x10) */
            D_001DB7E8[i] = _nextBit(0x10);
            _nextBit(1);
            D_001DB7F8[i] = _nextBit(0x10);
            _nextBit(1);
        }
    }
}
