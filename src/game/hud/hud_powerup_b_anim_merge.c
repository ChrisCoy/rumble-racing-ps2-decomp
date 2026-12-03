/* @orig func_001D3140 0x001D3140 */
#include "ps2types.h"

typedef struct HudTrayLayoutB {
    f32 origin_x;   /* 0x00 (-0x3b74) */
    f32 origin_y;   /* 0x04 (-0x3b70) */
    f32 col_step_x; /* 0x08 (-0x3b6c) */
    f32 col_step_y; /* 0x0C (-0x3b68) */
    f32 cols;       /* 0x10 (-0x3b64) */
    f32 row_step_x; /* 0x14 (-0x3b60) */
    f32 row_step_y; /* 0x18 (-0x3b5c) */
    u8  _pad_1c[0x7c];
    f32 anchor_x;   /* 0x98 (-0x3adc) */
    f32 anchor_y;   /* 0x9C (-0x3ad8) */
    f32 scale;      /* 0xA0 (-0x3ad4) */
    u8  _pad_a4[0x18];
    f32 spawn_dx;   /* 0xBC (-0x3ab8) */
    f32 spawn_dy;   /* 0xC0 (-0x3ab4) */
    u8  _pad_c4[0x3c];
} HudTrayLayoutB;

_Static_assert(__builtin_offsetof(HudTrayLayoutB, anchor_x) == 0x98, "anchor_x");
_Static_assert(__builtin_offsetof(HudTrayLayoutB, spawn_dx) == 0xbc, "spawn_dx");
_Static_assert(sizeof(HudTrayLayoutB) == 0x100, "HudTrayLayoutB size");

extern void hud_sprite_enqueue_tweens(s32 sprite, void *tween_desc, s32 count);

/* Enqueues the merge tween flying a newly picked-up icon onto existing tray-B slot `slot_idx`. */
void hud_powerup_b_anim_merge(void *player_hud, s32 sprite, s32 slot_idx) {
    u8 mode = *(u8 *)((u8 *)player_hud + 0xc46);
    HudTrayLayoutB *layout = (HudTrayLayoutB *)(&GP8(-0x3b74) + ((u32)mode << 8));
    f32 cols_f = layout->cols;
    s32 cols = (s32)cols_f;
    f32 row = (f32)(slot_idx / cols);
    f32 col = (f32)(slot_idx % cols);

    GPF32(-0x2910) = layout->spawn_dx + layout->anchor_x;
    GPF32(-0x290c) = layout->spawn_dy + layout->anchor_y;
    GPF32(-0x2908) = layout->origin_x + layout->scale * (col * layout->col_step_x + row * layout->row_step_x);
    GPF32(-0x2904) = layout->origin_y + layout->scale * (col * layout->col_step_y + row * layout->row_step_y);

    hud_sprite_enqueue_tweens(sprite, &GP8(-0x2990), 1);
}
