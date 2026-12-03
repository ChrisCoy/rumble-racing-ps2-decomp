/* @orig func_00158880 0x00158880 */
#include "ps2types.h"

// Forward declarations of unknown callees
extern void camera_build_lookat_basis(void *a0, void *a1, void *a2);
extern s32  track_raycast_walls(void *a0, void *a1, void *a2);
extern s32  track_ai_find_nearest_node(void *a0, s32 check_flags);

// Global symbols referenced via $gp offsets
extern void *D_001F1CA8[]; // gp + 0x5b8
extern void *D_001F1CAC[]; // gp + 0x5bc
extern void *D_001F1F10;   // gp + 0x820
extern void *D_001F2740;   // gp + 0x1050
#define D_00149050 ((f32 *)(ps2_gp - 0x6fb0))

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct Matrix4x4 {
    Vector4 row[4];
} Matrix4x4;

typedef struct SubObj {
    u8 pad0[4];
    void (*callback)(struct SubObj *, void *); // 0x04
    u8 pad8[4];
    u16 *unkPtr;                                // 0x0C
    u8 pad10[0x68];
    f32 fVal78;                                // 0x78
    u8 pad7C[0xB4];
    Vector4 vec130;                            // 0x130
    u8 pad140[0x60];
    u32 flags1A0;                              // 0x1A0
} SubObj;

typedef struct TargetState {
    Vector4 vec0;         // 0x00
    Vector4 vec10;        // 0x10
    Vector4 vec20;        // 0x20
    Vector4 vec30;        // 0x30
    Vector4 vec40;        // 0x40
    u8 pad50[0x10];
    Vector4 vec60;        // 0x60
    u8 pad70[0x10];
    Vector4 vec80;        // 0x80
    u8 pad90[0x10];
    union {
        Matrix4x4 matA0;  // 0xA0 (row 3 = posD0)
        struct { Vector4 rowsA0[3]; Vector4 posD0; }; // posD0 @ 0xD0
    };
    u8 padE0[0x64];
    u32 flags144;         // 0x144
} TargetState;

typedef struct Actor {
    Matrix4x4 *matSource; // 0x00
    u8 pad04[0x3C];
    s32 index40;          // 0x40
    u8 pad44[0x08];
    f32 timer4C;          // 0x4C
    u8 pad50[0x34];
    TargetState *target;  // 0x84
    SubObj *subObj;       // 0x88
    u8 pad8C[0x10];
    f32 val9C;            // 0x9C
    u8 padA0[4];
    s32 fieldA4;          // 0xA4
    s32 fieldA8;          // 0xA8
    s32 fieldAC;          // 0xAC
    s32 fieldB0;          // 0xB0
    s32 fieldB4;          // 0xB4
    s32 fieldB8;          // 0xB8
    s32 fieldBC;          // 0xBC
    s32 fieldC0;          // 0xC0
    s32 fieldC4;          // 0xC4
    s32 fieldC8;          // 0xC8
    f32 valCC;            // 0xCC
    s32 fieldD0;          // 0xD0
    s32 fieldD4;          // 0xD4
    u32 flagsD8;          // 0xD8
} Actor;
_Static_assert(__builtin_offsetof(Actor, flagsD8) == 0xD8, "D8");
_Static_assert(__builtin_offsetof(TargetState, posD0) == 0xD0, "D0");
_Static_assert(__builtin_offsetof(TargetState, flags144) == 0x144, "144");

/*
 * func_00158880:
 * Updates actor orientation, target matrix/positions, and handles collision
 * / line-of-sight test probes against world geometry.
 */
