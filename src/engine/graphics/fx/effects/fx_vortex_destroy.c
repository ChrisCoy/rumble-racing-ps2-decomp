/* @orig func_001709C0 0x001709C0 */
#include "ps2types.h"

extern void heap_free(u32 ptr); /* func_00121230 */
extern u32 D_00000FF0;

struct SubObj {
    u8 pad_00[0x0C];
    u32 flags_0c;     /* 0x0C */
    u8 pad_10[0x0C];
    u32 flags_1c;     /* 0x1C */
};

struct TargetObj {
    u8 pad_00[0x50];
    struct SubObj *obj_50; /* 0x50 */
    struct SubObj *obj_54; /* 0x54 */
    struct SubObj *obj_58; /* 0x58 */
    struct SubObj *obj_5c; /* 0x5C */
    struct SubObj *obj_60; /* 0x60 */
};

/*
 * func_001709C0:
 * Clears bit 0 of flags_1c on obj_50, sets bit 29 (0x20000000) of flags_0c
 * on obj_58, obj_5c, obj_54, and obj_60, calls func_00121230, and clears D_00000FF0.
 */
void fx_vortex_destroy(struct TargetObj *obj)
{
    struct SubObj *sub;

    sub = obj->obj_50;
    if (sub != NULL) {
        sub->flags_1c &= ~1;
    }

    sub = obj->obj_58;
    if (sub != NULL) {
        sub->flags_0c |= 0x20000000;
    }

    sub = obj->obj_5c;
    if (sub != NULL) {
        sub->flags_0c |= 0x20000000;
    }

    sub = obj->obj_54;
    if (sub != NULL) {
        sub->flags_0c |= 0x20000000;
    }

    sub = obj->obj_60;
    if (sub != NULL) {
        sub->flags_0c |= 0x20000000;
    }

    heap_free((u32)obj); /* $a0 still holds obj */
    D_00000FF0 = 0;
}
