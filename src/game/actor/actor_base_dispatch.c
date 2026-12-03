/* @orig func_0016D0A0 0x0016D0A0 */
#include "ps2types.h"

/* Forward declarations */
extern f32 math_atanf(f32 arg); /* func_001641D0 */
extern void render_obj_destroy(void *ptr); /* func_00168320 */
extern void scene_queue_object(void *ptr, s32 val); /* func_0016BA20 */
extern s32 actor_base_init(void *a, void *b); /* func_0016CB10 */
extern s32 actor_mark_dead(void *a, s32 b); /* func_0016CDC0 */
extern s32 actor_apply_damage(s32 param_1, void *entity, void *source, s32 flag); /* func_0016CE10 */
extern s32 actor_get_property(void *a, void *b); /* func_0016CF00 */

typedef struct CallbackObj {
    u32 unk0;
    void (*on_finish)(void *self);   /* jalr with $a0 = obj->cb (lw $a0,0xa8($s0)) */
    s32 (*update)(void *self, f32 step); /* jalr with $a0 = obj->cb, $f12 = delta */
} CallbackObj;

typedef struct TargetObj {
    f32 x;             /* 0x00 */
    f32 unk04;         /* 0x04 */
    f32 z;             /* 0x08 */
    u8 pad0C[4];       /* 0x0C */
    u8 sub_state[0x70];/* 0x10 */
    u32 active_flag;   /* 0x80 */
    u8 pad84[0x24];    /* 0x84 */
    CallbackObj *cb;   /* 0xA8 */
    u8 padAC[0x28];    /* 0xAC */
    u32 flags;         /* 0xD4 */
} TargetObj;

/**
 * actor_base_dispatch - base Actor class message/command dispatcher (op 1=size 0xF0, op 2=init, op 9=query).
 *
 * 20 callers (actor_class_handler + 19 actor subclasses).
 * @orig func_0016D0A0
 */
s32 actor_base_dispatch(u32 cmd, TargetObj *obj, void *arg3, s32 flag) {
    s32 ret;

    switch (cmd & 0xFF) {
    case 1:
        ret = 0xF0;
        break;

    case 2:
        actor_base_init(obj, arg3);
        ret = 0;
        break;

    case 3:
        if (obj->active_flag != 0) {
            scene_queue_object(&obj->sub_state, -1);
        }
        ret = 0;
        break;

    case 4:
        ret = actor_mark_dead(obj, 1);
        break;

    case 5:
        render_obj_destroy(&obj->sub_state);
        if (obj->cb != NULL) {
            obj->cb->on_finish(obj->cb);
            obj->cb = NULL;
        }
        ret = 0;
        break;

    case 6:
        if (obj->cb != NULL) {
            f32 delta = (f32)(s32)arg3 / 1200.0f;
            if (obj->cb->update(obj->cb, delta) != 0) {
                obj->cb->on_finish(obj->cb);
                obj->cb = NULL;
            }
        }
        ret = 0;
        break;

    case 7:
        if ((obj->flags & 0x400) == 0 || *(u8 *)((u8 *)arg3 + 0xC6) == 1) {
            ret = 1;
        } else {
            ret = 0;
        }
        break;

    case 8:
    case 10:
        /* $a0-$a3 passed straight through ($a3 = flag is only used by the callee) */
        actor_apply_damage(cmd, obj, arg3, flag);
        ret = 0;
        break;

    case 9:
        ret = actor_get_property(obj, arg3);
        break;

    case 11: {
        f32 x = obj->x;
        f32 z = obj->z;
        f32 angle;

        if (x == 0.0f) {
            if (z < 0.0f) {
                angle = -1.5707964f; /* -PI/2 (0xBFC90FDB) */
            } else {
                angle = 1.5707964f;  /* PI/2  (0x3FC90FDB) */
            }
        } else {
            f32 ratio = z / x;
            if (x < 0.0f) {
                if (z < 0.0f) {
                    angle = math_atanf(ratio) - 3.1415927f; /* -PI (0x40490FDB) */
                } else {
                    angle = math_atanf(ratio) + 3.1415927f; /* +PI (0x40490FDB) */
                }
            } else {
                angle = math_atanf(ratio);
            }
        }
        ret = (s32)angle;
        break;
    }

    default:
        ret = -1;
        break;
    }

    return ret;
}
