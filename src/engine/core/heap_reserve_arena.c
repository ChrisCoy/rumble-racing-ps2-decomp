/* @orig func_00120B10 0x00120B10 */
#include "ps2types.h"

extern u32 heap_sys_alloc(u32 arg0, u32 arg1); /* func_001201F0 */

/* $gp slots of the heap state (kept as GP32 accesses: the original addresses them gp-relative, volatile). */
#define HEAP_UNK_275C   GP32(-0x275C) /* written once with 0x403; nothing in the translated code reads it */
#define HEAP_UNK_2760   GP32(-0x2760) /* written once with 0x302; nothing in the translated code reads it */
#define HEAP_ARENA_BASE GP32(-0x2764) /* g_heap_arena_base */
#define HEAP_RANGES     GP32(-0x2750) /* g_heap_ranges */
#define HEAP_ARENA_SIZE GP32(-0x2768) /* g_heap_arena_size */

enum {
    HEAP_RANGE_TABLE_BYTES = 0x1010,   /* size of the boundary table block */
    HEAP_ARENA_MAX_BYTES = 0x01C6F000, /* first (largest) arena size tried, about 29.9 MB */
    HEAP_ARENA_PROBE_STEP = 0x1000,    /* the size shrinks by this much after each failed attempt */
    HEAP_SYS_ALIGN = 0x10              /* alignment passed to heap_sys_alloc */
};

/**
 * heap_reserve_arena - acquire the heap's backing memory.
 * Records two configuration words (0x403 / 0x302, no reader known), allocates the range-table block
 * (HEAP_RANGE_TABLE_BYTES, stored in the g_heap_ranges slot), then asks heap_sys_alloc for the arena:
 * starts at HEAP_ARENA_MAX_BYTES and shrinks the request by 0x1000 until an allocation succeeds. The granted
 * block is g_heap_arena_base and the size that worked is g_heap_arena_size. Run heap_reset_ranges afterwards.
 * @orig func_00120B10
 */
void heap_reserve_arena(void) {
    HEAP_UNK_275C = 0x403;
    HEAP_UNK_2760 = 0x302;
    HEAP_ARENA_BASE = 0;
    HEAP_RANGES = 0;
    HEAP_RANGES = heap_sys_alloc(HEAP_RANGE_TABLE_BYTES, HEAP_SYS_ALIGN);
    HEAP_ARENA_SIZE = HEAP_ARENA_MAX_BYTES;
    HEAP_ARENA_BASE = heap_sys_alloc(HEAP_ARENA_MAX_BYTES, HEAP_SYS_ALIGN);
    while (HEAP_ARENA_BASE == 0) {
        HEAP_ARENA_SIZE -= HEAP_ARENA_PROBE_STEP;
        HEAP_ARENA_BASE = heap_sys_alloc(HEAP_ARENA_SIZE, HEAP_SYS_ALIGN);
    }
}
