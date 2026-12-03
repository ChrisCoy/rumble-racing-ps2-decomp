/* @orig func_0011B450 0x0011B450 */
#include "ps2types.h"

/* Structure forward declarations */
typedef struct TargetStruct TargetStruct;
typedef struct ContextStruct ContextStruct;

struct TargetStruct {
    u8 pad0[0x38];
    s32 state;       /* 0x38 */
};

struct ContextStruct {
    u8 pad0[0x54];
    TargetStruct *target; /* 0x54 */
};

/* Global pointer at 0x001dc34c (0x1e0000 - 0x3cb4 = 0x001dc34c) */
extern TargetStruct *_impure_ptr;

/* Function prototypes */
s32 vfprintf(ContextStruct *ctx, u32 param2, u32 param3);
extern void __sinit(TargetStruct *obj);
extern s32 _vfprintf_r(TargetStruct *target, ContextStruct *ctx, u32 param2, u32 param3);

/**
 * func_0011B450 - Ensures context has a valid target structure initialized,
 * then dispatches to func_0011B4C8.
 *
 * @param ctx: Pointer to ContextStruct ($s0 / $a0)
 * @param param2: Generic parameter ($s1 / $a1)
 * @param param3: Generic parameter ($s2 / $a2)
 */
s32 vfprintf(ContextStruct *ctx, u32 param2, u32 param3)
{
    TargetStruct *target = ctx->target;

    if (target == NULL) {
        target = _impure_ptr;
        ctx->target = target;
    }

    if (target->state == 0) {
        __sinit(target);
    }

    return _vfprintf_r(ctx->target, ctx, param2, param3);
}
