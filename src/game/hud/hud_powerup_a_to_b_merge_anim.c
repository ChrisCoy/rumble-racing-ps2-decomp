/* @orig func_001D33E0 0x001D33E0 */
#include "ps2types.h"

/*
 * func_001D33E0
 * Computes interpolated texture / tile coordinates based on grid offsets and
 * scales, stores them into global coordinate arrays, and tail-calls func_001D2910.
 */

extern void hud_sprite_enqueue_tweens(s32 a0, void *a1, s32 a2);

extern u8 D_001EDB60[];
extern f32 D_001EE910;
extern f32 D_001EE914;
extern f32 D_001EE918;
extern f32 D_001EE91C;
extern f32 D_001EE9C0;
extern f32 D_001EE9C4;
extern f32 D_001EE9C8;
extern f32 D_001EE9CC;
extern u8 D_001EE890[];

struct TileGridData {
    f32 unk00; // 0x00 (-0x3b80 -> 0x001edb70)
    f32 unk04; // 0x04 (-0x3b7c)
    f32 unk08; // 0x08 (-0x3b78)
    f32 unk0C; // 0x0C (-0x3b74)
    f32 unk10; // 0x10 (-0x3b70)
    f32 unk14; // 0x14 (-0x3b6c)
    f32 unk18; // 0x18 (-0x3b68)
    f32 unk1C; // 0x1C (-0x3b64 -> 0x001edb8c)
    f32 unk20; // 0x20 (-0x3b60)
    f32 unk24; // 0x24 (-0x3b5c)
};

void hud_powerup_a_to_b_merge_anim(u8 *param_1, s32 param_2, s32 param_3, s32 param_4) {
    u32 index = (u32)param_1[0xC46] * 0x100;
    
    // Address offsets relative to gp:
    // -0x3b80: DAT_001edb70
    // -0x3b64: DAT_001edb8c
    // -0x3ad4: DAT_001edc1c (scale factor f0)
    // -0x3b6c: DAT_001edb84
    // -0x3b60: DAT_001edb90
    // -0x3b74: DAT_001edb7c
    // -0x3b68: DAT_001edb88
    // -0x3b5c: DAT_001edb94
    // -0x3b70: DAT_001edb80
    // -0x3b88: DAT_001edb68
    // -0x3b7c: DAT_001edb74
    // -0x3b90: DAT_001edb60
    // -0x3b84: DAT_001edb6c
    // -0x3b78: DAT_001edb78
    // -0x3b8c: DAT_001edb64

    f32 *base = (f32 *)&D_001EDB60[index];
    
    // gp offsets relative to -0x3b90 (DAT_001edb60):
    // 0x00: -0x3b90
    // 0x04: -0x3b8c
    // 0x08: -0x3b88
    // 0x0C: -0x3b84
    // 0x10: -0x3b80
    // 0x14: -0x3b7c
    // 0x18: -0x3b78
    // 0x1C: -0x3b74
    // 0x20: -0x3b70
    // 0x24: -0x3b6c
    // 0x28: -0x3b68
    // 0x2C: -0x3b64
    // 0x30: -0x3b60
    // 0x34: -0x3b5c
    // 0xBC: -0x3ad4
    
    f32 scale = *(f32 *)((u8 *)base + 0xBC);
    
    s32 div1 = (s32)base[4]; // -0x3b80
    s32 div2 = (s32)base[11]; // -0x3b64
    
    f32 q1 = (f32)(param_3 / div1);
    f32 r1 = (f32)(param_3 % div1);
    
    f32 q2 = (f32)(param_4 / div2);
    f32 r2 = (f32)(param_4 % div2);
    
    f32 v_f8 = base[7] + scale * (q2 * base[12] + r2 * base[9]);
    f32 v_f6 = base[8] + scale * (q2 * base[13] + r2 * base[10]);
    f32 v_f1 = base[0] + scale * (q1 * base[5] + r1 * base[2]);
    f32 v_f0 = base[1] + scale * (q1 * base[6] + r1 * base[3]);

    D_001EE910 = v_f1;
    D_001EE914 = v_f0;
    D_001EE918 = v_f8;
    D_001EE91C = v_f6;

    D_001EE9C8 = v_f8;
    D_001EE9C0 = v_f8;
    D_001EE9CC = v_f6;
    D_001EE9C4 = v_f6;

    hud_sprite_enqueue_tweens(param_2, D_001EE890, 2);
}
