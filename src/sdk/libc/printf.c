/* @orig func_0011A8C8 0x0011A8C8 */
#include "ps2types.h"

/*
 * Callee: vfprintf / format print helper (func_0011B450).
 * Global: stdout / file pointer container at 0x001DC34C (0x001E0000 - 0x3CB4 = 0x001DC34C).
 */
extern s32 vfprintf(void *stream, const char *fmt, void *ap);
extern void *_impure_ptr;

/*
 * func_0011A8C8: printf
 *
 * Formatted print to standard output.
 * Saves variadic register arguments to stack (MIPS va_list setup),
 * sets up stdout stream reference, and calls func_0011B450(stream, fmt, ap).
 */
s32 printf(const char *fmt, ...)
{
    __builtin_va_list ap;
    void *stdout_ptr = _impure_ptr;
    void *stream = *(void **)((u8 *)stdout_ptr + 8);

    *(void **)((u8 *)stream + 0x54) = stdout_ptr;

    __builtin_va_start(ap, fmt);
    s32 ret = vfprintf(stream, fmt, ap);
    __builtin_va_end(ap);

    return ret;
}
