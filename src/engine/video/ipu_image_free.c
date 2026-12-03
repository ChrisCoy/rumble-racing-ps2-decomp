#include "ps2types.h"

extern void gs_vram_free(void *alloc, u32 block); /* func_0012A990 */
extern void heap_free(void *ptr);                 /* func_00121230 */
extern u8 D_001F0260[];                           /* small-block GS VRAM allocator ($gp-0x1490) */

/* Releases a decoded IPU still image's GS VRAM block (in D_001F0260) and descriptor. */
void ipu_image_free(void *img)
{
    if (img != NULL) {
        gs_vram_free(D_001F0260, *(u32 *)img);
        heap_free(img);
    }
}
