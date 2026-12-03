/* @orig func_001A4A70 0x001A4A70 */
#include "ps2types.h"

/*
 * External references
 */
extern s32 ui_pad_button_hit(s32 button_mask, u32 pad_port, s32 param_3);
extern void audio_play_ui_sfx(s32 sound_id, s32 param_2); /* func_001AB7D0 */
extern u8* D_0000120C;

/*
 * ui_grid_navigate
 *
 * Handles menu / grid navigation navigation input for a player/slot.
 * Adjusts horizontal (column/X) and vertical (row/Y) indices with wraparound,
 * plays navigation sound effects when indices change, and stores the updated values.
 */
/**
 * ui_grid_navigate - d-pad cursor movement for menu slot `index` on pad `pad_port`: the cursor is two halfwords per slot
 * (x at D_0000120C + 0x932, y at + 0x936, step 2 per slot). Up / down (0x1000 / 0x4000) and left / right (0x8000 / 0x2000)
 * change y / x by one with wrap-around (y in 0..4), a sound (func_001AB7D0) plays when a coordinate changes and the new
 * values are stored. Callers: 0018B3B0, 00190D00.
 * @orig func_001A4A70
 */
void ui_grid_navigate(s32 index, u32 pad_port) {
    s32 offset;
    s16 posX;
    s16 posY;
    s32 deltaY;
    s32 deltaX;
    u8 *base;

    offset = index * 2;
    base = D_0000120C + offset;
    posX = *(s16 *)(base + 0x932);
    posY = *(s16 *)(base + 0x936);

    deltaY = 0;
    deltaX = 0;

    /* Up / Down input */
    if (ui_pad_button_hit(0x1000, pad_port, 1) != 0) {
        deltaY = -1;
    } else if (ui_pad_button_hit(0x4000, pad_port, 1) != 0) {
        deltaY = 1;
    }

    /* Left / Right input */
    if (ui_pad_button_hit(0x8000, pad_port, 1) != 0) {
        deltaX = -1;
    } else if (ui_pad_button_hit(0x2000, pad_port, 1) != 0) {
        deltaX = 1;
    }

    /* Update Y coordinate with wrapping [0, 4] */
    if (deltaY != 0) {
        posY += deltaY;
        if (posY < 0) {
            posY += 5;
        } else if (posY >= 5) {
            posY -= 5;
        }
    }

    /* Update X coordinate with wrapping [0, 8] */
    if (deltaX != 0) {
        if (posY == 4) {
            deltaX *= 3;
        }
        posX += deltaX;
        if (posX < 0) {
            posX += 9;
        } else if (posX >= 9) {
            posX -= 9;
        }
    }

    /* Align X when at bottom row (posY == 4) to multiples of 3 */
    if (posY == 4) {
        posX = (posX / 3) * 3;
    }

    /* Check if position changed, store and play SFX */
    if (posX != *(s16 *)(base + 0x932) || posY != *(s16 *)(base + 0x936)) {
        *(s16 *)(base + 0x932) = posX;
        *(s16 *)(D_0000120C + offset + 0x936) = posY;

        if (deltaX != 0) {
            audio_play_ui_sfx(0x47, -1);
        } else if (deltaY != 0) {
            audio_play_ui_sfx(0x46, -1);
        }
    }
}
