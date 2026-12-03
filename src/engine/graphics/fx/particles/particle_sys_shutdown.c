/* @orig func_001B6BD0 0x001B6BD0 */
#include "ps2types.h"

extern void heap_free(u32 ptr);

extern u32 *D_001F4A08; /* particle render item 2 ($gp+0x3318) */
extern u32 *D_001F4A04; /* particle render item 1 ($gp+0x3314) */
extern u32 *D_001F4A00; /* particle render item 0 ($gp+0x3310) */
extern u32 *g_render_state;
extern struct {
    u32 mesh_ptr;
    u32 qwc;
} D_001F4A20[];         /* 13 procedural particle shape slots ($gp+0x3330) */
extern s32 D_001F4A88;  /* number of allocated particle shapes ($gp+0x3398) */

/* Releases the 3 particle render items and frees all procedural particle shape meshes. */
void particle_sys_shutdown(void) {
    s32 i;

    *(s32 *)((u8 *)D_001F4A08 + 0x7F0) = -1;
    *(s32 *)((u8 *)g_render_state + 0x580) -= 1;

    *(s32 *)((u8 *)D_001F4A04 + 0x7F0) = -1;
    *(s32 *)((u8 *)g_render_state + 0x580) -= 1;

    *(s32 *)((u8 *)D_001F4A00 + 0x7F0) = -1;
    *(s32 *)((u8 *)g_render_state + 0x580) -= 1;

    for (i = 0; i < D_001F4A88; i++) {
        heap_free(D_001F4A20[i].mesh_ptr);
    }
}
