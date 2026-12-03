/* @orig func_001C3010 0x001C3010 */
#include "ps2types.h"

extern s32 D_001F4B98; /* memcard subsystem initialized flag */
extern s32 D_00245410; /* memcard async op in flight */
extern void sceMcSync(s32 mode, s32 cmd, void *result);

/* Waits for any in-flight memory card operation to complete and marks the subsystem inactive. */
void memcard_shutdown(void) {
    u8 result[4];
    if (D_001F4B98 == 1) {
        if (D_00245410 != 0) {
            sceMcSync(0, 0, result);
        }
        D_001F4B98 = 0;
    }
}
