/* @orig func_00120BB0 0x00120BB0 */
#include "ps2types.h"

extern s32 g_heap_arena_size; /* D_FFFFD898 */
extern s32 g_heap_arena_base; /* D_FFFFD89C */
extern s32 *g_heap_ranges_gp; /* D_FFFFD8B0 */
extern s32 g_heap_range_count_gp; /* D_FFFFD8AC */
extern s32 g_heap_rover_index_gp; /* D_FFFFD8A8 */

extern void util_mem_set(u8 *dest, u32 val, u32 count); /* func_001209B0 */

/**
 * heap_reset_ranges - wipe the arena and make the whole of it one free range.
 * Zeroes [arena_base, arena_base + arena_size), then writes the 4-word boundary table
 *     [base, base, base + size, base + size]
 * (the free range is the pair at index 1: [base, base + size); the outer words are sentinels), sets the
 * index of the last boundary word (g_heap_range_count) to 3 and the search rover to 1.
 * Both init paths that also call text_manager_init run this.
 * @orig func_00120BB0
 */
void heap_reset_ranges(void) {
    s32 arena_size = g_heap_arena_size;
    s32 arena_base = g_heap_arena_base;
    s32 *ranges;

    util_mem_set((u8 *)arena_base, 0, (u32)arena_size);

    ranges = g_heap_ranges_gp;
    ranges[0] = g_heap_arena_base;
    ranges[1] = g_heap_arena_base;
    ranges[2] = g_heap_arena_base + arena_size;
    ranges[3] = ranges[2];

    g_heap_range_count_gp = 3;
    g_heap_rover_index_gp = 1;
}
