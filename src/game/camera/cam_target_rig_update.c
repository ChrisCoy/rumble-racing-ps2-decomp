/* @orig func_00156D30 0x00156D30 */
#include "ps2types.h"

/*
 * func_00156D30
 * Updates an animation/transform or camera tracking state for a given channel/index.
 * Copies matrix/vector data and updates a countdown timer, triggering callbacks.
 */

struct SubTarget {
    u8 pad0[0x0C];
    u8 *data;        /* +0x0C */
    u8 pad1[0x0C];
    u32 flags;       /* +0x1C */
};

struct ChannelObj {
    u8 pad0[0x10];
    u128 transform[4]; /* +0x10 to +0x50: 64 bytes matrix / transform */
    u8 pad1[0x58];     /* +0x50 to +0xA8 */
    struct SubTarget *linkObj;  /* +0xA8 */
    u8 pad_ac[4];               /* +0xAC */
    u32 state;                  /* +0xB0 (lw 0xb0) */
    u8 pad2[0x24];              /* +0xB4 to +0xD8 */
    f32 scale;                  /* +0xD8 (lwc1 0xd8) */
};
_Static_assert(__builtin_offsetof(struct ChannelObj, state) == 0xB0, "state");
_Static_assert(__builtin_offsetof(struct ChannelObj, scale) == 0xD8, "scale");

/* Extern function declarations */
extern s32 cam_target_find_nearest_car(struct ChannelObj **slot, u8 *buf);
extern void cam_target_rig_attach(s32 index, s32 param2, f32 param3);
extern void cam_target_rig_detach(s32 idx);

/* 20-byte (0x14) channel slot array at gp+0x4B0 (0x001F1BA0) */
struct ChannelSlot {
    struct ChannelObj *obj;     /* +0x00 (gp+0x4B0) */
    struct SubTarget *target;   /* +0x04 (gp+0x4B4) */
    u32 unk08;                  /* +0x08 (gp+0x4B8) */
    f32 initTimer;              /* +0x0C (gp+0x4BC) */
    f32 timer;                  /* +0x10 (gp+0x4C0) */
};
_Static_assert(sizeof(struct ChannelSlot) == 0x14, "ChannelSlot size");

void cam_target_rig_update(s32 idx, f32 delta) {
    struct ChannelSlot *slots = (struct ChannelSlot *)(ps2_gp + 0x4B0);
    struct ChannelObj *obj = slots[idx].obj;

    if (obj != NULL) {
        if (obj->state == 0) {
            s32 res = cam_target_find_nearest_car(&slots[idx].obj, (u8 *)obj + 0x40);
            slots[idx].timer = slots[idx].initTimer;
            if (res == 0) {
                slots[idx].obj = NULL;
                return;
            }
            cam_target_rig_attach(idx, res, 0.0f);  /* a0=idx, a1=res (nonzero), f12=0 */
            return;
        }

        struct SubTarget *target = slots[idx].target;
        u128 *dstMat = (u128 *)(target->data + 0xA0);
        u128 *srcMat = (u128 *)((u8 *)obj + 0x10);

        /* 128-bit vector copies: 4 x 16 bytes = 64 bytes */
        dstMat[0] = srcMat[0];
        dstMat[1] = srcMat[1];
        dstMat[2] = srcMat[2];
        dstMat[3] = srcMat[3];

        obj = slots[idx].obj;
        if (obj->linkObj != NULL) {
            u8 *linkData = obj->linkObj->data;
            u8 *targetData = slots[idx].target->data;

            *(u128 *)(targetData + 0x60) = *(u128 *)(linkData + 0x60);
            *(u128 *)(slots[idx].target->data + 0x80) = *(u128 *)(slots[idx].obj->linkObj->data + 0x80);
            slots[idx].obj->linkObj->flags |= 0x4000000;
        } else {
            /* 00156E64..00156E84: VU0 vmulx.xyzw vf12, [obj+0x00], obj->scale -> target->data+0x60 */
            u8 *targetData = slots[idx].target->data;
            f32 scale = obj->scale;
            const f32 *src0 = (const f32 *)obj;
            f32 *dst60 = (f32 *)(targetData + 0x60);

            dst60[0] = src0[0] * scale;
            dst60[1] = src0[1] * scale;
            dst60[2] = src0[2] * scale;
            dst60[3] = src0[3] * scale;

            /* Zero out second vector and update flags */
            *(u128 *)(slots[idx].target->data + 0x80) = (u128){0, 0};
            slots[idx].target->flags |= 0x4000000;
        }
    }

    if (slots[idx].timer > 0.0f) {
        struct SubTarget *target = slots[idx].target;
        target->flags |= 0x4000000;

        *(u128 *)(slots[idx].target->data + 0x60) = (u128){0, 0};
        *(u128 *)(slots[idx].target->data + 0x80) = (u128){0, 0};

        f32 timer = slots[idx].timer - delta;
        slots[idx].timer = timer;

        if (timer <= 0.0f) {
            slots[idx].timer = 0.0f;
            cam_target_rig_detach(idx);
        }
    }
}
