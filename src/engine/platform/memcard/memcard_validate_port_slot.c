/* @orig func_001C3EF0 0x001C3EF0 */
#include "ps2types.h"

extern u32 memcard_check_ready(void);
extern u8 D_00245C89[]; /* card-present flag per 20-byte slot descriptor */

/* Validates that the memcard subsystem is idle and (port in 0..1, slot == 0) has a card present. */
u32 memcard_validate_port_slot(s32 port, s32 slot) {
    u32 res = memcard_check_ready();
    if ((res & 0xFF) == 0) {
        if (port < 0 || port > 1) {
            return 2;
        }
        if (slot < 0 || slot > 0) {
            return 3;
        }
        if (D_00245C89[port * 20 + slot * 20] == 0) {
            return 4;
        }
        return 0;
    }
    return res;
}
