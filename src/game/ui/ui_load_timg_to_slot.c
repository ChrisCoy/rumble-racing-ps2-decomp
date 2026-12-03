#include "ps2types.h"

typedef struct UiSpriteSlot {
    u8  mode;         /* +0x00 */
    u8  pad1[3];
    s32 width;        /* +0x04 (0x73 = 115) */
    s32 height;       /* +0x08 (0x48 = 72) */
    u8  pad2[20];
    s32 ipu_img;      /* +0x20 */
} UiSpriteSlot;

typedef struct UiImageRes {
    s32 data;         /* +0x00 */
    u8  pad[0x20];
    s32 size;         /* +0x24 */
} UiImageRes;

extern void ui_sprite_slot_free(s32 slot);           /* func_0019FC60 */
extern s32 ipu_decode_image(s32 data, s32 size);     /* func_001A83A0 */
extern u8 *D_001F28FC;                               /* frontend state ($gp+0x120C) */
extern UiSpriteSlot D_001F2B30[];                    /* UI sprite slots ($gp+0x1440) */

/* Decodes a 'Timg' track preview (D_001F28FC+0x1E8[src_idx]) into UI sprite slot `dst_slot` (115x72). */
s32 ui_load_timg_to_slot(s32 src_idx, s32 dst_slot)
{
    UiImageRes *src;

    ui_sprite_slot_free(dst_slot);

    src = *(UiImageRes **)(D_001F28FC + 0x1E8 + src_idx * 4);
    if (src != NULL) {
        s32 img = ipu_decode_image(src->data, src->size);
        D_001F2B30[dst_slot].ipu_img = img;
        D_001F2B30[dst_slot].mode = 1;
        D_001F2B30[dst_slot].width = 0x73;
        D_001F2B30[dst_slot].height = 0x48;
        return 1;
    }
    return 0;
}
