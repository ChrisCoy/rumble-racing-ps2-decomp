/* @orig func_001042B0 0x001042B0 */
#include "ps2types.h"

/*
 * External functions and globals
 */
extern void _nextStartCode(void);
extern s32 _peepBit(s32 arg0);
extern void _flushBuf(s32 arg0);
extern s32 _sliceB(void);
extern s32 _mbAddressIncrement(void);
extern void _Error1(const char *fmt, ...);
extern void _Error(const char *fmt, ...);

/* Addresses:
 * 0x001e0000 - 0x48f8 = 0x001db708
 * 0x001e0000 - 0x48d8 = 0x001db728
 * 0x001e0000 - 0x47c4 = 0x001db83c
 * 0x001e0000 + 0x5fc8 = 0x001e5fc8
 * 0x001e0000 + 0x5ff0 = 0x001e5ff0
 */
extern s32 D_001DB708;
extern s32 D_001DB728;
extern s32 D_001DB83C;
extern char D_001E5FC8[];
extern char D_001E5FF0[];

/*
 * func_001042B0 (_sliceA0)
 *
 * Initializes slice tracking / allocation state: validates slot token ID,
 * checks for collision/error state, calculates slice coordinate offset,
 * updates slice bounds, sets active flag, and clears an 8-word output buffer.
 */
s32 _sliceA0(s32 arg0, s32 *out_offset, s32 *out_count, u32 *out_buffer) {
    s32 val;
    s32 vpos_ext;
    s32 count;

    D_001DB708 = 0;
    _nextStartCode();

    val = _peepBit(0x20);
    if ((u32)(val - 0x101) >= 0xaf) {
        _Error1(D_001E5FC8, val);
        return 2;
    }

    _flushBuf(0x20);
    vpos_ext = _sliceB();          /* slice_vertical_position_extension (s2, set in the jal delay slot) */
    count = _mbAddressIncrement();             /* macroblock_address_increment */
    *out_count = count;

    if (D_001DB708 != 0) {
        _Error(D_001E5FF0);
        return 1;
    }

    /* mult $v0,$v1,$a1 (R5900 3-operand mult: product replaces val&0xff in $v0), then + count - 1 */
    *out_offset = (((vpos_ext << 7) + (val & 0xff) - 1) * D_001DB728) + count - 1;
    *out_count = 1;
    D_001DB83C = 1;

    out_buffer[2] = 0;
    out_buffer[5] = 0;
    out_buffer[4] = 0;
    out_buffer[1] = 0;
    out_buffer[0] = 0;
    out_buffer[7] = 0;
    out_buffer[6] = 0;
    out_buffer[3] = 0;

    return 0;
}
