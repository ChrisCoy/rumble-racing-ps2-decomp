/* @orig func_001BD1B0 0x001BD1B0 */
#include "ps2types.h"

extern void gs_vram_free(void *alloc, u32 handle);
extern u8 *D_001ED120;  /* environment/post-FX render-target state */
extern u8 D_001F0260[]; /* small-block GS VRAM allocator */

/* Frees all GS VRAM handles owned by the environment render-target manager on mode shutdown. */
void env_rt_shutdown(void) {
    s32 i;
    u32 offset = 0;
    s32 count = *(s32 *)(D_001ED120 + 0x194c);

    for (i = 0; i < count; i++) {
        gs_vram_free(D_001F0260, *(u32 *)(D_001ED120 + offset + 0x1a20));
        offset += 0x100;
        count = *(s32 *)(D_001ED120 + 0x194c);
    }
}
