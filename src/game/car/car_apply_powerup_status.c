/* @orig func_0017FDB0 0x0017FDB0 */
#include "ps2types.h"

/* Callee prototypes */
extern s32 math_rand_next_a(void);
extern s32 ctos_pick_cue(s32 a0, s32 a1);
extern void stream_voice_enqueue(s32 a0, void *a1, s32 a2);
extern void car_apply_boost_impulse(void *a0, f32 f12, f32 f13, f32 f14);
extern void car_powerup_clear_effect(void *a0, s32 target_tag);
extern void audio_play_3d_sfx(s32 a0, void *a1, f32 f12, f32 f13);
extern void car_powerup_dispatch_effect(void *a0, s32 a1);

/* Global variables referenced relative to $gp */
extern s8 D_001F2145;       /* 0xa55($gp) */
extern s32 *D_001F21C0;     /* 0xad0($gp) */

struct ItemEntry {
    s8 type;
    u8 pad[3];
    s32 value;
};

struct Struct_0017FDB0 {
    u8 pad0[0x40];
    u8 field_40[0x86];
    u8 field_c6;
    u8 padc7[0x25];
    void *field_ec;
    u8 padf0[0x30];
    u32 flags;              /* 0x120 */
    u8 pad124[0x12];
    u8 count;               /* 0x136 */
    u8 pad137[1];
    struct ItemEntry items[4]; /* 0x138 */
};

struct TableEntry {
    s32 unk0;
    s32 unk4;
    s16 unk8;
    s16 unka;
};

extern struct TableEntry D_001EB7E0[]; /* -0x5f10($gp) */

/*
 * func_0017FDB0:
 * Processes powerup/status effect type and duration for a racer or vehicle object.
 */
s32 car_apply_powerup_status(struct Struct_0017FDB0 *obj, s32 type, s32 amount, s32 flag)
{
    s32 idx;
    s32 randVal;
    s32 soundId;
    s32 handle;
    s32 i;

    if (obj == NULL || (obj->count > 3 && type != 3)) {
        return -1;
    }

    if (D_001F2145 < 0 && obj->field_c6 == 1) {
        soundId = -1;
        if (type == 11 || type == 9 || type == 7 || type == 3 || type == 2 || type == 0) {
            randVal = math_rand_next_a();
            if ((randVal & 0xf) < 5) {
                soundId = 0x1f;
            }
        }
        if (soundId < 0 && (flag == 0 || ((randVal = math_rand_next_a()), (randVal & 7) < 2))) {
            soundId = D_001EB7E0[type].unk8 + 0x20;
        }

        if (soundId >= 0) {
            handle = ctos_pick_cue(soundId & 0xff, 5);
            if (handle >= 0) {
                stream_voice_enqueue(handle, obj, 1);
            }
        }
    }

    if (type == 6) {
        car_apply_boost_impulse(obj->field_ec, 0.5f, 0x1.46ce52p+0f, 0x1.e098d4p+0f);
        *(f32 *)((u8 *)obj->field_ec + 0xa38) = 2.0f;
    }

    if (amount > 0 && obj->field_c6 != 1) {
        if (type == 1 || type == 10 || type == 6 || type == 8) {
            if (*D_001F21C0 == 2) {
                amount += (amount >> 2);
            }
        } else if (type == 7 || type == 0) {
            if (*D_001F21C0 == 2) {
                amount -= (amount >> 2);
            }
        }
    }

    if (type == 3) {
        return D_001EB7E0[type].unk0;
    }

    if (type == 8) {
        car_powerup_clear_effect(obj, 0);
        car_powerup_clear_effect(obj, 7);
        car_powerup_clear_effect(obj, 2);
    } else if (type == 10) {
        car_powerup_clear_effect(obj, 7);
    } else if (type == 7) {
        car_powerup_clear_effect(obj, 10);
    } else if (type == 0) {
        car_powerup_clear_effect(obj, 6);
    } else if (type == 6) {
        car_powerup_clear_effect(obj, 0);
    }

    for (idx = 0; idx < (s32)obj->count; idx++) {
        if (obj->items[idx].type == type) {
            if (amount < 0) {
                obj->items[idx].value = -1;
            } else if (obj->items[idx].value >= 0) {
                obj->items[idx].value += amount;
            }
            return obj->items[idx].value;
        }

        if (type == 8) {
            for (i = 0; i < (s32)obj->count; i++) {
                s8 t = obj->items[i].type;
                if (t == 3 || t == 2 || t == 11 || t == 7 || t == 0) {
                    obj->items[i].value = 1;
                }
            }
        }
    }

    obj->flags |= (1 << type);
    idx = obj->count;
    obj->items[idx].type = (s8)type;
    obj->items[idx].value = amount;
    obj->count = idx + 1;

    if (type == 2) {
        audio_play_3d_sfx( 0x125, (u8 *)obj + 0x40, 1.0f, 1.0f);
    }

    car_powerup_dispatch_effect(obj, type);

    return obj->items[idx].value;
}
