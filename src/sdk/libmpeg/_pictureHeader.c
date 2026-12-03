/* @orig func_00105810 0x00105810 */
#include "ps2types.h"

/*
 * Reads fields from an MPEG/picture header using a bitstream reader (func_001054A8),
 * storing values into global state at 0x001DB778..0x001DB790, followed by header processing.
 */

extern u32 _nextBit(s32 bits);
extern void _extrainfo(void);
extern void _extensionAndUserData(void);
extern void _updateTempTackData(void);

extern u32 D_001DB778;
extern u32 D_001DB77C;
extern u32 D_001DB780;
extern u32 D_001DB784;
extern u32 D_001DB788;
extern u32 D_001DB78C;
extern u32 D_001DB790;

void _pictureHeader(void) {
    D_001DB778 = _nextBit(10);
    D_001DB77C = _nextBit(3);
    D_001DB780 = _nextBit(16);

    if ((u32)(D_001DB77C - 2) < 2) {
        D_001DB784 = _nextBit(1);
        D_001DB788 = _nextBit(3);
    }

    if (D_001DB77C == 3) {
        D_001DB78C = _nextBit(1);
        D_001DB790 = _nextBit(3);
    }

    _extrainfo();
    _extensionAndUserData();
    _updateTempTackData();
}
