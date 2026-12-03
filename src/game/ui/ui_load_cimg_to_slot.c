#include "ps2types.h"

typedef struct UiSpriteSlot {
    u8  mode;         /* +0x00 (2 = Cimg) */
    u8  pad_01[3];
    u32 tex_w;        /* +0x04 (128) */
    u32 tex_h;        /* +0x08 (128) */
    u32 disp_w;       /* +0x0C (128) */
    u32 disp_h;       /* +0x10 (88) */
    f32 u_max;        /* +0x14 (1.0f) */
    f32 v_max;        /* +0x18 (88/128 = 0.6875f) */
    u32 pad_1C;
    u32 ipu_img;      /* +0x20 */
} UiSpriteSlot;

typedef struct UiImageRes {
    u32 data;         /* +0x00 */
    u8  pad[0x20];
    u32 size;         /* +0x24 */
} UiImageRes;

extern u8 *D_001F28FC;                           /* frontend state ($gp+0x120C) */
extern UiSpriteSlot D_001F2B30[];                /* UI sprite slots ($gp+0x1440) */
extern void ui_sprite_slot_free(s32 slot);       /* func_0019FC60 */
extern u32 ipu_decode_image(u32 data, u32 size); /* func_001A83A0 */

/* Decodes a 'Cimg' image (D_001F28FC+0x228[src_idx]) into UI sprite slot `dst_slot` (128x88). */
s32 ui_load_cimg_to_slot(s32 src_idx, s32 dst_slot)
{
    UiImageRes *src;
    u32 img;

    ui_sprite_slot_free(dst_slot);

    src = *(UiImageRes **)(D_001F28FC + src_idx * 4 + 0x228);
    if (src == NULL) {
        return 0;
    }

    img = ipu_decode_image(src->data, src->size);

    D_001F2B30[dst_slot].ipu_img = img;
    D_001F2B30[dst_slot].mode = 2;
    D_001F2B30[dst_slot].tex_w = 0x80;
    D_001F2B30[dst_slot].tex_h = 0x80;
    D_001F2B30[dst_slot].disp_w = 0x80;
    D_001F2B30[dst_slot].disp_h = 0x58;
    D_001F2B30[dst_slot].u_max = 1.0f;
    D_001F2B30[dst_slot].v_max = 0.6875f;

    return 1;
}
