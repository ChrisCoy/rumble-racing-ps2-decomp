/* @orig func_00105BC0 0x00105BC0 */
#include "ps2types.h"

extern s32 _nextBit(s32 arg0);
extern void _flushBuf(s32 arg0);

/*
 * func_00105BC0 (_extrainfo)
 * Loops calling func_001054A8(1) and func_00105390(8) as long as func_001054A8 returns non-zero.
 */
void _extrainfo(void) {
    while (_nextBit(1) != 0) {
        _flushBuf(8);
    }
}
