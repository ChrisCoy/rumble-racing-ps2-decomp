/* @orig func_00113110 0x00113110 */
#include "ps2types.h"

/*
 * Callee declarations
 * Address 0x201fc040 is likely a memory buffer (e.g. scratchpad or memory card / password buffer).
 * func_0011B058 behaves like strlen().
 * func_001195E0 behaves like memcpy() / strncpy().
 */
extern u32 strlen(const char *str);
extern void *memcpy(void *dest, const void *src, u32 count);

/*
 * mceStorePwd
 *
 * Copies a string from buffer 0x201fc040 into the destination buffer (param_1),
 * up to a maximum length of 0x3ff characters, and null-terminates the result.
 */
void mceStorePwd(char *dest) {
    if (dest != NULL) {
        const char *src = (const char *)0x201fc040;
        u32 len;

        if (strlen(src) >= 0x400) {
            len = 0x3ff;
        } else {
            len = strlen(src);
        }

        memcpy(dest, src, len);
        dest[len] = '\0';
    }
}
