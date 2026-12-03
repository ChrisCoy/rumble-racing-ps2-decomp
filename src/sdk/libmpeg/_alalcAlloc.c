/* @orig func_001077F0 0x001077F0 */
#include "ps2types.h"

/*
 * Struct representing an allocator / memory pool:
 *   offset 0x0: max_size / capacity
 *   offset 0x4: base_offset / start
 *   offset 0x8: current_offset / used
 */
struct Allocator {
    u32 capacity;
    u32 base;
    u32 current;
};

extern void _Error(u32 msg);

/*
 * func_001077F0 (_alalcAlloc)
 *
 * Allocates `size` bytes from an allocator with alignment `align`.
 * Aligns the current allocation pointer upwards to a multiple of `align`.
 * Checks if (aligned_pos + size) exceeds (capacity + base).
 * If out of memory, calls func_00107F20 with an error string pointer (0x001E6188) and returns 0.
 * Otherwise, advances the current offset by `size` and returns the aligned offset.
 */
u32 _alalcAlloc(struct Allocator *alloc, u32 size, u32 align) {
    u32 aligned_offset;

    aligned_offset = ((alloc->current + align - 1) / align) * align;

    if (alloc->capacity + alloc->base < aligned_offset + size) {
        _Error(0x001E6188);
        return 0;
    }

    alloc->current = aligned_offset + size;
    return aligned_offset;
}
