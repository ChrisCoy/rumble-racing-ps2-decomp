/* @orig func_001A4A30 0x001A4A30 */
#include "ps2types.h"

struct StringEntry {
    u8 *str;
    u8 unk04[0x18];
};
extern struct StringEntry D_FFFF9574[];

/**
 * ui_string_resolve - UI strings may be references: a string whose first byte is 0xDE stands for the string at index
 * str[1] of the 0x1C-byte-entry table at D_FFFF9574 (gp-relative); anything else is returned unchanged. 4 callers.
 * @orig func_001A4A30
 */
u8 *ui_string_resolve(u8 *str) {
    if (str[0] == 0xDE) {
        str = D_FFFF9574[str[1]].str;
    }
    return str;
}
