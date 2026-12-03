/* @orig func_0017F3D0 0x0017F3D0 */
#include "ps2types.h"

/* Callee declarations */
extern u32 math_rand_next_b(void);

/*
 * Evaluates state flags and returns an action/mode code based on
 * a 4-bit mode field from func_00127E70 and byte offset 0xF0 of the object.
 */
u32 car_powerup_roll_random(u8 *obj) {
    s8 flag = (s8)obj[0xf0];
    u32 status = math_rand_next_b();
    u32 mode = status & 0xf;
    u32 code;

    switch (mode) {
        case 0:
            if (flag > 0) {
                code = 9;
            } else {
                code = mode;
            }
            break;

        case 1:
        case 5:
        case 6:
            code = mode;
            break;

        case 2:
            if (flag == 0) {
                code = 0;
            } else {
                code = 10;
            }
            break;

        case 3:
        case 4:
            if (flag != 0) {
                code = 6;
            } else {
                if ((status & 0x300) == 0x300) {
                    code = 6;
                } else {
                    code = 0;
                }
            }
            break;

        case 7:
            if (flag > 0) {
                code = 1;
            } else {
                code = mode;
            }
            break;

        case 8:
            if (flag == 0) {
                code = 10;
            } else {
                code = mode;
            }
            break;

        case 9:
        case 10:
            code = mode;
            break;

        case 11:
            if (flag != 0) {
                code = 9;
            } else {
                code = 7;
            }
            break;

        default:
            code = 6;
            break;
    }

    if (*(u32 *)(obj + 0x120) & 0x100) {
        if (code == 7) {
            code = 10;
        } else if (code == 0) {
            code = 6;
        }
    }

    return code;
}
