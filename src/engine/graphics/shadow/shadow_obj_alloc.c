#include "ps2types.h"

extern void *heap_alloc(u32 size, u32 align, u32 flags); /* func_00120E60 */

#define SHADOW_OBJ_SIZE 0x25E0

/*
 * shadow_obj_alloc (@orig func_001CED00)
 *
 * Allocates a 0x25E0-byte projected shadow object (double-buffered display
 * list + projection metadata) and clears its qword count, buffer index, and
 * active flag.
 */
void *shadow_obj_alloc(void)
{
    u8 *shadow = (u8 *)heap_alloc(SHADOW_OBJ_SIZE, 2, 0x10);
    if (shadow != NULL) {
        *(u32 *)(shadow + 0x2584) = 0;
        *(u8 *)(shadow + 0x25D9) = 0;
        *(u32 *)(shadow + 0x2580) = 0;
    }
    return shadow;
}
