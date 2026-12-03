/* @orig func_0019FC60 0x0019FC60 */
#include "ps2types.h"

extern void ipu_image_free(s32 handle); /* destroy Bimg/sprite display handle */

typedef struct UiSpriteSlot {
    u8 state;
    u8 pad[0x1F];
    s32 handle;
} UiSpriteSlot;

extern UiSpriteSlot D_001F2B30[]; /* 40 UI sprite slots ($gp+0x1440) */

/**
 * ui_sprite_slot_free - free UI sprite slot `slot_idx` in D_001F2B30 and reset its state and handle.
 *
 * 6 callers.
 * @orig func_0019FC60
 */
void ui_sprite_slot_free(s32 slot_idx)
{
    UiSpriteSlot *slot = &D_001F2B30[slot_idx];
    s32 handle = slot->handle;
    if (handle != 0) {
        u8 state = slot->state;
        if (state == 1 || state == 2) {
            ipu_image_free(handle);
        }
        slot->handle = 0;
    }
    slot->state = 0;
}
