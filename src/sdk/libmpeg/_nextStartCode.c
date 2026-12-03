/* @orig func_00105610 0x00105610 */
#include "ps2types.h"

extern void _waitIpuIdle(void);
extern s32 _peepBit(s32);
extern void _flushBuf(s32);

/*
 * func_00105610 (_nextStartCode)
 *
 * Flushes or aligns the IPU bitstream until a start code is reached:
 * 1. Calls func_00104F48 to initialize/update bitstream state.
 * 2. Reads the IPU bit position (REG_IPU_BP at 0x10002020), calculates bit alignment: (-bp) & 7.
 *    If non-zero, advances by that amount via func_00105390.
 * 3. In a loop, checks the next 24 bits (0x18) via func_00105258 until it matches 1 (0x000001 prefix),
 *    skipping 8 bits each time via func_00105390(8).
 */
void _nextStartCode(void) {
    u32 align;

    _waitIpuIdle();

    align = (-(*(volatile u32 *)0x10002020 & 7)) & 7;
    if (align != 0) {
        _flushBuf(align);
    }

    while (_peepBit(0x18) != 1) {
        _flushBuf(8);
    }
}
