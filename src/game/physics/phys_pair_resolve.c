/* @orig func_00152D90 0x00152D90 */
#include "ps2types.h"

/* Forward declarations of callees */
extern u32 phys_body_integrate_forces(f32, void *, void *, void *, void *, void *, void *);
extern u32 phys_resolve_body_pair_impulse(f32, void *, void *, void *, void *, void *, void *);
extern u32 phys_collide_box_box(void *, void *, void *, void *, void *, void *, void *, void *);
extern u32 phys_collide_box_sphere(void *, void *, void *, void *, void *, void *, void *, void *);
extern u32 phys_collide_sphere_sphere(void *, void *, void *, void *, void *, void *, void *, void *);

/*
 * Collision/physics resolution function between two objects.
 * Evaluates collision types, performs geometry/intersection checks via subroutines,
 * updates velocity/displacement vectors (at offset 0x40 of object->substruct),
 * sets flag 0x01000000 on state flags at offset 0x144, and dispatches to collision response.
 */
void phys_pair_resolve(f32 f12, void *objA, void *objB)
{
    u8 *stateA;
    u8 *stateB;
    u8 typeA;
    u8 typeB;
    u32 result;
    s32 isType1Pair;
    u8 stackBuf50[16] __attribute__((aligned(16)));
    u8 stackBuf60[16] __attribute__((aligned(16)));
    f32 stackVec70[4] __attribute__((aligned(16)));
    f32 stackVec80[4] __attribute__((aligned(16)));

    stateA = *(u8 **)((u8 *)objA + 0x10);
    typeA = *(u8 *)(stateA + 0x1E4);
    isType1Pair = 0;

    if (typeA == 2) {
        stateB = *(u8 **)((u8 *)objB + 0x10);
        typeB = *(u8 *)(stateB + 0x1E4);
        if (typeB == 2) {
            result = phys_collide_box_box(objA, stackBuf50, stateA + 0x190, stackVec70,
                                   objB, stackBuf60, stateB + 0x190, stackVec80) & 0xFF;
        } else if (typeB == 1) {
            result = phys_collide_box_sphere(objA, stackBuf50, stateA + 0x190, stackVec70,
                                   objB, stackBuf60, stateB + 0x190, stackVec80) & 0xFF;
        } else if (typeB == 0) {
            result = phys_collide_box_box(objA, stackBuf50, stateA + 0x190, stackVec70,
                                   objB, stackBuf60, stateB + 0x190, stackVec80) & 0xFF;
        } else {
            result = 0;
        }
    } else if (typeA == 1) {
        stateB = *(u8 **)((u8 *)objB + 0x10);
        typeB = *(u8 *)(stateB + 0x1E4);
        if (typeB == 2) {
            result = phys_collide_box_sphere(objB, stackBuf60, stateB + 0x190, stackVec80,
                                   objA, stackBuf50, stateA + 0x190, stackVec70) & 0xFF;
        } else if (typeB == 1) {
            result = phys_collide_sphere_sphere(objA, stackBuf50, stateA + 0x190, stackVec70,
                                   objB, stackBuf60, stateB + 0x190, stackVec80) & 0xFF;
            isType1Pair = 1;
        } else if (typeB == 0) {
            result = phys_collide_box_sphere(objB, stackBuf60, stateB + 0x190, stackVec80,
                                   objA, stackBuf50, stateA + 0x190, stackVec70) & 0xFF;
        } else {
            result = 0;
        }
    } else if (typeA == 0) {
        stateB = *(u8 **)((u8 *)objB + 0x10);
        typeB = *(u8 *)(stateB + 0x1E4);
        if (typeB == 2) {
            result = phys_collide_box_box(objA, stackBuf50, stateA + 0x190, stackVec70,
                                   objB, stackBuf60, stateB + 0x190, stackVec80) & 0xFF;
        } else if (typeB == 1) {
            result = phys_collide_box_sphere(objA, stackBuf50, stateA + 0x190, stackVec70,
                                   objB, stackBuf60, stateB + 0x190, stackVec80) & 0xFF;
        } else if (typeB == 0) {
            result = phys_collide_box_box(objA, stackBuf50, stateA + 0x190, stackVec70,
                                   objB, stackBuf60, stateB + 0x190, stackVec80) & 0xFF;
        } else {
            result = *(u8 *)((u8 *)objA + 0x10 + 0x1E4);
            result = 0;
        }
    } else {
        result = 0;
    }

    if (result == 1) {
        u8 *subA;
        u8 *subB;

        *(u32 *)(*(u8 **)((u8 *)objA + 0x10) + 0x70) = 0;
        *(u32 *)(*(u8 **)((u8 *)objB + 0x10) + 0x70) = 0;

        if (*(u8 *)(*(u8 **)((u8 *)objA + 0x10) + 0x1E4) == 2 &&
            *(u8 *)(*(u8 **)((u8 *)objB + 0x10) + 0x1E4) == 2) {
            /* both are type 2 */
        }

        if ((*(u32 *)(*(u8 **)((u8 *)objA + 0x10) + 0x1A0) & 0x20) != 0) {
            stackVec70[1] = 0.0f;
        }
        if ((*(u32 *)(*(u8 **)((u8 *)objB + 0x10) + 0x1A0) & 0x20) != 0) {
            stackVec80[1] = 0.0f;
        }

        subA = *(u8 **)((u8 *)objA + 0xC);
        /* 128-bit vector add: offset 0x40 += stackVec70 */
        {
            f32 *vA = (f32 *)(subA + 0x40);
            vA[0] += stackVec70[0];
            vA[1] += stackVec70[1];
            vA[2] += stackVec70[2];
            vA[3] += stackVec70[3];
        }
        *(u32 *)(subA + 0x144) |= 0x01000000;

        subB = *(u8 **)((u8 *)objB + 0xC);
        /* 128-bit vector add: offset 0x40 += stackVec80 */
        {
            f32 *vB = (f32 *)(subB + 0x40);
            vB[0] += stackVec80[0];
            vB[1] += stackVec80[1];
            vB[2] += stackVec80[2];
            vB[3] += stackVec80[3];
        }
        *(u32 *)(subB + 0x144) |= 0x01000000;

        if (isType1Pair) {
            phys_resolve_body_pair_impulse(f12, objA, stackBuf50, *(u8 **)((u8 *)objA + 0x10) + 0x190,
                          objB, stackBuf60, *(u8 **)((u8 *)objB + 0x10) + 0x190);
            *(void **)((u8 *)objA + 0x18) = objB;
        } else {
            phys_body_integrate_forces(f12, objA, stackBuf50, *(u8 **)((u8 *)objA + 0x10) + 0x190,
                          objB, stackBuf60, *(u8 **)((u8 *)objB + 0x10) + 0x190);
            *(void **)((u8 *)objA + 0x18) = objB;
        }
        *(void **)((u8 *)objB + 0x18) = objA;
    }
}
