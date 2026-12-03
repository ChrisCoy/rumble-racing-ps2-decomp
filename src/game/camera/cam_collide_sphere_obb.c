/* @orig func_00157080 0x00157080 */
#include "ps2types.h"

typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct ObjectA {
    u8 pad0[0x40];
    Vector4 pos;     /* 0x40 */
    u8 pad1[0x24];
    f32 radius;      /* 0x74 */
} ObjectA;

typedef struct ObjectBSub {
    u8 pad[0x40];
    f32 extents[3];  /* 0x40: x, 0x44: y, 0x48: z */
} ObjectBSub;

typedef struct ObjectB {
    u8 pad0[0x10];
    Vector4 axes[3];     /* 0x10, 0x20, 0x30 */
    u8 pad1[0x10];
    Vector4 pos;         /* 0x50 */
    u8 pad2[0x20];
    ObjectBSub *sub;     /* 0x80 */
} ObjectB;

/* The original never writes $a2, and the original 0015ADB0 used $a2 (= out_vec) right after
   the jal (paddub v0,a2,zero at 0015B42C). Every return re-materialises $a2 = out_vec
   (0015ADB0 is C now and passes sp+0xD0 explicitly; kept so a mixed build with the naked 0015ADB0 still works). */
#define RET_KEEP_A2(val) do { register Vector4 *keep_a2 __asm__("$6") = out_vec;                               __asm__ volatile("" :: "r"(keep_a2)); return (val); } while (0)

s32 cam_collide_sphere_obb(ObjectA *a, ObjectB *b, Vector4 *out_vec, f32 *out_depth) {
    f32 radius = 0.5f * a->radius;
    f32 extents[3];
    s32 max_idx, o0, o1;
    f32 sec_extent;
    Vector4 diff;
    f32 proj;
    f32 half_seg;
    f32 scalar;
    Vector4 delta;
    f32 dist_sq, dist, depth;

    extents[0] = b->sub->extents[0];
    extents[1] = b->sub->extents[1];
    extents[2] = b->sub->extents[2];

    if (extents[0] <= extents[1]) {
        if (extents[1] <= extents[2]) {
            max_idx = 2; o0 = 0; o1 = 1;
        } else {
            max_idx = 1; o0 = 0; o1 = 2;
        }
    } else {
        if (extents[0] <= extents[2]) {
            max_idx = 2; o0 = 0; o1 = 1;
        } else {
            max_idx = 0; o0 = 1; o1 = 2;
        }
    }

    sec_extent = (extents[o0] <= extents[o1]) ? extents[o1] : extents[o0];

    diff.x = a->pos.x - b->pos.x;
    diff.y = a->pos.y - b->pos.y;
    diff.z = a->pos.z - b->pos.z;
    diff.w = a->pos.w - b->pos.w;

    proj = ((diff.z * b->axes[max_idx].z) + (diff.x * b->axes[max_idx].x + diff.y * b->axes[max_idx].y)) +
           diff.w * b->axes[max_idx].w;

    half_seg = extents[max_idx] - sec_extent;
    if (proj > half_seg) {
        scalar = half_seg;
    } else if (proj < (sec_extent - extents[max_idx])) {
        scalar = sec_extent - extents[max_idx];
    } else {
        scalar = proj;
    }

    delta.x = diff.x - b->axes[max_idx].x * scalar;
    delta.y = diff.y - b->axes[max_idx].y * scalar;
    delta.z = diff.z - b->axes[max_idx].z * scalar;
    delta.w = diff.w - b->axes[max_idx].w * scalar;

    dist_sq = (delta.z * delta.z + (delta.x * delta.x + delta.y * delta.y)) + delta.w * delta.w;
    dist = ps2_sqrtf(dist_sq);
    if (dist > 1.0e-6f) {
        f32 inv_dist = 1.0f / dist;
        delta.x *= inv_dist;
        delta.y *= inv_dist;
        delta.z *= inv_dist;
        delta.w *= inv_dist;
    }

    depth = (radius + sec_extent) - dist;
    *out_depth = depth;

    if (depth > 0.0f) {
        out_vec->x = delta.x * depth;
        out_vec->y = delta.y * depth;
        out_vec->z = delta.z * depth;
        out_vec->w = delta.w * depth;
        RET_KEEP_A2(1);
    }

    RET_KEEP_A2(0);
}
