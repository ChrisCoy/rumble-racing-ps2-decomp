/* @orig func_0014C060 0x0014C060 */
#include "ps2types.h"

/* Structure declarations */
typedef struct Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vec4;

typedef struct Quad128 {
    u64 lo;
    u64 hi;
} Quad128;

typedef struct SubObjB {
    u8 pad0[0xC];
    struct SubObjC *subC;
    u8 pad1[0x28];
    u32 flags38;
    u8 pad2[0xC];
    void *field_48;
} SubObjB;

typedef struct SubObjC {
    u8 pad0[0x60];
    Vec4 vec60;
    u8 pad1[0xF0];
    f32 float154;
} SubObjC;

typedef struct SubObjA {
    u8 pad0[0x68];
    void *field_68;
    u8 pad1[0x3C];
    SubObjB *subB;
} SubObjA;

typedef struct ObjAF60 {
    u32 flags;
    u8 pad0[4];
    f32 neg_val;
    u8 pad1[0x10];
    f32 field_1C;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2C;
    f32 field_30;
    f32 field_34;
    f32 scale;
    u8 pad2[2];
    s16 counter3E;
} ObjAF60;

typedef struct EffectParams {
    void *target;
    u32 mode;
    u8 pad[8];
    Vec4 offset;
    f32 params[8];
} EffectParams;

typedef struct TargetObj {
    u8 pad0[0x10];
    u8 field_10[0x30];
    u8 field_40[0x40];
    SubObjA *field_80;
    u8 pad1[0x24];
    SubObjB *field_A8;
    u8 pad2[0x40];
    void *field_EC;
    u32 field_F0;
    u8 pad3[4];
    SubObjA *field_F8;
    s32 field_FC;
    u8 pad4[6];
    s16 field_106;
} TargetObj;

/* Forward declarations */
extern void audio_play_3d_sfx(u32 id, void *dest, f32 scaleX, f32 scaleY);
extern ObjAF60 *phys_prop_get_preset_for_obj(TargetObj *obj);
extern void phys_prop_spawn_cluster(void *p1, void *p2, void *p3, Quad128 *p4, s32 count, s32 extra);
extern void debris_spawn(EffectParams *params);
extern void actor_prop_trigger_explosion(void *obj, s32 mode, void *ctx);
extern void fx_spawn_impact_burst(void *pos, void *target, f32 f1, f32 f2);

/*
 * func_0014C060:
 * Updates animation/transform and particle/audio effects based on object state,
 * bounding sub-objects, and orientation flags.
 */
