/* @orig func_001D2E70 0x001D2E70 */
#include "ps2types.h"

typedef struct HudTrayLayoutA {
    f32 origin_x;   /* 0x00 (-0x3b90) */
    f32 origin_y;   /* 0x04 (-0x3b8c) */
    f32 col_step_x; /* 0x08 (-0x3b88) */
    f32 col_step_y; /* 0x0C (-0x3b84) */
    f32 cols;       /* 0x10 (-0x3b80) */
    f32 row_step_x; /* 0x14 (-0x3b7c) */
    f32 row_step_y; /* 0x18 (-0x3b78) */
    u8  _pad_1c[0xbc - 0x1c];
    f32 scale;      /* 0xBC (-0x3ad4) */
} HudTrayLayoutA;

extern void hud_sprite_enqueue_tweens(void *sprite, void *tween_desc, s32 count);

/* Computes the tray-A slot position for slot_idx and enqueues the exit tween on sprite. */
void hud_powerup_a_anim_exit(u8 *player_hud, void *sprite, s32 slot_idx) {
    u32 mode = player_hud[0xc46];
    HudTrayLayoutA *layout = (HudTrayLayoutA *)(&GP8(-0x3b90) + (mode << 8));
    s32 cols = (s32)layout->cols;
    s32 row = slot_idx / cols;
    s32 col = slot_idx % cols;
    f32 f_row = (f32)row;
    f32 f_col = (f32)col;
    f32 pos_x = layout->origin_x + layout->scale * (f_col * layout->col_step_x + f_row * layout->row_step_x);
    GPF32(-0x2f38) = pos_x;
    GPF32(-0x2f40) = pos_x;
    f32 pos_y = layout->origin_y + layout->scale * (f_col * layout->col_step_y + f_row * layout->row_step_y);
    GPF32(-0x2f34) = pos_y;
    GPF32(-0x2f3c) = pos_y;
    hud_sprite_enqueue_tweens(sprite, &GP8(-0x2fc0), 1);
}
