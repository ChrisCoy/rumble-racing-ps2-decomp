/* @orig func_00144D50 0x00144D50 */
#include "ps2types.h"

/*
 * func_00144D50:
 * Processes vehicle/physics parameters, sets scale on a target field based
 * on mode (0, 1, or 2), initializes parameter structs on stack, and invokes
 * func_00137400 and func_00139440.
 */

struct SubTarget {
    u8 pad[0x1a0];
};

struct TargetObject {
    u8 pad[0x34];
    /* 0x0034 */ u8 sub[0x1a0 - 0x34];
    /* 0x01a0 */ u8 sub2[0xa48 - 0x1a0];
    /* 0x0a48 */ f32 scaled_val;
};

struct SourceData {
    /* 0x00 */ f32 values[3];
    /* 0x0c */ f32 c_vals[3];
    /* 0x18 */ f32 f18;
    /* 0x1c */ f32 f1c;
    /* 0x20 */ u8 pad20[0x14];
    /* 0x34 */ f32 scale_input;
};

struct WheelNode {
    u8 pad[0x30];
    /* 0x30 */ f32 val30;
    /* 0x34 */ f32 val34;
    u8 pad38[0x8];
    /* 0x40 */ f32 val40;
    /* 0x44 */ f32 val44;
};

struct CarContext {
    u8 pad[0x14];
    /* 0x14 */ struct CarSubContext *sub;
};

struct Matrix4x4 {
    f32 m[4][4];
};

struct CarSubContext {
    u8 pad[0x50];
    /* 0x050 */ struct Matrix4x4 transform;
    u8 pad90[0x3f0 - 0x90];
    /* 0x3f0 */ struct WheelNode *wheels[4]; // 0x3f0..0x400
    u8 pad400[0x5d4 - 0x400];
    /* 0x5d4 */ s32 mode;
};

struct Params137400 {
    u32 tag1;
    f32 f1;
    u32 tag2;
    f32 f2;
    u32 p1;
    u32 p2;
    u32 pad;
    u32 p3;
};

struct StackBlock80 {
    f32 data[16];
};

extern void car_suspension_copy_params(void *dst, const void *src); /* func_00137400 */
extern void car_suspension_init_wheels(void *dst, const void *src); /* func_00139440 */

/*
 * The original reads only $a0/$a1: `por $a2, $a1, $zero` (src = a1) and
 * `por $a3, $a0, $zero` (target = a0, i.e. the same object as `car`).
 */
void car_init_suspension(struct CarContext *car, const struct SourceData *src)
{
    struct TargetObject *target = (struct TargetObject *)car;
    struct CarSubContext *sub;
    struct Params137400 p1;
    struct {
        /* 0x00 (+0x10) */ f32 wheel_sums[8];
        /* 0x20 (+0x30) */ f32 r[4][4];
        /* 0x60 (+0x70) */ f32 r3_dup[4];
        /* 0x70 (+0x80) */ struct Matrix4x4 transform_copy;
        /* 0xb0 (+0xc0) */ u32 p0;
        /* 0xb4 (+0xc4) */ f32 c[3];
    } args;
    struct Matrix4x4 *mat;
    f32 scale;

    sub = *(struct CarSubContext **)((u8 *)car + 0x14);

    // Mode check
    if (*(s32 *)((u8 *)sub + 0x5d4) == 2) {
        *(f32 *)((u8 *)target + 0xa48) = src->scale_input;
    } else if (*(s32 *)((u8 *)sub + 0x5d4) == 1) {
        *(f32 *)((u8 *)target + 0xa48) = *(f32 *)((u8 *)&((u32){0x3f900000})) * src->scale_input; // 1.125f
    } else if (*(s32 *)((u8 *)sub + 0x5d4) == 0) {
        *(f32 *)((u8 *)target + 0xa48) = *(f32 *)((u8 *)&((u32){0x3fa49249})) * src->scale_input; // 1.2857143f
    }

    p1.tag1 = 0x3eb90f1f;
    p1.f1 = src->f18;
    p1.tag2 = 0x3eb90f1f;
    p1.f2 = src->f1c;
    p1.p1 = 0x41102dd9;
    p1.p2 = 0x40d37672;
    p1.pad = 0;
    p1.p3 = 0x4641cfe9;

    car_suspension_copy_params((u8 *)target + 0x34, &p1);

    for (int k = 0; k < 4; k++) {
        args.r[0][k] = src->values[0];
        args.r[1][k] = src->values[1];
        args.r[2][k] = 0.0f;
        args.r[3][k] = src->values[2];
        args.r3_dup[k] = src->values[2];
    }

    mat = (struct Matrix4x4 *)((u8 *)sub + 0x50);
    args.transform_copy = *mat;

    {
        struct WheelNode *w0 = *(struct WheelNode **)((u8 *)sub + 0x3f0);
        struct WheelNode *w1 = *(struct WheelNode **)((u8 *)sub + 0x480);
        struct WheelNode *w2 = *(struct WheelNode **)((u8 *)sub + 0x510);
        struct WheelNode *w3 = *(struct WheelNode **)((u8 *)sub + 0x5a0);

        args.wheel_sums[0] = w0->val34 + w0->val44;
        args.wheel_sums[1] = w1->val34 + w1->val44;
        args.wheel_sums[2] = w2->val34 + w2->val44;
        args.wheel_sums[3] = w3->val34 + w3->val44;

        args.wheel_sums[4] = w0->val30 + w0->val40;
        args.wheel_sums[5] = w1->val30 + w1->val40;
        args.wheel_sums[6] = w2->val30 + w2->val40;
        args.wheel_sums[7] = w3->val30 + w3->val40;
    }

    args.p0 = 0x4000bce5;
    args.c[0] = src->c_vals[0];
    args.c[1] = src->c_vals[1];
    args.c[2] = src->c_vals[2];

    car_suspension_init_wheels((u8 *)target + 0x1a0, &args);
}
