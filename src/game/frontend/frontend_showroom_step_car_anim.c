/* @orig func_001C6370 0x001C6370 */
#include "ps2types.h"

struct Entity {
    u8 pad_00[0x34];
    u8 flags_34;
    u8 pad_35[7];
    f32 unk3c;
    f32 unk40;
    u8 pad_44[0x10C];
    u8 unk150;
};

struct Manager {
    u8 pad_00[0x780];
    struct Entity *entities[];
};

struct Slot {
    f32 timer;
    s32 state;
    u32 flags;
};

extern s32 math_rand_next_a(void);
extern struct Manager *D_001F28FC;
extern struct Slot D_001F4BB0[];

/*
 * Updates the state and timer for an entity slot, performing randomized
 * timing transitions and updating entity animation/state flags.
 */
void frontend_showroom_step_car_anim(s32 index, s32 param_2) {
    union {
        u32 u;
        f32 f;
    } conv;
    struct Entity *entity;
    struct Slot *slot;
    f32 rnd;

    entity = D_001F28FC->entities[index];
    slot = &D_001F4BB0[index];

    entity->flags_34 = 0;
    slot->timer -= 0.0166f;

    if (slot->timer < 0.0f) {
        if (slot->flags & 1) {
            slot->flags &= ~1;
            if (slot->state == 2) {
                slot->timer = 0.2f;
            } else {
                conv.u = ((u32)math_rand_next_a() & 0x7FFFFF) | 0x3F800000;
                rnd = conv.f - 1.0f;
                slot->timer = rnd * 2.0f + 3.0f;
            }
        } else {
            if (slot->state == 2) {
                conv.u = ((u32)math_rand_next_a() & 0x7FFFFF) | 0x3F800000;
                rnd = conv.f - 1.0f;
                slot->timer = rnd * 0.5f + 0.2f;
                slot->state = 0;
            } else if (slot->state == 1 || ((u32)math_rand_next_a() % 101) >= 61) {
                f32 scale;

                entity->unk150 = 1;
                scale = (param_2 == 1) ? 2.75f : 0.25f;

                conv.u = ((u32)math_rand_next_a() & 0x7FFFFF) | 0x3F800000;
                rnd = conv.f - 1.0f;
                slot->timer = rnd * scale + 0.45f;
                slot->state = 0;
            } else {
                conv.u = ((u32)math_rand_next_a() & 0x7FFFFF) | 0x3F800000;
                rnd = conv.f - 1.0f;
                slot->timer = rnd * 0.5f + 0.2f;

                if (((u32)math_rand_next_a() % 101) >= 51) {
                    slot->state = 2;
                }
            }
            slot->flags |= 1;
        }
    }

    if (slot->flags & 1) {
        entity->flags_34 |= 8;
        entity->unk40 = 1.0f;
    } else {
        entity->flags_34 |= 2;
        entity->unk3c = 1.0f;
    }
}
