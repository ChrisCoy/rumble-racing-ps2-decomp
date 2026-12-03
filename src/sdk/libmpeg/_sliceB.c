/* @orig func_00105678 0x00105678 */
#include "ps2types.h"

/*
 * func_00105678 (_sliceB)
 *
 * Initializes slice B state by querying func_001054A8(5) into D_001DB840,
 * and checking func_001054A8(1). If non-zero, sets D_001DBEC0 to func_001054A8(1),
 * runs func_00105390(7) and func_00105BC0(); otherwise clears D_001DBEC0.
 * Always returns 0.
 */

extern s32 D_001DB840;
extern s32 D_001DBEC0;

extern s32 _nextBit(s32);
extern void _flushBuf(s32);
extern void _extrainfo(void);

s32 _sliceB(void) {
    D_001DB840 = _nextBit(5);
    if (_nextBit(1) != 0) {
        D_001DBEC0 = _nextBit(1);
        _flushBuf(7);
        _extrainfo();
    } else {
        D_001DBEC0 = 0;
    }
    return 0;
}
