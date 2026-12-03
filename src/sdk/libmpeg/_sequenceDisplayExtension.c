/* @orig func_00108820 0x00108820 */
#include "ps2types.h"

/*
 * func_00108820 (_sequenceDisplayExtension)
 *
 * Initializes display extension sequence data by querying func_001054A8
 * with various ID arguments and storing the returned handles/values into
 * a contiguous table of global variables (0x001DB75C - 0x001DB774).
 */

extern s32 _nextBit(s32 arg0);

extern s32 D_001DB75C;
extern s32 D_001DB760;
extern s32 D_001DB764;
extern s32 D_001DB768;
extern s32 D_001DB76C;
extern s32 D_001DB770;
extern s32 D_001DB774;

void _sequenceDisplayExtension(void) {
    s32 val;

    D_001DB75C = _nextBit(3);
    val = _nextBit(1);
    D_001DB760 = val;

    if (val != 0) {
        D_001DB764 = _nextBit(8);
        D_001DB768 = _nextBit(8);
        D_001DB76C = _nextBit(8);
    }

    D_001DB770 = _nextBit(14);
    _nextBit(1);
    D_001DB774 = _nextBit(14);
}
