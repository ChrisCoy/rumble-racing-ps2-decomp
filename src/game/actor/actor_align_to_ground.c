/* @orig func_0016D3C0 0x0016D3C0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern f32 track_query_ground(void *arg0, void *arg1, void *arg2);

/*
 * Structure representations
 */
struct Vector4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
};

struct SubData {
    u8 pad0[0x30];
    f32 val30[3];
    u8 pad1[0x04];
    f32 val40[3];
};

struct Obj0016D3C0 {
    u8 pad0[0x10];
    struct Vector4 vecs[3];      /* 0x10, 0x20, 0x30 */
    f32 val40;                   /* 0x40 */
    f32 val44;                   /* 0x44 */
    u8 pad48[0x38];              /* 0x48..0x7F */
    struct SubData *subData;     /* 0x80 */
    u8 pad84[0x30];              /* 0x84..0xB3 */
    u8 dataB4[1];                /* 0xB4 */
};

/*
 * func_0016D3C0:
 * Collision / orientation calculation and vector cross products using VU0/COP2.
 */
void actor_align_to_ground(struct Obj0016D3C0 *obj) {
    struct Vector4 stackVec __attribute__((aligned(16)));
    f32 res;
    f32 dot0, dot1, dot2;
    f32 abs0, abs1, abs2;
    s32 idx0, idx1, idx2;
    f32 f20;
    f32 f21;
    f32 f22;

    res = track_query_ground(&obj->dataB4, &obj->val40, &stackVec);

    /* 0xc7800000 in single-precision float is -65536.0f */
    if (res == -65536.0f) {
        return;
    }

    if (obj->subData == NULL) {
        obj->val44 = res;
        return;
    }

    dot0 = stackVec.w * obj->vecs[0].w +
           stackVec.z * obj->vecs[0].z +
           stackVec.y * obj->vecs[0].y +
           stackVec.x * obj->vecs[0].x;

    dot1 = stackVec.w * obj->vecs[1].w +
           stackVec.z * obj->vecs[1].z +
           stackVec.y * obj->vecs[1].y +
           stackVec.x * obj->vecs[1].x;

    dot2 = stackVec.w * obj->vecs[2].w +
           stackVec.z * obj->vecs[2].z +
           stackVec.y * obj->vecs[2].y +
           stackVec.x * obj->vecs[2].x;

    abs0 = (dot0 < 0.0f) ? -dot0 : dot0;
    abs1 = (dot1 < 0.0f) ? -dot1 : dot1;
    abs2 = (dot2 < 0.0f) ? -dot2 : dot2;

    if (abs0 > abs1) {
        if (abs0 > abs2) {
            idx0 = 0;
            idx1 = 1;
            idx2 = 2;
        } else {
            idx0 = 2;
            idx1 = 0;
            idx2 = 1;
        }
    } else {
        if (abs1 > abs2) {
            idx0 = 1;
            idx1 = 2;
            idx2 = 0;
        } else {
            idx0 = 2;
            idx1 = 0;
            idx2 = 1;
        }
    }

    if (idx0 == 2) {
        f20 = dot2;
        f21 = obj->subData->val30[2];
        f22 = obj->subData->val40[2];
    } else if (idx0 == 1) {
        f20 = dot1;
        f21 = obj->subData->val30[1];
        f22 = obj->subData->val40[1];
    } else {
        f20 = dot0;
        f21 = obj->subData->val30[0];
        f22 = obj->subData->val40[0];
    }

    if (f20 > 0.0f) {
        obj->vecs[idx0] = stackVec;
        f21 = f22 - f21;
    } else {
        f21 = f21 + f22;
        obj->vecs[idx0].x = -stackVec.x;
        obj->vecs[idx0].y = -stackVec.y;
        obj->vecs[idx0].z = -stackVec.z;
    }

    /*
     * COP2 / VU0 vector outer products (cross products) to orthogonalize:
     * v2 = v0 x v1
     * v1 = v2 x v0
     */
    {
        f32 *v0 = (f32 *)&obj->vecs[idx0];
        f32 *v1 = (f32 *)&obj->vecs[idx1];
        f32 *v2 = (f32 *)&obj->vecs[idx2];
        v2[0] = v0[1] * v1[2] - v0[2] * v1[1];
        v2[1] = v0[2] * v1[0] - v0[0] * v1[2];
        v2[2] = v0[0] * v1[1] - v0[1] * v1[0];
        v2[3] = 0.0f;   /* vsub.w vf11,vf11,vf11 before vopmula/vopmsub.xyz; sqc2 stores w = 0 */
        v1[0] = v2[1] * v0[2] - v2[2] * v0[1];
        v1[1] = v2[2] * v0[0] - v2[0] * v0[2];
        v1[2] = v2[0] * v0[1] - v2[1] * v0[0];
        v1[3] = 0.0f;
    }

    obj->val44 = f21 + res;
}
