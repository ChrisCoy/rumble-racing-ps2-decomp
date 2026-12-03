/* @orig func_001D5280 0x001D5280 */
#include "ps2types.h"

/* Forward declarations of unknown callees */
extern void hud_sprite_sub_draw_count(void *obj);
extern void hud_dial_draw_needle(f32 param_1, void *obj, void *param_3);
extern void hud_dial_spawn_segment_fx(void *obj, void *param_2, s32 index);
extern void hud_dial_draw_segments(void *obj, s32 param_2);

struct UnknownObj {
    u8 pad0[0x610];
    u8 state;           /* 0x610 */
    u8 mode;            /* 0x611 */
    u8 pad612[2];       /* 0x612 */
    f32 duration;       /* 0x614 */
    f32 factor;         /* 0x618 */
    f32 offset;         /* 0x61c */
    f32 timer;          /* 0x620 */
    s32 stepIndex;      /* 0x624 */
    s32 repeatCount;    /* 0x628 */
    u8 pad62C[0x638 - 0x62C];
    u8 *statusPtr;      /* 0x638 */
};

/*
 * func_001D5280:
 * Updates animation/timing state machine on an object based on delta-time (dt).
 * Manages mode-dependent stepping, callbacks, and loops.
 */
s32 hud_dial_update_anim(struct UnknownObj *obj, f32 dt, void *param_3) {
    s32 ret = 1;

    if (obj->mode == 1) {
        if (obj->state != 2) {
            if (obj->state != 1) {
                if (obj->state == 0) {
                    if (obj->statusPtr != NULL && *obj->statusPtr != 0) {
                        hud_dial_draw_segments(obj, 12);
                        hud_dial_draw_needle(1.0f, obj, obj);
                    }
                }
                return 1;
            }
            obj->stepIndex = 0;
            obj->state = 2;
        }

        f32 curTime = obj->timer + dt;
        obj->timer = curTime;
        if (curTime > obj->duration) {
            obj->state = 0;
            curTime = obj->duration;
        }

        f32 ratio = curTime / obj->duration;
        s32 idx = (s32)(12.0f * ratio) + 1;
        if (idx >= 13) {
            idx = 12;
        }
        obj->stepIndex = idx;

        if (obj->statusPtr != NULL && *obj->statusPtr != 0) {
            hud_dial_draw_segments(obj, idx);
            hud_dial_draw_needle(ratio, obj, obj);
        }
    } else if (obj->mode == 0) {
        if (obj->state != 2) {
            if (obj->state == 3) {
                f32 diff = (obj->timer - obj->offset) + obj->duration * (1.0f - obj->factor);
                f32 ratio = diff / obj->duration;
                s32 idx = (s32)(12.0f - 12.0f * ratio) + 1;

                for (s32 i = 11; i >= 0; i--) {
                    hud_dial_spawn_segment_fx(obj, param_3, i);
                }

                obj->stepIndex = idx;
                if (obj->statusPtr != NULL && *obj->statusPtr != 0) {
                    hud_dial_draw_segments(obj, idx);
                    hud_sprite_sub_draw_count(obj);
                }
                obj->state = 2;
            } else if (obj->state == 1) {
                f32 curTime = obj->timer + dt;
                obj->timer = curTime;
                f32 diff = curTime - obj->offset;
                f32 ratio = diff / 0.2f;
                s32 idx = (s32)(0.5f + 12.0f * ratio);

                if (idx < 0) {
                    idx = 0;
                } else if (idx >= 13) {
                    idx = 12;
                }

                if (diff > 0.2f * obj->factor) {
                    obj->stepIndex = idx;
                    obj->state = 2;
                } else {
                    obj->stepIndex = idx;
                }

                if (obj->statusPtr != NULL && *obj->statusPtr != 0) {
                    hud_dial_draw_segments(obj, idx);
                    hud_sprite_sub_draw_count(obj);
                }
                return 1;
            } else if (obj->state == 0) {
                return 1;
            } else if (obj->state == 4) {
                for (s32 i = obj->stepIndex - 1; i >= 0; i--) {
                    hud_dial_spawn_segment_fx(obj, param_3, i);
                }
                obj->state = 0;
                return 1;
            } else {
                return 1;
            }
        }

        f32 curTime = obj->timer + dt;
        obj->timer = curTime;
        f32 comp = curTime + obj->duration * (1.0f - obj->factor);

        if (comp > obj->duration) {
            obj->repeatCount--;
            if (obj->repeatCount == 0) {
                obj->state = 0;
            } else {
                obj->state = 1;
                obj->timer = 0.0f;
                obj->factor = 1.0f;
                obj->offset = 0.0f;
            }
            comp = obj->duration;
        }

        f32 ratio = comp / obj->duration;
        s32 idx = (s32)(12.0f - 12.0f * ratio) + 1;

        if (idx != obj->stepIndex) {
            hud_dial_spawn_segment_fx(obj, param_3, idx);
        }
        obj->stepIndex = idx;

        if (obj->statusPtr != NULL && *obj->statusPtr != 0) {
            if ((obj->duration - comp) < 3.0f) {
                f32 scaled = comp * 2.0f;
                f32 frac = scaled - (f32)(s32)scaled;
                ret = (frac < 0.5f) ? 1 : 0;
            }
            hud_dial_draw_segments(obj, idx);
            hud_sprite_sub_draw_count(obj);
        }
    }

    return ret;
}
