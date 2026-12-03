/* @orig func_001C42F0 0x001C42F0 */
#include "ps2types.h"

/*
 * Decoded instructions note:
 * 0x001C42F4: 7fbf0010 -> sd $ra, 0x10($sp) (misdisassembled in header)
 * 0x001C42FC: 7fb00000 -> sd $s0, 0x00($sp)
 * 0x001C4300: 70408628 -> mfhi1 / mflo / or move $s0, $v0
 * 0x001C4390: 72001628 -> mf... / or move
 * 0x001C43AC: 7bbf0010 -> ld $ra, 0x10($sp)
 * 0x001C43B0: 7bb00000 -> ld $s0, 0x00($sp)
 *
 * Parameters passed in $a0, $a1, $a2, $a3, and 5th argument in $t0.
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
extern u32 D_00245C74;

/*
 * func_001C42F0:
 * Checks state via func_001C3FB0 and parameter a1.
 * If valid/idle (status == 0), stores parameters into the global control block
 * at 0x00245434+ and calls func_001C3070 to initiate processing.
 * Otherwise, records an error code (3) and the status byte.
 */
u32 memcard_write(u32 a0, s32 a1, u32 a2, u32 *a3, u32 t0) {
    u32 status;
    s32 rem;

    status = memcard_check_ready() & 0xFF;

    if (status == 0) {
        rem = a1 & 0x3F;
        if (a1 < 0 && rem != 0) {
            rem -= 0x40;
        }
        if (rem != 0) {
            status = 0x15;
        }
    }

    if ((status & 0xFF) == 0) {
        D_00245434 = 1;
        D_00245438 = 6;
        D_00245444 = a0;
        D_00245448 = a1;
        D_0024544C = a2;
        D_00245C74 = t0;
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
