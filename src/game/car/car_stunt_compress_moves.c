/* @orig func_00137490 0x00137490 */
#include "ps2types.h"

extern void util_mem_copy(u8 *dst, u8 *src, s32 len);

/*
 * Compresses/encodes byte sequences from an internal buffer at offset 0xaac.
 * Consecutive matching bytes are replaced with encoded tokens (e.g. 0-5 -> 6-11),
 * writing output to a temporary stack buffer, then copying back via func_00120330.
 */
void car_stunt_compress_moves(u8 *obj) {
    u8 buffer[48];
    s8 out_len = 0;
    s32 i = 1;

    while (i < (s32)(s8)obj[0xadc]) {
        u8 b2 = obj[0xaac + i];
        u8 b1 = obj[0xaab + i];

        if (b2 == b1) {
            u8 code;
            switch (b1) {
                case 0:
                    code = 6;
                    break;
                case 1:
                    code = 7;
                    break;
                case 2:
                    code = 8;
                    break;
                case 3:
                    code = 9;
                    break;
                case 4:
                    code = 10;
                    break;
                case 5:
                    code = 11;
                    break;
                default:
                    code = 7;
                    break;
            }
            buffer[out_len++] = code;
            i += 2;
            if (i == (s32)(s8)obj[0xadc]) {
                buffer[out_len++] = obj[0xaab + i];
            }
        } else {
            buffer[out_len++] = b1;
            i += 1;
            if (i == (s32)(s8)obj[0xadc]) {
                buffer[out_len++] = b2;
            }
        }
    }

    util_mem_copy(&obj[0xaac], buffer, out_len);
    obj[0xadc] = (u8)out_len;
}
