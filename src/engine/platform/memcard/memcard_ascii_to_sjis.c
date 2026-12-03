/* @orig func_001C4D10 0x001C4D10 */
#include "ps2types.h"

/*
 * Decodes/converts an ASCII character code to a 16-bit value (e.g. font glyph index / shift-JIS)
 * and byte-swaps the 16-bit result before returning.
 */

struct CharacterOffsetTable {
    u16 add_val;
    u16 sub_val;
};

extern struct CharacterOffsetTable D_001ED958[]; /* gp - 0x3d98 */
extern u16 D_001ED970[];                         /* gp - 0x3d80 */

u16 memcard_ascii_to_sjis(u32 c)
{
    u32 ch;
    u32 table_idx;
    u32 mode;
    u16 val;
    u8 bytes[2];
    u8 tmp;

    ch = c & 0xff;
    mode = 0;
    table_idx = 0;

    if (ch >= 0x20 && ch < 0x30) {
        mode = 1;
    } else if (ch >= 0x30 && ch < 0x3a) {
        table_idx = 0;
    } else if (ch >= 0x3a && ch < 0x41) {
        mode = 0xb;
    } else if (ch >= 0x41 && ch < 0x5b) {
        table_idx = 1;
    } else if (ch >= 0x5b && ch < 0x61) {
        mode = 0x25;
    } else if (ch >= 0x61 && ch < 0x7b) {
        table_idx = 2;
    } else if (ch >= 0x7b && ch < 0x7f) {
        mode = 0x3f;
    } else {
        return 0;
    }

    if (mode != 0) {
        val = D_001ED970[(ch - 0x20) - (mode - 1)];
    } else {
        val = (u16)((ch + D_001ED958[table_idx].add_val) - D_001ED958[table_idx].sub_val);
    }

    *(u16 *)bytes = val;
    tmp = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = tmp;

    return *(u16 *)bytes;
}
