#include "ps2types.h"

typedef struct UiSpriteSlot {
    u8    mode;         /* +0x00 (1 = thumbnail) */
    u8    pad[3];
    s32   width;        /* +0x04 (0x73 = 115) */
    s32   height;       /* +0x08 (0x48 = 72) */
    u8    unk_0c[0x14];
    void *ipu_img;      /* +0x20 */
} UiSpriteSlot;

typedef struct UiImageRes {
    void *data;         /* +0x00 */
    u8    pad[0x20];
    s32   size;         /* +0x24 */
} UiImageRes;

extern void ui_sprite_slot_free(s32 slot);                  /* func_0019FC60 */
extern void *ipu_decode_image(void *data, s32 size);        /* func_001A83A0 */
extern UiSpriteSlot D_00001440[];                           /* D_001F2B30 ($gp+0x1440) */

/* Decodes a 'CarI' thumbnail (D_001F28FC+0x25C[src_idx]) into UI sprite slot `dst_slot` (115x72). */
void ui_load_cari_to_slot(s32 src_idx, s32 dst_slot)
{
    UiImageRes *src;

    ui_sprite_slot_free(dst_slot);

    src = *(UiImageRes **)((u8 *)GP32(0x120C) + src_idx * 4 + 0x25c);
    if (src != NULL) {
        void *img = ipu_decode_image(src->data, src->size);
        UiSpriteSlot *entry = &D_00001440[dst_slot];

        entry->ipu_img = img;
        entry->mode = 1;
        entry->width = 0x73;
        entry->height = 0x48;
    }
}
