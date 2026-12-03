/* @orig func_0010E410 0x0010E410 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void sceSifInitRpc(void); /* func_0010BD60 */
extern s32 sceSifExitRpc(void); /* func_0010BF20 */
extern s32 sceSifResetIop(const char *command, s32 mode); /* func_0010E270 */
extern void printf(const char *format, const char *arg); /* func_0011A8C8 */

/*
 * String/data symbols
 */
extern const char D_001E6560[];
extern const char D_001E6570[];

/*
 * func_0010E410 (sceSifRebootIop)
 *
 * Checks if the length of the IOP reboot argument string plus 0xB (length of prefix)
 * is within the 80-byte buffer limit (< 0x51 = 81 bytes including null terminator).
 * If valid, stops SIF/DMA services, concatenates the prefix and argument string
 * into a local buffer on stack, and initiates the IOP reboot via func_0010E270.
 * Otherwise, prints an error message and returns 0.
 */
s32 sceSifRebootIop(const char *arg)
{
    char buffer[80];
    const char *prefix;
    char *dst;
    s32 len;

    if (*arg == '\0') {
        len = 11;
    } else {
        const char *p = arg;
        do {
            p++;
        } while (*p != '\0');
        len = (s32)(p - (arg - 11));
    }

    if ((u32)len < 0x51) {
        sceSifInitRpc();
        sceSifExitRpc();

        prefix = D_001E6560;
        dst = buffer;
        while (*prefix != '\0') {
            *dst++ = *prefix++;
        }

        while (*arg != '\0') {
            *dst++ = *arg++;
        }

        *dst = '\0';
        return sceSifResetIop(buffer, 0);
    }

    printf(D_001E6570, arg);
    return 0;
}