void cam_hover_reset_pose(Actor *actor) {
    s32 idx = actor->index40;
    u8 *gpEntry = (u8 *)D_001F1CA8[idx * 5];

    if (gpEntry != NULL) {
        TargetState *target = actor->target;
        s32 i;

        // Initialize identity-like or zeroed state at target->matA0
        target->matA0.row[0].x = 1.0f;
        target->matA0.row[0].y = 0.0f;
        target->matA0.row[0].z = 0.0f;
        target->matA0.row[0].w = 0.0f;

        target->matA0.row[1].x = 0.0f;
        target->matA0.row[1].y = 1.0f;
        target->matA0.row[1].z = 0.0f;
        target->matA0.row[1].w = 0.0f;

        target->matA0.row[2].x = 0.0f;
        target->matA0.row[2].y = 0.0f;
        target->matA0.row[2].z = 1.0f;
        target->matA0.row[2].w = 0.0f;

        target->matA0.row[3].x = 0.0f;
        target->matA0.row[3].y = 0.0f;
        target->matA0.row[3].z = 0.0f;
        target->matA0.row[3].w = 1.0f;

        // Copy 4x4 matrix from actor->matSource (offset 0x2C0)
        target->matA0 = *(Matrix4x4 *)((u8 *)actor->matSource + 0x2C0);

        if ((actor->flagsD8 & 1) == 0) {
            camera_build_lookat_basis(&target->posD0, gpEntry + 0x30, &target->matA0);
        } else {
            Vector4 *v30 = (Vector4 *)(gpEntry + 0x30);
            Vector4 *v20 = (Vector4 *)(gpEntry + 0x20);
            Vector4 *v0 = (Vector4 *)gpEntry;   /* the side probes use row 0 (0x158A68/0x158B50) */
            f32 scale1 = 9.375f; // 0x41160000

            target->posD0.x = v30->x + v20->x * scale1;
            target->posD0.y = v30->y + v20->y * scale1 + 1.875f;
            target->posD0.z = v30->z + v20->z * scale1;
            target->posD0.w = v30->w + v20->w * scale1;

            if (actor->subObj->callback != NULL) {
                actor->subObj->callback(actor->subObj, &target->posD0);
            }

            if ((actor->subObj->flags1A0 & 0x08000000) != 0) {
                s32 res = track_ai_find_nearest_node(&target->posD0, 0);
                if (res >= 0) {
                    u8 *entry1050 = (u8 *)D_001F2740 + res * 0x20;
                    *(u32 *)&target->posD0.x = *(u32 *)(entry1050 + 4);
                    *(u32 *)&target->posD0.z = *(u32 *)(entry1050 + 0xC);
                }
            }

            camera_build_lookat_basis(&target->posD0, gpEntry + 0x30, &target->matA0);

            f32 bestDist1 = 1.0737418e+09f;
            f32 bestDist2 = 1.0737418e+09f;
            Vector4 probeVec;
            Vector4 hitNormal;
            f32 scale2 = 4.6875f; // 0x40960000

            probeVec.x = v30->x + v0->x * scale2;
            probeVec.y = v30->y + v0->y * scale2;
            probeVec.z = v30->z + v0->z * scale2;
            probeVec.w = v30->w + v0->w * scale2;

            void *hit1 = (void *)track_raycast_walls(gpEntry + 0x30, &probeVec, &hitNormal);
            if (hit1 != NULL) {
                u16 meshIdx = *(u16 *)hit1;
                Vector4 *meshVec = (Vector4 *)((u8 *)D_001F1F10 + (meshIdx << 4));
                Vector4 diff;
                diff.x = v30->x - meshVec->x;
                diff.y = v30->y - meshVec->y;
                diff.z = v30->z - meshVec->z;
                f32 dot = diff.x * hitNormal.x + diff.y * hitNormal.y + diff.z * hitNormal.z;
                bestDist1 = (dot < 0.0f) ? -dot : dot;
            }

            f32 scale3 = -4.6875f; // 0xC0960000
            probeVec.x = v30->x + v0->x * scale3;
            probeVec.y = v30->y + v0->y * scale3;
            probeVec.z = v30->z + v0->z * scale3;
            probeVec.w = v30->w + v0->w * scale3;

            void *hit2 = (void *)track_raycast_walls(gpEntry + 0x30, &probeVec, &hitNormal);
            if (hit2 != NULL) {
                u16 meshIdx = *(u16 *)hit2;
                Vector4 *meshVec = (Vector4 *)((u8 *)D_001F1F10 + (meshIdx << 4));
                Vector4 diff;
                diff.x = v30->x - meshVec->x;
                diff.y = v30->y - meshVec->y;
                diff.z = v30->z - meshVec->z;
                f32 dot = diff.x * hitNormal.x + diff.y * hitNormal.y + diff.z * hitNormal.z;
                bestDist2 = (dot < 0.0f) ? -dot : dot;
            }

            if (bestDist1 <= bestDist2) {
                actor->flagsD8 |= 0x10;
            } else {
                actor->flagsD8 &= ~0x10;
            }
        }

        // Clear target->vec80
        target->vec80.x = 0.0f;
        target->vec80.y = 0.0f;
        target->vec80.z = 0.0f;
        target->vec80.w = 0.0f;

        // Copy vector from D_001F1CAC
        target->vec60 = *(Vector4 *)((u8 *)D_001F1CAC[idx * 5]);

        // Zero out vec0
        target->vec0.x = 0.0f;
        target->vec0.y = 0.0f;
        target->vec0.z = 0.0f;
        target->vec0.w = 0.0f;

        // Shift vec10 into vec20, then clear vec10
        target->vec20 = target->vec10;

        target->vec10.x = 0.0f;
        target->vec10.y = 0.0f;
        target->vec10.z = 0.0f;
        target->vec10.w = 0.0f;

        // Clear vec40
        target->vec40.x = 0.0f;
        target->vec40.y = 0.0f;
        target->vec40.z = 0.0f;
        target->vec40.w = 0.0f;

        if ((target->flags144 & 0x80000000) != 0) {
            target->vec30.x = 0.0f;
            target->vec30.y = 0.0f;
            target->vec30.z = 0.0f;
            target->vec30.w = 0.0f;
            target->flags144 &= ~0x80000000;
        }

        if (actor->subObj->callback != NULL) {
            actor->subObj->callback(actor->subObj, &target->posD0);
        }

        u32 slot = 1;
        if (actor->subObj->unkPtr != NULL && *(u8 **)actor->subObj->unkPtr != NULL) {
            u16 *ptr = *(u16 **)actor->subObj->unkPtr;
            slot = (ptr[7] >> 7) & 0xF;
        }

        actor->timer4C = actor->subObj->fVal78 + D_00149050[slot];
    }

    actor->subObj->vec130 = actor->target->posD0;

    actor->fieldA4 = 1;
    actor->fieldA8 = 0;
    actor->fieldAC = 0;
    actor->fieldB0 = 0;
    actor->fieldB4 = 0;
    actor->fieldB8 = 0;
    actor->fieldBC = 0;
    actor->fieldC0 = 0;
    actor->fieldC4 = 0;
    actor->fieldC8 = 0;
    actor->valCC   = actor->val9C;
    actor->fieldD0 = 0;
    actor->fieldD4 = 0;
    actor->flagsD8 &= ~0x06;
}
