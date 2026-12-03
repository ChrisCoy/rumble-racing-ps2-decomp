/* @orig func_001A0090 0x001A0090 */
#include "ps2types.h"
#include "engine/resource/res.h"

extern s32 ipu_decode_image(u32 data, u32 size); /* decode/create Bimg display object */
extern void ipu_image_free(void *bimg_obj);    /* destroy Bimg display object */

typedef struct UiBimgState {
    u8 pad_00[0x10];
    s32 active_bimg_id;       /* 0x10 */
    u8 pad_14[0xEC];
    ResNode *bimg_list[1];    /* 0x100 (populated by RR_HandleBimg) */
} UiBimgState;

extern UiBimgState *D_001F28FC;
extern void *D_001F2B1C;      /* currently active Bimg display object */

/**
 * ui_select_bimg - select or clear the active 'Bimg' background image by index.
 *
 * Passing id == -1 destroys D_001F2B1C and resets active_bimg_id to -1 (returns 1).
 * Otherwise, if id changed and bimg_list[id] is loaded, destroys the old image and creates
 * a new one from node->data / node->param2. Returns non-zero if bimg_list[id] is loaded.
 * 23 callers.
 * @orig func_001A0090
 */
u32 ui_select_bimg(s32 id) {
    if (id == -1) {
        if (D_001F28FC != NULL) {
            D_001F28FC->active_bimg_id = -1;
        }
        if (D_001F2B1C != NULL) {
            ipu_image_free(D_001F2B1C);
            D_001F2B1C = NULL;
        }
        return 1;
    }

    if (D_001F28FC->active_bimg_id != id && D_001F28FC->bimg_list[id] != NULL) {
        if (D_001F2B1C != NULL) {
            ipu_image_free(D_001F2B1C);
            D_001F2B1C = NULL;
        }
        ResNode *node = D_001F28FC->bimg_list[id];
        D_001F2B1C = (void *)ipu_decode_image(node->data, node->param2);
        D_001F28FC->active_bimg_id = id;
    }

    return D_001F28FC->bimg_list[id] != NULL;
}
