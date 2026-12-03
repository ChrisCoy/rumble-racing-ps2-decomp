/* @orig func_001C3FB0 0x001C3FB0 */
#include "ps2types.h"
#include "engine/platform/memcard.h"

extern s32 D_000034A8; /* memcard initialized flag ($gp+0x34A8) */
extern u8  D_00245434; /* memcard status */

/* Returns 0 if the memcard subsystem is initialized and idle, or error code 1/5/6 otherwise. */
s32 memcard_check_ready(void) {
    if (D_000034A8 != 1) {
        return 1;
    }
    if (D_00245434 == MC_STATUS_QUEUED) {
        return 5;
    }
    if (D_00245434 == MC_STATUS_IN_FLIGHT) {
        return 6;
    }
    return 0;
}
