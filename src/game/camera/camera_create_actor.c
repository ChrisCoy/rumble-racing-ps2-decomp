/* @orig func_00154070 0x00154070 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void *actor_create(void *param);
extern s32 actor_static_dispatch(u32 op, void *param_2, void *param_3, s32 param_4);

/*
 * Structure prepared on the stack and passed by pointer to func_0016C150.
 * Frame size: 0x60 (96 bytes).
 * Struct base at sp + 0x20.
 *
 * Layout relative to sp + 0x20:
 *   +0x00 (sp+0x20): callback function pointer (func_00153F90)
 *   +0x04 (sp+0x24): 0
 *   +0x08 (sp+0x28): pointer to sub-struct at sp+0x30
 *   +0x0C (sp+0x2C): 0
 *
 * Sub-struct at sp + 0x30 (offset +0x10):
 *   +0x10 (sp+0x30): u32 flags/value = 0x4000
 *   +0x14 (sp+0x34): u8  type = 10
 *   +0x15..0x17 (sp+0x35..0x37): padding/zeros
 *   +0x18 (sp+0x38): 0
 *   +0x1C (sp+0x3C): 0
 *   +0x20 (sp+0x40): 0
 *   +0x24 (sp+0x44): 0x0080000C
 *   +0x28 (sp+0x48): s16 = 100
 *   +0x2A (sp+0x4A): s16 = 0
 *   +0x2C (sp+0x4C): 6 bytes of 0 (sp+0x4C..0x51)
 *   +0x32 (sp+0x52): s16 = 0
 *   +0x34 (sp+0x54): context/object pointer (param_1 / s0)
 *   +0x38 (sp+0x58): float 0.25f (0x3E800000)
 */

struct SubConfig {
    u32 flags;          /* +0x00 (sp+0x30) = 0x4000 */
    u8  id;             /* +0x04 (sp+0x34) = 10 */
    u8  pad[3];         /* +0x05 (sp+0x35) */
    u32 unk_08;         /* +0x08 (sp+0x38) = 0 */
    u32 unk_0C;         /* +0x0C (sp+0x3C) = 0 */
    u32 unk_10;         /* +0x10 (sp+0x40) = 0 */
    u32 mode;           /* +0x14 (sp+0x44) = 0x0080000C */
    s16 count;          /* +0x18 (sp+0x48) = 100 */
    s16 unk_1A;         /* +0x1A (sp+0x4A) = 0 */
    u8  flags_bytes[6]; /* +0x1C (sp+0x4C..0x51) = {0} */
    s16 unk_22;         /* +0x22 (sp+0x52) = 0 */
    void *owner;        /* +0x24 (sp+0x54) = param_1 */
    f32 scale;          /* +0x28 (sp+0x58) = 0.25f (0x3E800000) */
};

struct InitParams {
    void (*callback)(void);     /* +0x00 (sp+0x20) */
    u32 unk_04;                 /* +0x04 (sp+0x24) */
    struct SubConfig *sub;      /* +0x08 (sp+0x28) */
    u32 unk_0C;                 /* +0x0C (sp+0x2C) */
    struct SubConfig config;    /* +0x10 (sp+0x30) */
};

/*
 * func_00154070:
 * Initializes a parameters structure on the stack and registers/creates
 * a sub-system instance via func_0016C150, storing the handle at offset 0x5D4.
 */
void camera_create_actor(u8 *obj)
{
    /* One local so the GCC frame is 0x50 + 2 saved regs = 0x60 like the original (callees see the same stale
     * stack below it); GCC keeps its saved registers at the top, so the block sits at sp+0x10 (orig sp+0x20). */
    u8 area[0x50] __attribute__((aligned(8)));
    struct InitParams *pp = (struct InitParams *)(area + 0x10);
#define params (*pp)

    params.callback = actor_static_dispatch;
    params.unk_04 = 0;
    params.sub = &params.config;
    params.unk_0C = 0;

    params.config.flags = 0x4000;
    params.config.id = 10;
    params.config.flags_bytes[1] = 0;
    params.config.flags_bytes[0] = 0;
    params.config.flags_bytes[2] = 0;
    params.config.flags_bytes[5] = 0;
    params.config.flags_bytes[3] = 0;
    params.config.flags_bytes[4] = 0;
    params.config.unk_22 = 0;
    params.config.mode = 0x0080000C;
    params.config.count = 100;
    params.config.unk_1A = 0;
    params.config.owner = obj;
    params.config.scale = 0.25f;
    params.config.unk_08 = 0;
    params.config.unk_0C = 0;
    params.config.unk_10 = 0;

    *(void **)(obj + 0x5D4) = actor_create(&params);
#undef params
}
