/* @orig func_0014D860 0x0014D860 */
#include "ps2types.h"

/* Structure definitions */
typedef struct Vec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vec4;

typedef struct ObjectA {
    u8 pad0[0xc];
    u32 unk_0c;
    u8 pad1[0x68];
    f32 unk_78;
    u8 pad2[0x44];
    u8 pad3[0x10];
    Vec4 unk_d0;
    Vec4 unk_e0;
    u16 unk_f0;
    u8 unk_f2;
    u8 pad4[1];
    f32 unk_f4;
    u8 pad5[4];
    u32 unk_fc;
    u8 pad6[0x20];
    Vec4 unk_120;
    u8 pad7[0x78];
    f32 unk_1a8;
    u8 pad8[0x3c];
    f32 unk_1e8;
    f32 unk_1ec;
    f32 unk_1f0;
} ObjectA;

typedef struct ObjectB {
    u8 pad0[0xb0];
    Vec4 unk_b0;
    u8 pad1[0x10];
    Vec4 unk_d0;        /* 0xd0; unk_d4 = unk_d0.y */
    u8 pad2[0x54];
    f32 unk_134;
} ObjectB;
#define unk_d4 unk_d0.y
_Static_assert(__builtin_offsetof(ObjectB, unk_d0) == 0xd0, "d0");
_Static_assert(__builtin_offsetof(ObjectB, unk_134) == 0x134, "134");
_Static_assert(__builtin_offsetof(ObjectA, unk_1a8) == 0x1a8, "1a8");
_Static_assert(__builtin_offsetof(ObjectA, unk_1ec) == 0x1ec, "1ec");
_Static_assert(__builtin_offsetof(ObjectA, unk_120) == 0x120, "120");
_Static_assert(__builtin_offsetof(ObjectA, unk_fc) == 0xfc, "fc");

/* Extern callees */
extern f32 track_query_ground(u32, Vec4*, Vec4*);
extern f32 phys_sphere_calc_contact_point(f32, f32, f32, Vec4*, Vec4*, Vec4*);
extern s32 phys_sphere_record_contact(f32, f32, Vec4*, Vec4*);
extern void phys_body_add_align_torque(f32 dt, ObjectB *obj, Vec4 *vecA, Vec4 *vecB);

/*
 * func_0014D860
 * Collision / ground / suspension reaction calculation for an entity.
 */
void phys_sphere_test_ground(ObjectA *objA, ObjectB *objB, f32 param_f12) {
    Vec4 stack_pos;
    Vec4 stack_out;
    Vec4 stack_mul;
    f32 fHeightDiff;
    f32 fDot;
    f32 fRet;

    objA->unk_f0 = 0;
    objA->unk_f4 = 0.0f;
    objA->unk_f2 = 0;
    objA->unk_fc = 0;

    objA->unk_d0.x = 0.0f;
    objA->unk_d0.y = 0.0f;
    objA->unk_d0.z = 0.0f;
    objA->unk_d0.w = 0.0f;
    objA->unk_e0.x = 0.0f;
    objA->unk_e0.y = 0.0f;
    objA->unk_e0.z = 0.0f;
    objA->unk_e0.w = 0.0f;

    fHeightDiff = (objB->unk_d4 - objA->unk_78) * objA->unk_120.y;
    if (fHeightDiff <= objA->unk_1a8) {
        fDot = (objA->unk_120.x * objB->unk_b0.x +
                objA->unk_120.y * objB->unk_b0.y) +
               objA->unk_120.z * objB->unk_b0.z;

        if (fDot > 0.06975647f) {
            if (fDot < 0.9975641f) {
                stack_mul.x = objB->unk_b0.x * objA->unk_1ec;
                stack_mul.y = objB->unk_b0.y * objA->unk_1ec;
                stack_mul.z = objB->unk_b0.z * objA->unk_1ec;
                stack_mul.w = objB->unk_b0.w * objA->unk_1ec;   /* VU full-vector multiply: w is not forced to 0 */

                stack_pos.x = objB->unk_d0.x + stack_mul.x;
                stack_pos.y = objB->unk_d0.y + stack_mul.y;
                stack_pos.z = objB->unk_d0.z + stack_mul.z;
                stack_pos.w = objB->unk_d0.w + stack_mul.w;

                fRet = track_query_ground(objA->unk_0c, &stack_pos, &stack_out);
                stack_pos.w = 0.0f;
                if (fRet < 0.0f) {
                    fRet = objA->unk_78;
                }

                fRet = phys_sphere_calc_contact_point(objA->unk_1e8, (stack_pos.y - fRet) * stack_out.y, fDot, &stack_out, &objB->unk_b0, &objA->unk_d0);
                objA->unk_f4 = fRet;
                if (fRet > 0.0f) {
                    objA->unk_d0.x = stack_mul.x + objA->unk_d0.x;
                    objA->unk_d0.y = stack_mul.y + objA->unk_d0.y;
                    objA->unk_d0.z = stack_mul.z + objA->unk_d0.z;
                    objA->unk_d0.w = stack_mul.w + objA->unk_d0.w;

                    objA->unk_e0 = stack_out;
                    objA->unk_f0 = 1;
                }
            } else {
                if (phys_sphere_record_contact(fHeightDiff, -objA->unk_1ec, &objA->unk_d0, &objA->unk_120) != 0) {
                    phys_body_add_align_torque(objB->unk_134 / param_f12, objB, &objB->unk_b0, &objA->unk_120);
                }
            }
        } else if (fDot < -0.06975647f) {
            if (fDot > -0.9975641f) {
                stack_mul.x = objB->unk_b0.x * objA->unk_1f0;
                stack_mul.y = objB->unk_b0.y * objA->unk_1f0;
                stack_mul.z = objB->unk_b0.z * objA->unk_1f0;
                stack_mul.w = objB->unk_b0.w * objA->unk_1f0;   /* VU full-vector multiply: w is not forced to 0 */

                stack_pos.x = objB->unk_d0.x + stack_mul.x;
                stack_pos.y = objB->unk_d0.y + stack_mul.y;
                stack_pos.z = objB->unk_d0.z + stack_mul.z;
                stack_pos.w = objB->unk_d0.w + stack_mul.w;

                fRet = track_query_ground(objA->unk_0c, &stack_pos, &stack_out);
                stack_pos.w = 0.0f;
                if (fRet < 0.0f) {
                    fRet = objA->unk_78;
                }

                fRet = phys_sphere_calc_contact_point(objA->unk_1e8, (stack_pos.y - fRet) * stack_out.y, fDot, &stack_out, &objB->unk_b0, &objA->unk_d0);
                objA->unk_f4 = fRet;
                if (fRet > 0.0f) {
                    objA->unk_d0.x = stack_mul.x + objA->unk_d0.x;
                    objA->unk_d0.y = stack_mul.y + objA->unk_d0.y;
                    objA->unk_d0.z = stack_mul.z + objA->unk_d0.z;
                    objA->unk_d0.w = stack_mul.w + objA->unk_d0.w;

                    objA->unk_e0 = stack_out;
                    objA->unk_f0 = 1;
                }
            } else {
                if (phys_sphere_record_contact(fHeightDiff, objA->unk_1f0, &objA->unk_d0, &objA->unk_120) != 0) {
                    phys_body_add_align_torque(objB->unk_134, objB, &objB->unk_b0, &objA->unk_120);
                }
            }
        } else {
            phys_sphere_record_contact(fHeightDiff, objA->unk_1e8, &objA->unk_d0, &objA->unk_120);
        }
    }
}
