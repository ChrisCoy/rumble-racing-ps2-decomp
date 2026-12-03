/* @orig func_0011AC00 0x0011AC00 */
#include "ps2types.h"

extern void _close_r(u32 arg0, s16 arg1);

/*
 * func_0011AC00
 * Calls func_00116678 with fields from the passed-in structure:
 * field at offset 0x54 (32-bit word) and signed 16-bit halfword at offset 0x0E.
 */
void libc_sclose(u8 *ptr)
{
    s16 val1 = *(s16 *)(ptr + 0x0e);
    u32 val0 = *(u32 *)(ptr + 0x54);
    _close_r(val0, val1);
}
