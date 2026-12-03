/* @orig func_00121230 0x00121230 */
#include "ps2types.h"

/* Forward declarations of external functions and data */
extern void heap_sys_free(u32 ptr);
extern void util_mem_copy(u32 *dst, u32 *src, s32 size);
extern void util_mem_move(u32 *dst, u32 *src, s32 size);
extern s32  heap_find_range_by_addr(u32 val);

/* Global variables referenced relative to $gp (-0x2750, -0x2754, -0x2758) */
extern u32 *g_heap_ranges; /* -0x2750($gp): array of range/dispatch boundaries */
extern s32  g_heap_range_count; /* -0x2754($gp): count / high index of array */
extern s32  g_heap_rover_index; /* -0x2758($gp): secondary index / tracking pointer */

/**
 * heap_free - release a block returned by heap_alloc (interrupts are disabled while the table changes).
 *
 * A pointer outside the arena [g_heap_ranges[0], g_heap_ranges[g_heap_range_count]) came from heap_sys_alloc and
 * goes to heap_sys_free. Otherwise the block (start = ptr[-8], size = ptr[-4]) is merged back into the free-range
 * table: it extends a neighbouring free range when it touches one (two ranges merge when the block fills the gap
 * exactly) or becomes a new range (the table is shifted with util_mem_copy / util_mem_move). g_heap_rover_index
 * is kept consistent with the shifts. Fonts, the text queue pool and loaded resource chunks are all released here.
 *
 * Formerly named RR_HandleResourceDispatch after a Ghidra label; the body is a plain free, not a dispatcher.
 * @orig func_00121230
 */
void heap_free(u32 ptr) {
    u32 start;
    u32 end;
    s32 index;
    u32 *entry;

    /* Disable interrupts (EE DI) and wait for completion */
    do {
        __asm__ volatile(".word 0x42000039");
        __asm__ volatile(".word 0x0000040f");
    } while (__builtin_mips_mfc0(12, 0) & 0x10000);

    /* Validate pointer is within global resource bounds */
    if (ptr < g_heap_ranges[0] || ptr >= g_heap_ranges[g_heap_range_count]) {
        heap_sys_free(ptr);
    } else {
        start = *(u32 *)(ptr - 8);
        end = start + *(u32 *)(ptr - 4);

        index = heap_find_range_by_addr(start);
        entry = &g_heap_ranges[index];

        if (start == entry[0]) {
            if (end == entry[1]) {
                if (index == 0) {
                    g_heap_ranges[1] = start;
                } else if (index == g_heap_range_count - 1) {
                    g_heap_ranges[index] = end;
                } else {
                    util_mem_copy(entry, entry + 2, (g_heap_range_count - index - 1) << 2);
                    g_heap_range_count -= 2;
                    if (index <= g_heap_rover_index) {
                        g_heap_rover_index -= 2;
                    }
                }
            } else if (index <= 0) {
                util_mem_move(g_heap_ranges + 3, g_heap_ranges + 1, g_heap_range_count << 2);
                g_heap_ranges[1] = start;
                g_heap_ranges[2] = end;
                g_heap_range_count += 2;
                g_heap_rover_index += 2;
            } else {
                *entry = end;
            }
        } else if (end == entry[1]) {
            if (index + 1 < g_heap_range_count) {
                entry[1] = start;
            } else {
                g_heap_ranges[g_heap_range_count + 2] = g_heap_ranges[g_heap_range_count];
                g_heap_ranges[g_heap_range_count] = start;
                g_heap_ranges[g_heap_range_count + 1] = end;
                g_heap_range_count += 2;
            }
        } else {
            util_mem_move(entry + 3, entry + 1, (g_heap_range_count - index) << 2);
            g_heap_range_count += 2;
            if (index < g_heap_rover_index) {
                g_heap_rover_index += 2;
            }
            g_heap_ranges[index + 1] = start;
            g_heap_ranges[index + 2] = end;
        }
    }

    /* Re-enable interrupts (EE EI) */
    __asm__ volatile(".word 0x42000038");
}
