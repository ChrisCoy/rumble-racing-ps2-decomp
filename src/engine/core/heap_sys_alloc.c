/* @orig func_001201F0 0x001201F0 */
#include "ps2types.h"

/*
 * Memory allocation helper with alignment and header/footer metadata.
 * Allocates aligned buffer, saves original pointer and size, appends padding tag,
 * and updates memory usage tracking globals.
 */

extern void *malloc(u32 size);

extern u32 g_heap_sys_bytes_used;
extern u32 g_heap_sys_bytes_peak;

void *heap_sys_alloc(u32 size, u32 alignment)
{
    u32 align;
    u32 pad_tag;
    u32 total_size;
    u8 *raw_ptr;
    u32 rem;
    u8 *aligned_ptr;
    u32 cur_usage;

    if (size == 0) {
        return NULL;
    }

    align = (u8)alignment;
    if (alignment == 0) {
        align = 16;
    }

    pad_tag = align - 1;
    total_size = pad_tag + 9 + size;

    raw_ptr = (u8 *)malloc(total_size);
    if (raw_ptr == NULL) {
        return NULL;
    }

    rem = ((u32)raw_ptr + 8) % align;
    if (rem == 0) {
        aligned_ptr = raw_ptr;
    } else {
        aligned_ptr = raw_ptr + (align - rem);
    }

    *(u32 *)(aligned_ptr + 0) = (u32)raw_ptr;
    *(u32 *)(aligned_ptr + 4) = size;
    *(u8 *)(aligned_ptr + 8 + size) = (u8)pad_tag;

    cur_usage = g_heap_sys_bytes_used + total_size;
    g_heap_sys_bytes_used = cur_usage;

    if (cur_usage > g_heap_sys_bytes_peak) {
        g_heap_sys_bytes_peak = cur_usage;
    }

    return (void *)(aligned_ptr + 8);
}
