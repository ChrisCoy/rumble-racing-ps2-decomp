/* @orig func_00128F30 0x00128F30 */
#include "ps2types.h"

/**
 * text_palettes_init - allocate and upload the text manager's three palette blocks (handles[3] = manager->palette).
 * For each i: handle = gs_vram_alloc(D_001F0260, 1) (one GS block), then an 8x2 image from D_001E9980 + i * 0x40 is
 * loaded there (sceGsSetDefLoadImage + FlushCache + sceGsExecLoadImage, sceGsSyncPath(0) after) and the handle stored.
 * The handles are later passed to text_font_create (palette_lut) and released by text_palettes_free. Caller: text_manager_init.
 * @orig func_00128F30
 */

extern u32 gs_vram_alloc(void *src, s32 mode);
extern void sceGsSetDefLoadImage(void *dst, s16 id, s32 a2, s32 a3, s32 t0, s32 t1, s32 t2, s32 t3);
extern void FlushCache(s32 arg);
extern void sceGsExecLoadImage(void *sp_buf, void *dest);
extern void sceGsSyncPath(s32 arg);

extern u8 D_001E9980[]; /* GP-relative -0x7D70 */
extern u8 D_001F0260[]; /* GP-relative -0x1490 */

void text_palettes_init(u32 *out_handles) {
    u8 stack_buf[96] __attribute__((aligned(16)));
    u8 *dst = D_001E9980;
    s32 i;

    for (i = 0; i < 3; i++) {
        u32 handle = gs_vram_alloc(D_001F0260, 1);
        *out_handles = handle;

        sceGsSetDefLoadImage(stack_buf, *(s16 *)out_handles, 1, 0, 0, 0, 8, 2);
        FlushCache(0);
        sceGsExecLoadImage(stack_buf, dst);
        sceGsSyncPath(0);

        out_handles++;
        dst += 0x40;
    }
}
