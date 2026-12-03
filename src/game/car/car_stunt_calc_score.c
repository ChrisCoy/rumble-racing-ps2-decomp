/* @orig func_00137600 0x00137600 */
#include "ps2types.h"

extern void car_stunt_compress_moves(u8 *obj); /* func_00137490 */

/*
 * Calculates a score / bonus based on a sequence of byte codes stored at offset 0xaac.
 * Loops while index < count (from offset 0xadc).
 */
s32 car_stunt_calc_score(u8 *param_1) {
    s32 total_score = 0;
    s32 multiplier = 0;
    s32 index = 0;
    s32 is_different;
    s8 count;

    count = *(s8 *)(param_1 + 0xadc);
    if (count != 0) {
        car_stunt_compress_moves(param_1);

        u8 code = *(param_1 + 0xaac);
        count = *(s8 *)(param_1 + 0xadc);
        is_different = 0;

        do {
            s32 base_val;

            index++;
            switch (code) {
                case 0:
                case 1:
                    multiplier += 3;
                    base_val = 250;
                    break;
                case 2:
                    multiplier += 3;
                    base_val = 1000;
                    break;
                case 3:
                    multiplier += 3;
                    base_val = 1250;
                    break;
                case 4:
                    multiplier += 3;
                    base_val = 2000;
                    break;
                case 5:
                    multiplier += 3;
                    base_val = 2500;
                    break;
                case 6:
                case 7:
                    multiplier += 4;
                    base_val = 500;
                    break;
                case 8:
                    multiplier += 4;
                    base_val = 2000;
                    break;
                case 9:
                    multiplier += 4;
                    base_val = 2500;
                    break;
                case 10:
                    multiplier += 4;
                    base_val = 4000;
                    break;
                case 11:
                    multiplier += 4;
                    base_val = 5000;
                    break;
                default:
                    base_val = 0;
                    break;
            }

            if (is_different) {
                base_val *= 2;
            }

            s32 product = base_val * multiplier;
            total_score += product / 4;

            if (index < count) {
                code = *(param_1 + index + 0xaac);
                u8 prev_code = *(param_1 + index + 0xaab);
                is_different = (code != prev_code) ? 1 : 0;
            }
        } while (index < count);
    }

    return total_score;
}
