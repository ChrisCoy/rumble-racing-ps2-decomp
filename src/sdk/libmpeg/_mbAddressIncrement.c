/* @orig func_00104078 0x00104078 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 _ipuVdec(s32);
extern u32 _peepBit(s32);
extern void _flushBuf(s32);
extern void _Error1(const char *, u32);

/*
 * Global variables referenced
 * 0x001e0000 - 0x4150 = 0x001dbeb0
 * 0x001e0000 - 0x48f8 = 0x001db708
 * 0x001e0000 + 0x5f70 = 0x001e5f70
 */
extern s32 D_001DBEB0;
extern s32 D_001DB708;
extern char D_001E5F70[];

/*
 * func_00104078: _mbAddressIncrement
 * Reads tokens/characters in a loop, handling escape / special sequence values:
 * - 0x22: continues loop
 * - 0x23: adds 0x21 to sum and continues loop
 * - 0: checks state; if invalid triggers func_00107EF0, sets D_001DB708 = 1 and returns 1;
 *      otherwise invokes func_00105390(0xb) and continues loop
 * - other values: adds value to sum and breaks loop, returning sum
 */
s32 _mbAddressIncrement(void) {
    s32 total = 0;

    while (1) {
        u32 val = _ipuVdec(0);

        if (val == 0x22) {
            continue;
        }

        if (val < 0x23) {
            if (val == 0) {
                u32 res = _peepBit(0xb);
                if (D_001DBEB0 == 0 || res != 0xf) {
                    _Error1(D_001E5F70, 0);
                    D_001DB708 = 1;
                    return 1;
                }
                _flushBuf(0xb);
                continue;
            }
        } else if (val == 0x23) {
            total += 0x21;
            continue;
        }

        total += (s32)val;
        break;
    }

    return total;
}
