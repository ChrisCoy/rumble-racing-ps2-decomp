/* @orig func_00107608 0x00107608 */
#include "ps2types.h"

struct SceMpegRefBuff {
    u8 pad[0x28];
    u32 unk28;
};

extern struct SceMpegRefBuff *D_001DB600;
extern struct SceMpegRefBuff *D_001DB60C;
extern struct SceMpegRefBuff *D_001DB618;
extern struct SceMpegRefBuff *D_001DB604;
extern struct SceMpegRefBuff *D_001DB610;
extern struct SceMpegRefBuff *D_001DB61C;

/*
 * func_00107608 (sceMpegClearRefBuff)
 * Clears offset 0x28 of MPEG reference buffers if they are non-NULL.
 */
s32 sceMpegClearRefBuff(void) {
    if (D_001DB600 != NULL) {
        D_001DB600->unk28 = 0;
    }
    if (D_001DB60C != NULL) {
        D_001DB60C->unk28 = 0;
    }
    if (D_001DB618 != NULL) {
        D_001DB618->unk28 = 0;
    }
    if (D_001DB604 != NULL) {
        D_001DB604->unk28 = 0;
    }
    if (D_001DB610 != NULL) {
        D_001DB610->unk28 = 0;
    }
    if (D_001DB61C != NULL) {
        D_001DB61C->unk28 = 0;
    }
    return 1;
}
