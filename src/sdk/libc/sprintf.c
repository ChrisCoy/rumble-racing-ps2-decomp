/* @orig func_0011AA40 0x0011AA40 */
#include "ps2types.h"

/*
 * sprintf (0x0011AA40)
 * Formats a string into a buffer using a va_list-like argument structure
 * and an internal stream/FILE-like structure on the stack.
 */

extern void vfprintf(void *stream, const char *format, void *args);
extern void *_impure_ptr;

void sprintf(char *str, const char *format, ...) {
    u8 stream[0x60];
    va_list args;

    va_start(args, format);

    *(u16 *)&stream[0x0C] = 0x208;
    *(char **)&stream[0x10] = str;
    *(u32 *)&stream[0x14] = 0x7FFFFFFF;
    *(void **)&stream[0x54] = _impure_ptr;
    *(char **)&stream[0x00] = str;
    *(u32 *)&stream[0x08] = 0x7FFFFFFF;

    vfprintf(stream, format, args);

    **(char **)&stream[0x00] = '\0';

    va_end(args);
}
