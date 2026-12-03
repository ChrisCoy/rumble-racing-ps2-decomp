/* @orig func_0019FBB0 0x0019FBB0 */
#include "ps2types.h"

extern void ui_sprite_slot_free(s32 slot_idx); /* func_0019FC60 */
extern void tex_bank_free(void *bank); /* func_00128590 */

typedef struct UiSpriteSlot {
    u8 state;
    u8 pad[0x23];
} UiSpriteSlot;

extern UiSpriteSlot D_001F2B30[]; /* 40 UI sprite slots ($gp+0x1440) */
extern u8 *D_001F28FC;

/**
 * ui_sprite_slots_clear - release 10 or 40 active UI sprite slots and free the secondary txf2 bank (+0x458).
 *
 * 2 callers (func_00183190, func_00183C10).
 * @orig func_0019FBB0
 */
void ui_sprite_slots_clear(s32 clear_all) {
    s32 i;
    s32 max_count;
    s32 j;
    s32 offset;

    max_count = (clear_all != 0) ? 40 : 10;
    for (i = 0; i < max_count; i++) {
        if (D_001F2B30[i].state != 0) {
            ui_sprite_slot_free(i);
        }
    }

    offset = 0;
    for (j = 0; j <= 0; j++) {
        u32 *ptr = (u32 *)(D_001F28FC + offset + 0x458);
        if (*ptr != 0) {
            tex_bank_free((void *)*ptr);
            *ptr = 0;
        }
        offset += 4;
    }
}
