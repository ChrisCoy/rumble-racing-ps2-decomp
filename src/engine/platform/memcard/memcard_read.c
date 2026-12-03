/* @orig func_001C4220 0x001C4220 */
#include "ps2types.h"

/*
 * func_001C4220
 *
 * Checks subsystem status via func_001C3FB0 and parameter a1 validation.
 * On success (status == 0), stores parameters into a global request structure
 * at 0x00245434 and invokes func_001C3070. On error, records error status to
 * 0x00245434 / 0x00245435.
 */

extern u32 memcard_check_ready(void);
extern void memcard_poll(void);

extern u8 D_00245434;
extern u8 D_00245435;
extern u8 D_00245438;
extern u32 D_00245444;
extern s32 D_00245448;
extern u32 D_0024544C;
extern u32 *D_00245450;

u32 memcard_read(u32 a0, s32 a1, u32 a2, u32 *a3)
{
    u32 status;
    s32 check;

    status = memcard_check_ready();

    if ((u8)status == 0) {
        check = a1 & 0x3F;
        if (a1 < 0 && check != 0) {
            check -= 0x40;
        }

        if (check != 0) {
            status = 0x15;
        }
    }

    if ((u8)status == 0) {
        D_00245434 = 1;
        D_00245438 = 5;
        D_00245444 = a0;
        D_00245448 = a1;
        D_0024544C = a2;
        D_00245450 = a3;

        if (a3 != NULL) {
            *a3 = 0;
        }

        memcard_poll();
    } else {
        D_00245434 = 3;
        D_00245435 = (u8)status;
    }

    return status;
}
