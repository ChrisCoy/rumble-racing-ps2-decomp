/* @orig func_001BF5E0 0x001BF5E0 */
#include "ps2types.h"

/* Callee declarations */
extern void spr_vif_flush(void);

/* Global pointers / structures */
extern void *D_001ED910[];
extern void *D_001ED950;

struct TargetCtx {
    u8 pad0[0x40];
    u32 field_40;
    u32 field_44;
    s32 field_48;
    s32 field_4c;
    s32 field_50;
    s32 field_54;
};

struct GlobalCtx {
    u8 pad0[0xc];
    void (**vtable)(void);
    u8 state;          /* 0x10 */
    u8 pad11[0xf];
    s32 field_20;
    s32 field_24;
};

_Static_assert(__builtin_offsetof(struct GlobalCtx, field_20) == 0x20, "20");

struct StackParams {
    s32 field_0;
    s32 field_4;
    s32 index1;
    s32 field_c;
    s32 index2;
    u32 field_14;
    u32 field_18;
    s32 saved_24;
};

/*
 * func_001BF5E0
 *
 * Saves context fields, initializes callback table and parameters,
 * processes indexed steps in a loop, and updates context metrics.
 */
void fx_mesh_grid_build_vif(struct TargetCtx *target) {
    struct GlobalCtx *ctx;
    struct StackParams sp;
    s32 saved_20;
    s32 i;
    s32 diff;
    void (**vt)(void);

    ctx = (struct GlobalCtx *)D_001ED950;
    sp.saved_24 = ctx->field_24;
    saved_20 = ctx->field_20;
    ctx->field_20 = target->field_48;
    ctx->field_24 = 500;
    spr_vif_flush();

    ctx->state = 2;
    ctx->vtable = (void (**)(void))&D_001ED910;
    vt = ctx->vtable;
    ((void (*)(void))vt[0])();

    vt = ctx->vtable;
    ((void (*)(void *))vt[3])(&sp);

    sp.field_0 = target->field_54 << 1;
    sp.field_4 = target->field_50 - 1;
    sp.field_c = target->field_50 - 1;
    sp.field_14 = target->field_40;
    sp.field_18 = target->field_44;

    for (i = 0; i < target->field_50 - 1; i++) {
        sp.index1 = i;
        sp.index2 = i;
        ((void (*)(void *))ctx->vtable[1])(&sp);
        spr_vif_flush();
    }

    diff = ctx->field_20 - target->field_48;
    target->field_4c = diff / 16;

    ctx->field_20 = saved_20;
    ctx->field_24 = sp.saved_24;
}
