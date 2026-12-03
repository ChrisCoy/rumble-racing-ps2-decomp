/* @orig func_001C46F0 0x001C46F0 */
#include "ps2types.h"

/*
 * func_001C46F0:
 * Checks state via func_001C3EF0 and buffer availability via func_0011B058.
 * If checks pass, populates global command/state buffers at 0x00245434+ and
 * dispatches via func_0011AF44 and func_001C3070.
 * Otherwise, records error status (code 3 and error detail) at 0x00245434.
 */

extern u32 memcard_validate_port_slot(s32 param_1, s32 param_2); /* func_001C3EF0 */
extern u32 strlen(u64); /* func_0011B058 */
extern void strcpy(void *, u64); /* func_0011AF44 */
extern void memcard_poll(void); /* func_001C3070 */

extern u8 D_00245434;
extern u8 D_00245435;
extern u8 D_00245438;
extern u32 D_0024543C;
extern u32 D_00245440;
extern u8 D_00245454[];
extern u32 D_00245C54;
extern u32 D_00245C58;
extern u32 D_00245C5C;
extern u32 *D_00245C80;

u32 memcard_get_dir(u32 arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4, u32 arg5, u32 *arg6) {
    u32 status;

    status = memcard_validate_port_slot((s32)arg0, (s32)arg1);
    if ((u8)status == 0) {
        if (strlen(arg2) >= 0x400) {
            status = 7;
        }
    }

    if ((u8)status == 0) {
        D_00245434 = 1;
        D_00245438 = 10;
        D_0024543C = arg0;
        D_00245440 = arg1;
        strcpy(D_00245454, arg2);
        D_00245C58 = arg5;
        D_00245C54 = arg4;
        D_00245C5C = (u8)arg3;
        D_00245C80 = arg6;
        if (arg6 != NULL) {
            *arg6 = 0;
        }
        memcard_poll();
    } else {
        D_00245434 = 3;
        D_00245435 = (u8)status;
    }

    return status;
}
