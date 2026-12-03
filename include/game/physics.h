#ifndef READABLE_PHYSICS_H
#define READABLE_PHYSICS_H

#include "ps2types.h"

/*
 * Rigid-body physics object (0x180 bytes, 0x00148380..0x00148FB0).
 *
 * Types only: headers under include/ are not alias-mapped by
 * ps2tr/names.py, so extern declarations stay in each .c file.
 */

#define PHYS_BODY_SIZE             0x180

#define PHYS_FLAG_STATIC           0x00000001u
#define PHYS_FLAG_POS_IMPULSE      0x01000000u
#define PHYS_FLAG_SLEEPING         0x40000000u
#define PHYS_FLAG_LOCAL_TORQUE     0x80000000u

typedef struct PhysVec4 {
    f32 x, y, z, w;
} PhysVec4;

typedef struct PhysMat4 {
    PhysVec4 row[4];
} PhysMat4;

typedef struct PhysBoxBounds {
    u8  pad_00[0x10];
    f32 min_x;
    f32 max_x;
    f32 min_y;
    f32 max_y;
    f32 min_z;
    f32 max_z;
} PhysBoxBounds;

typedef struct PhysBodyConfig {
    f32      mass;         /* +0x00 */
    f32      unk_04;       /* +0x04 */
    f32      gravity;      /* +0x08 */
    f32      unk_0C;       /* +0x0C */
    f32      unk_10;       /* +0x10 */
    u32      flags;        /* +0x14 */
    u32      pad_18[2];    /* +0x18 */
    PhysVec4 com_offset;   /* +0x20 */
    union {
        f32            radius; /* +0x30: sphere/cylinder radius */
        PhysBoxBounds *bounds; /* +0x30: box AABB extents */
    };
    f32      cyl_y0;       /* +0x34: cylinder bottom Y */
    f32      cyl_y1;       /* +0x38: cylinder top Y */
} PhysBodyConfig;

typedef struct PhysBody {
    PhysVec4 force;          /* +0x000: accumulated linear force */
    PhysVec4 torque;         /* +0x010: accumulated world torque */
    PhysVec4 prev_torque;    /* +0x020 */
    PhysVec4 local_torque;   /* +0x030: body-space torque (when PHYS_FLAG_LOCAL_TORQUE) */
    PhysVec4 pos_impulse;    /* +0x040: direct position correction (when PHYS_FLAG_POS_IMPULSE) */
    PhysVec4 unk_50;         /* +0x050 */
    PhysVec4 velocity;       /* +0x060: linear velocity */
    PhysVec4 unk_70;         /* +0x070 */
    PhysVec4 ang_velocity;   /* +0x080: angular velocity */
    PhysVec4 unk_90;         /* +0x090 */
    PhysMat4 transform;      /* +0x0A0..+0x0DF: 3x3 orientation + pos at row[3] (+0xD0) */
    PhysVec4 com_offset;     /* +0x0E0 */
    PhysVec4 unk_F0;         /* +0x0F0 */
    PhysVec4 world_com;      /* +0x100 */
    PhysVec4 gravity_force;  /* +0x110: (0, -mass * gravity, 0, 0) */
    f32      inv_inertia_x;  /* +0x120 */
    f32      inv_inertia_y;  /* +0x124 */
    f32      inv_inertia_z;  /* +0x128 */
    u32      pad_12C;        /* +0x12C */
    f32      inertia_x;      /* +0x130 */
    f32      inertia_y;      /* +0x134 */
    f32      inertia_z;      /* +0x138 */
    u32      pad_13C;        /* +0x13C */
    void   (*step_fn)(void *, f32); /* +0x140: per-shape velocity/inertia step */
    u32      flags;          /* +0x144: PHYS_FLAG_* */
    f32      inertia_norm;   /* +0x148: |inertia| */
    f32      unk_14C;        /* +0x14C */
    f32      unk_150;        /* +0x150 */
    f32      unk_154;        /* +0x154 */
    f32      gravity;        /* +0x158 */
    f32      unk_15C;        /* +0x15C */
    f32      weight;         /* +0x160: mass * gravity (also sleep wake threshold) */
    f32      mass;           /* +0x164 */
    f32      unk_168;        /* +0x168 */
    f32      unk_16C;        /* +0x16C */
    f32      unk_170;        /* +0x170 */
    f32      unk_174;        /* +0x174 */
    u32      pad_178[2];     /* +0x178..+0x17F */
} PhysBody;

_Static_assert(sizeof(PhysBody) == PHYS_BODY_SIZE, "PhysBody size");
_Static_assert(__builtin_offsetof(PhysBody, torque) == 0x010, "PhysBody.torque");
_Static_assert(__builtin_offsetof(PhysBody, local_torque) == 0x030, "PhysBody.local_torque");
_Static_assert(__builtin_offsetof(PhysBody, velocity) == 0x060, "PhysBody.velocity");
_Static_assert(__builtin_offsetof(PhysBody, ang_velocity) == 0x080, "PhysBody.ang_velocity");
_Static_assert(__builtin_offsetof(PhysBody, transform) == 0x0A0, "PhysBody.transform");
_Static_assert(__builtin_offsetof(PhysBody, inv_inertia_x) == 0x120, "PhysBody.inv_inertia_x");
_Static_assert(__builtin_offsetof(PhysBody, inertia_x) == 0x130, "PhysBody.inertia_x");
_Static_assert(__builtin_offsetof(PhysBody, step_fn) == 0x140, "PhysBody.step_fn");
_Static_assert(__builtin_offsetof(PhysBody, flags) == 0x144, "PhysBody.flags");
_Static_assert(__builtin_offsetof(PhysBody, inertia_norm) == 0x148, "PhysBody.inertia_norm");
_Static_assert(__builtin_offsetof(PhysBody, weight) == 0x160, "PhysBody.weight");
_Static_assert(__builtin_offsetof(PhysBody, mass) == 0x164, "PhysBody.mass");

#endif /* READABLE_PHYSICS_H */
