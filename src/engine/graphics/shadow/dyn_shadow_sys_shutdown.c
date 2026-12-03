#include "ps2types.h"

extern void heap_free(u32 ptr);                       /* func_00121230 */
extern void gs_vram_free(void *alloc, u32 block);     /* func_0012AAF0 */
extern void camera_destroy(u32 cam);                  /* func_00154A10 */

extern u8 *D_001ED0E0;   /* dynamic shadow system state (-0x4610($gp)) */
extern u8 D_001F0260[];  /* small-block GS VRAM allocator (-0x1490($gp)) */

/*
 * dyn_shadow_sys_shutdown (@orig func_001B5EF0)
 *
 * Frees the dynamic shadow work buffer (if heap-allocated, flag +0x508 == 0),
 * its VRAM texture block (+0x478), and its shadow projector camera (+0x47C).
 */
void dyn_shadow_sys_shutdown(void)
{
    u8 *sys = D_001ED0E0;

    if (*(u8 *)(sys + 0x508) == 0) {
        heap_free(*(u32 *)(sys + 0x484));
    }

    gs_vram_free(D_001F0260, *(u32 *)(sys + 0x478));
    camera_destroy(*(u32 *)(sys + 0x47c));
}
