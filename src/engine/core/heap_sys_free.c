/* @orig func_001202D0 0x001202D0 */
#include "ps2types.h"

/*
 * Callee declarations & global variables
 */
extern void libc_free(void *ptr);
extern s32 g_heap_sys_bytes_used;

/*
 * heap_sys_free - Free/unregister an allocated memory block and update total allocated byte tracking.
 *
 * In Rumble Racing's memory allocator:
 * The memory block header precedes the user pointer:
 *   - offset -4: size / offset
 *   - offset -8: base allocation pointer passed to libc_free (free)
 *   - byte at (user_ptr + size): padding / alignment overhead byte
 * Updates global memory tracker g_heap_sys_bytes_used by subtracting (size + 9 + padding_byte).
 *
 * Note on Prologue/Epilogue:
 * The original function stores and restores 128-bit quadword registers ($ra, $s1, $s0)
 * using R5900 MMI instructions (sq/lq) on a 0x30-byte stack frame:
 *   001202D4: 7fbf0020  sq $ra, 0x20($sp)
 *   001202D8: 7fb10010  sq $s1, 0x10($sp)
 *   001202E0: 7fb00000  sq $s0, 0x00($sp)
 *   00120310: 7bbf0020  lq $ra, 0x20($sp)
 *   00120314: 7bb10010  lq $s1, 0x10($sp)
 *   00120318: 7bb00000  lq $s0, 0x00($sp)
 * In standard C, the evaluation order of (ptr + size) and passing the byte via $s1 across
 * libc_free is matched as follows.
 */
void heap_sys_free(u8 *ptr)
{
    s32 size;
    u32 pad;
    void *base;

    if (ptr == NULL) {
        return;
    }

    size = *(s32 *)(ptr - 4);
    base = *(void **)(ptr - 8);
    pad = (u32)*(ptr + size);

    libc_free(base);

    g_heap_sys_bytes_used = (g_heap_sys_bytes_used - size - 9) - pad;
}
