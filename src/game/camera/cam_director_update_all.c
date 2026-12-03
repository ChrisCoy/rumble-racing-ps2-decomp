/* @orig func_0015D3E0 0x0015D3E0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void cam_target_rig_update(s32 index, f32 arg0);
extern void cam_race_cycle_view(s32 index);
extern void cam_race_update_slot(f32 arg0, s32 index);
extern void cam_director_update_slot(f32 arg0, s32 index);
extern void audio_play_ui_sfx(s32 arg0, s32 arg1);

/*
 * Global variables referenced via $gp offsets
 */
extern s32 D_001F20B8;       /* 0x9c8($gp): loop count limit */
extern void *D_001F21C0;     /* 0xad0($gp): pointer to struct with field at 0x2c */
extern u8 D_001F21E4;        /* 0xaf4($gp): mode / state byte checked against 0xd */
extern s32 D_001F1BC8[];     /* 0x4d8($gp): array of condition flags */
extern void *D_001F22A0[];   /* 0xbb0($gp): array of entity pointers */

struct Struct_001F2800 {
    u8 pad[0x2c];
    u32 mask;
    u8 pad2[0x4]; /* total size 0x34 */
};
extern struct Struct_001F2800 D_001F2800[]; /* 0x1110($gp) */

struct EntitySub {
    u8 pad[0xc];
    u32 flags0;
    u32 flags1;
};

struct Entity {
    u8 pad[0x158];
    struct EntitySub *sub;
};

struct Struct_001F21C0 {
    u8 pad[0x2c];
    s32 field_2c;
};

/*
 * func_0015D3E0 - Updates entity subsystems and triggers events per active entity slot.
 */
void cam_director_update_all(f32 delta_time) {
    s32 i;
    for (i = 0; i < D_001F20B8; i++) {
        struct Entity *entity;
        u32 mask;
        u32 flags0 = 0;
        u32 flags1 = 0;

        cam_target_rig_update( i, delta_time);

        entity = (struct Entity *)D_001F22A0[i];
        if (entity != NULL) {
            struct EntitySub *sub = entity->sub;
            flags0 = sub->flags0;
            flags1 = sub->flags1;
        }

        mask = D_001F2800[i].mask;
        if (flags0 != 0 && (flags0 & mask) != 0 && (flags1 & mask) == 0) {
            struct Struct_001F21C0 *ptr = (struct Struct_001F21C0 *)D_001F21C0;
            if (ptr->field_2c == 0 && D_001F21E4 != 13) {
                cam_race_cycle_view(i);
                audio_play_ui_sfx(0x22, -1);
            }
        }

        if (D_001F1BC8[i] != 0) {
            cam_director_update_slot(delta_time, i);
        } else {
            cam_race_update_slot(delta_time, i);
        }
    }
}
