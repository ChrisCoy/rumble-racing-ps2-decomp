/* @orig func_00120AC0 0x00120AC0 */
#include "ps2types.h"

/*
 * Disassembly note: the R5900 prologue/epilogue use 128-bit-style opcodes the stock disassembler misreads:
 *   00120AC4: 7fbf0000 -> sd $ra, 0($sp)
 *   00120AF8: 7bbf0000 -> ld $ra, 0($sp)
 */

extern void heap_sys_free(void *ptr);

extern void *g_heap_arena_base; /* D_FFFFD89C */
extern void *g_heap_ranges_gp; /* D_FFFFD8B0 */

/**
 * heap_release_arena - give the heap's two backing blocks back (heap_sys_free) and forget them:
 * the arena (gp-0x2764, g_heap_arena_base) and the range table (gp-0x2750, the g_heap_ranges slot).
 * Each pointer is freed only when non-NULL; both are NULL afterwards. Counterpart of heap_reserve_arena.
 * @orig func_00120AC0
 */
void heap_release_arena(void) {
    if (g_heap_arena_base != NULL) {
        heap_sys_free(g_heap_arena_base);
    }
    if (g_heap_ranges_gp != NULL) {
        heap_sys_free(g_heap_ranges_gp);
    }
    g_heap_arena_base = NULL;
    g_heap_ranges_gp = NULL;
}
