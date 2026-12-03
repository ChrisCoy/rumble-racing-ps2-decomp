/* @orig func_0014BD20 0x0014BD20 */
#include "ps2types.h"

/* Unknown callees */
extern u32 math_rand_next_b(void);
extern void audio_play_3d_sfx(u16, void *, f32, f32);

struct UnknownSub {
    u8 pad0[0x38];
    f32 unk38;
    f32 unk3c;
};

struct ConfigEntry {
    u8 pad0[0x28];
    f32 unk28;
    f32 unk2c;
    f32 unk30;
    f32 unk34;
    f32 unk38;
    u8 pad3c[0xc];
};

extern struct ConfigEntry D_001EA780[];

struct TargetObj {
    u8 pad0[0x60];
    f32 pos[4];         /* 0x60 (VU0: all 4 lanes updated) */
    u8 pad70[0x10];
    f32 rot[4];         /* 0x80 */
    u8 pad90[0x40];
    u8 padD0[0x74];
    f32 unk144;         /* 0x144: flags / value */
    u8 pad148[0xc];
    f32 speed;          /* 0x154 */
};

struct OtherObj {
    u8 pad0[0xa8];
    struct {
        u8 pad0[0xc];
        struct TargetObj *subObj;
    } *unkA8;
    u8 padAC[0x1a];
    u8 state;           /* 0xc6 */
    u8 padC7[0x31];
    s32 index;          /* 0xf8 */
    s32 subIndex;       /* 0xfc */
    u8 pad100[0x4];
    u16 unk104;         /* 0x104 */
};

struct Context {
    u8 pad0[0xc];
    struct TargetObj *target; /* 0x0c */
    u8 pad10[0xc];
    u32 flags;                /* 0x1c */
    u8 pad20[0x20];
    struct OtherObj *other;   /* 0x40 */
};

_Static_assert(__builtin_offsetof(struct TargetObj, speed) == 0x154, "154");
_Static_assert(__builtin_offsetof(struct TargetObj, rot) == 0x80, "80");
_Static_assert(__builtin_offsetof(struct OtherObj, index) == 0xF8, "f8");
_Static_assert(__builtin_offsetof(struct OtherObj, unk104) == 0x104, "104");
_Static_assert(__builtin_offsetof(struct Context, other) == 0x40, "40");

/* random float in [0,1): mantissa bits OR'd into 1.0f (bit pattern), minus 1 */
static inline f32 rand01(void) {
    union { u32 u; f32 f; } b;
    b.u = (math_rand_next_b() & 0x007FFFFF) | 0x3F800000;
    return b.f - 1.0f;
}

/* Vector float union helper for COP2/VU operations */
typedef union {
    f32 f[4];
    u128 q;
} __attribute__((aligned(16))) Vec4;

static inline void vu0_madd_inplace(void *dst, const void *src, f32 s) {
    f32 *d = (f32 *)dst;
    const f32 *a = (const f32 *)src;
    s32 i;
    for (i = 0; i < 4; i++) d[i] = d[i] + a[i] * s;
}

/**
 * func_0014BD20 - Updates collision/reaction physics between context target and other object.
 */
void actor_prop_apply_launch_impulse(struct Context *ctx) {
    struct OtherObj *other;
    struct OtherObj *subOther;
    struct TargetObj *target;
    struct TargetObj *otherTarget;
    struct ConfigEntry *cfg;
    f32 speedDiff;
    f32 factor;
    f32 r0, r1, r2, r3;
    Vec4 vAcc;

    if (!ctx) return;
    other = ctx->other;
    if (!other || other->state != 2) {
        return;
    }

    target = ctx->target;
    if (((*(u32 *)&target->unk144) & 1) != 0 || other->subIndex < 0) {
        return;
    }

    subOther = (struct OtherObj *)(u32)other->index;
    if (!subOther) {
        return;
    }

    if (subOther->state != 1 && subOther->state != 7) {
        return;
    }

    subOther = (struct OtherObj *)(u32)other->index;
    otherTarget = subOther->unkA8->subObj;
    speedDiff = otherTarget->speed;

    if (speedDiff <= 0.7509328f) {
        return;
    }

    if (target->speed >= 0.3125f) {
        f32 dot = otherTarget->pos[1] * target->pos[1]
                + otherTarget->pos[0] * target->pos[0]
                + otherTarget->pos[2] * target->pos[2];
        if (dot == 0.0f) {
            return;
        }
    }

    cfg = &D_001EA780[other->subIndex];

    if (speedDiff <= 3.754664f) {
        factor = (speedDiff - 0.7509328f) / 3.0037313f;
    } else {
        factor = 1.0f;
    }

    factor *= cfg->unk38;

    r0 = rand01();
    target->pos[1] += factor * (cfg->unk28 * 1.25f + cfg->unk2c * r0);

    /* COP2 vector MAC: target->pos += (factor * 1.3f) * otherTarget->pos */
    vu0_madd_inplace(target->pos, otherTarget->pos, factor * 1.3f);

    r1 = rand01();
    vAcc.f[0] = cfg->unk30 + cfg->unk34 * r1;

    r2 = rand01();
    vAcc.f[1] = cfg->unk30 + cfg->unk34 * r2;

    r3 = rand01();
    vAcc.f[2] = cfg->unk30 + cfg->unk34 * r3;
    vAcc.f[3] = 0.0f;

    /* COP2 vector MAC: target->rot += factor * vAcc */
    vu0_madd_inplace(target->rot, vAcc.f, factor);

    ctx->flags |= 0x02000000;
    audio_play_3d_sfx(other->unk104, (u8 *)ctx->target + 0xd0, 1.0f, 1.0f);
}
