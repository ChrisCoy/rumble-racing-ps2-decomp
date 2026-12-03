/* @orig func_001C4C80 0x001C4C80 */
#include "ps2types.h"

extern u32 D_0024541C; /* memory card rescan state */

/* Requests a memory card slot rescan (sets D_0024541C = 2). */
void memcard_request_rescan(void) {
    D_0024541C = 2;
}