void actor_prop_on_destroy(TargetObj *obj) {
    Vec4 *sourceVec;
    f32 factor;
    SubObjC *subC;
    Quad128 stackQuad1 __attribute__((aligned(16)));
    Quad128 stackQuad2 __attribute__((aligned(16)));
    EffectParams effect __attribute__((aligned(16)));

    sourceVec = NULL;

    if (obj->field_106 > 0) {
        audio_play_3d_sfx((u16)obj->field_106, obj->field_40, 1.0f, 1.0f);
    } else if (obj->field_FC >= 0 && !(obj->field_F0 & 0x80000000)) {
        ObjAF60 *info = phys_prop_get_preset_for_obj(obj);
        if (info->counter3E > 0) {
            audio_play_3d_sfx((u16)info->counter3E, obj->field_40, 1.0f, 1.0f);
        }
    }

    subC = NULL;
    if (obj->field_F8 != NULL && obj->field_F8->subB != NULL) {
        subC = obj->field_F8->subB->subC;
    } else if (obj->field_A8 != NULL) {
        subC = obj->field_A8->subC;
    }

    if (subC != NULL) {
        sourceVec = &subC->vec60;
        if (subC->float154 < 0.7509328f) {
            factor = 0.25f;
        } else if (subC->float154 <= 3.754664f) {
            factor = (subC->float154 - 0.7509328f) / 3.0037313f;
        } else {
            factor = 1.0f;
        }
    } else {
        factor = 1.0f;
    }

    if (obj->field_80 != NULL && *(void **)((u8 *)obj->field_80 + 0xC) != NULL) {   /* +0xC here, +0x68 below */
        if (sourceVec != NULL) {
            stackQuad1 = *(Quad128 *)sourceVec;
        } else {
            stackQuad1.lo = 0;
            stackQuad1.hi = 0;
        }
        phys_prop_spawn_cluster(obj->field_10, obj->field_80, obj->field_40, &stackQuad1, obj->field_FC, 0);
    }

    if (obj->field_EC != NULL) {
        if (sourceVec != NULL) {
            stackQuad2 = *(Quad128 *)sourceVec;
        } else {
            stackQuad2.lo = 0;
            stackQuad2.hi = 0;
        }
        phys_prop_spawn_cluster(obj->field_10, obj->field_EC, obj->field_40, &stackQuad2, obj->field_FC, 0);
    }

    if (obj->field_80 != NULL && obj->field_80->field_68 != NULL) {
        if (obj->field_FC < 0) {
            effect.params[0] = 0.625f;
            effect.params[1] = 0.625f;
            effect.params[2] = 0.0f;
            effect.params[3] = 0.0f;
            effect.params[4] = -3.1415927f;
            effect.params[5] = 6.2831855f;
            effect.params[6] = -2.0115292f;
            effect.params[7] = 0.0f;
            effect.mode = 1;
        } else {
            ObjAF60 *info = phys_prop_get_preset_for_obj(obj);
            factor *= info->scale;
            effect.params[0] = info->field_20 * factor;
            effect.params[1] = info->field_24 * factor;
            effect.params[2] = info->field_28 * factor;
            effect.params[3] = info->field_2C * factor;
            effect.params[4] = info->field_30 * factor;
            effect.params[5] = info->field_34 * factor;
            effect.params[6] = -info->neg_val;
            effect.params[7] = info->field_1C;

            if (info->flags & 4) {
                effect.mode = 4;
            } else if (info->flags & 2) {
                effect.mode = 2;
            } else {
                effect.mode = 1;
            }
        }

        if (sourceVec != NULL) {
            /* 128-bit vector scaled by broadcast float factor (COP2/MMI vmulbc) */
            effect.offset.x = sourceVec->x * factor;
            effect.offset.y = sourceVec->y * factor;
            effect.offset.z = sourceVec->z * factor;
            effect.offset.w = sourceVec->w * factor;
        } else {
            effect.offset.x = 0.0f;
            effect.offset.y = 0.0f;
            effect.offset.z = 0.0f;
            effect.offset.w = 0.0f;
        }

        effect.target = obj->field_10;
        debris_spawn(&effect);
    }

    if (!(obj->field_F0 & 0x38)) {
        return;
    }

    if (obj->field_A8 != NULL) {
        u32 flags = obj->field_A8->flags38;
        if (flags & 4) {
            actor_prop_trigger_explosion(obj->field_40, 0, obj->field_A8);
            return;
        }
        if (flags & 8) {
            actor_prop_trigger_explosion(obj->field_40, 7, obj->field_A8);
            return;
        }
        if (flags & 0x10) {
            actor_prop_trigger_explosion(obj->field_40, 2, obj->field_A8);
            return;
        }
    }

    {
        f32 f12 = 4.0f;
        f32 f13 = 7.5f;   /* 0x40F00000 */
        void *tgt = NULL;

        if (obj->field_A8 != NULL) {
            tgt = (void *)obj->field_A8->field_48;
        }
        if (tgt == NULL) {
            if (obj->field_F0 & 0x10) {
                f12 *= 0.5f;
                f13 *= 0.5f;
            } else if (obj->field_F0 & 8) {
                f12 *= 0.25f;
                f13 *= 0.25f;
            }
        }

        fx_spawn_impact_burst(obj->field_40, tgt, f12, f13);
    }
}
