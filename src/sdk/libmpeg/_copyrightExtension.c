/* @orig func_00105F60 0x00105F60 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern u32 _nextBit(s32 arg0);

/*
 * Global variables at addresses:
 * 0x001DB804 (0x001E0000 - 0x47FC)
 * 0x001DB808 (0x001E0000 - 0x47F8)
 * 0x001DB80C (0x001E0000 - 0x47F4)
 * 0x001DB810 (0x001E0000 - 0x47F0)
 * 0x001DB814 (0x001E0000 - 0x47EC)
 * 0x001DB818 (0x001E0000 - 0x47E8)
 */
extern u32 D_001DB804;
extern u32 D_001DB808;
extern u32 D_001DB80C;
extern u32 D_001DB810;
extern u32 D_001DB814;
extern u32 D_001DB818;

/*
 * func_00105F60 (_copyrightExtension)
 *
 * Sequentially calls func_001054A8 with predefined parameters,
 * saving select return values into global configuration/state variables.
 */
void _copyrightExtension(void) {
    D_001DB804 = _nextBit(1);
    D_001DB808 = _nextBit(8);
    D_001DB80C = _nextBit(1);
    _nextBit(7);
    _nextBit(1);
    D_001DB810 = _nextBit(20);
    _nextBit(1);
    D_001DB814 = _nextBit(22);
    _nextBit(1);
    D_001DB818 = _nextBit(22);
}
