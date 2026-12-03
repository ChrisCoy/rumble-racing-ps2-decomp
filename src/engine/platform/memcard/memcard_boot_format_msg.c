/* @orig func_001678B0 0x001678B0 */
#include "ps2types.h"

/*
 * func_001678B0: String interpolation / formatting routine.
 * Scans src string for "$1" and "$2" format placeholders, formats arg1/arg2
 * into a temporary stack buffer using func_0011AA40 (sprintf), and copies
 * the result into the output destination buffer dst.
 */

extern s32 sprintf(char *dst, const char *fmt, ...);
extern u32 strlen(const char *str);

void memcard_boot_format_msg(const char *src, char *dst, u32 arg1, u32 arg2)
{
    char temp[16];
    u32 src_len;
    u32 src_idx;
    u32 dst_idx;

    src_len = strlen(src);
    dst[0] = '\0';
    dst_idx = 0;
    src_idx = 0;

    while (src_idx < src_len) {
        char ch = src[src_idx];

        if (ch == '$') {
            src_idx++;
            ch = src[src_idx];
            if (ch == '1') {
                sprintf(temp, (const char *)0x001E83FC, arg1);
            } else if (ch == '2') {
                sprintf(temp, (const char *)0x001E83FC, arg2);
            } else {
                src_idx++;
                continue;
            }

            {
                u32 k = 0;
                char *p_temp = temp;
                while (k < strlen(temp)) {
                    dst[dst_idx] = *p_temp;
                    dst_idx++;
                    p_temp++;
                    k++;
                    dst[dst_idx] = '\0';
                }
            }
        } else {
            dst[dst_idx] = ch;
            dst_idx++;
            dst[dst_idx] = '\0';
        }

        src_idx++;
    }
}
