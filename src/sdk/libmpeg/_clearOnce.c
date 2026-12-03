/* @orig func_00107DC0 0x00107DC0 */
#include "ps2types.h"

struct ClearOnceState {
    u8 *unk000;
    u8 *unk004;
    u8 pad008[0x138];
    u8 *unk140;
    u8 *unk144;
    u8 pad148[0x138];
    s32 unk280;
};

extern void _ipuSetMPEG1(s32 mpeg1);
extern u8 *D_001DB5D8;
extern struct ClearOnceState D_001DBBF8;

/* Initializes clear-once buffer pointers and resets state. */
void _clearOnce(void) {
    u8 *base;

    _ipuSetMPEG1(1);
    base = D_001DB5D8;
    D_001DBBF8.unk000 = base;
    D_001DBBF8.unk280 = 0;
    D_001DBBF8.unk004 = base + 0x1800;
    D_001DBBF8.unk140 = base + 0x1B00;
    D_001DBBF8.unk144 = base + 0x3300;
}
