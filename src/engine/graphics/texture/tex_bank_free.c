/* @orig func_00128590 0x00128590 */
#include "ps2types.h"

typedef struct TexBankHead {
    u8 pad_00[0x14];
    void *vram_base;      /* 0x14 GS VRAM allocation handle */
    void *pixel_copy;     /* 0x18 secondary heap pixel blob */
    void *clut_copy;      /* 0x1C secondary heap CLUT blob */
} TexBankHead;

extern void heap_free(void *ptr); /* func_00121230 */
extern void gs_vram_free(void *alloc, void *vram_base); /* func_0012AAF0 */
extern u8 D_001F0260[]; /* GsVramAlloc small-block texture/palette allocator */

/**
 * tex_bank_free - free a TexBank allocated by tex_bank_load, releasing its heap copies and GS VRAM.
 *
 * 3 callers (tex_table_shutdown, tex_slot_free, func_0019FBB0).
 * @orig func_00128590
 */
void tex_bank_free(TexBankHead *bank)
{
    if (bank->pixel_copy != NULL) {
        heap_free(bank->pixel_copy);
    }
    if (bank->clut_copy != NULL) {
        heap_free(bank->clut_copy);
    }
    if (bank->vram_base != NULL) {
        gs_vram_free(D_001F0260, bank->vram_base);
    }
    heap_free(bank);
}
