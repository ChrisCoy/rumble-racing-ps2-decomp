/* @orig func_001CF970 0x001CF970 */
#include "ps2types.h"

/*
 * func_001CF970
 *
 * Address: 0x001CF970
 * Sets up a structure/context, invokes callbacks through a function table at 0x001ED900,
 * and records the difference between context pointer values scaled by 16 into offset 0x1328.
 */

extern s32 spr_vif_flush(void); /* func_001C0530 */
extern u8* D_FFFFC260; /* -0x3da0($gp) */

void decal_strip_pack_vif(u8 *param_1, s32 param_2, u32 param_3, u32 param_4, u32 param_5)
{
    u8 *obj;
    u8 *gpStruct;
    u32 saved_20;
    u32 saved_24;
    u32 stack_args[11];
    void (**vtable)(void);
    s32 diff;

    obj = *(u8 **)(param_1 + 0x23fa8);
    if (param_2 < 4) {
        *(s32 *)(obj + 0x1328) = 0;
        return;
    }

    gpStruct = (u8 *)D_FFFFC260;
    saved_24 = *(u32 *)(gpStruct + 0x24);
    saved_20 = *(u32 *)(gpStruct + 0x20);

    *(u8 **)(gpStruct + 0x20) = obj + 0x60;
    *(s32 *)(gpStruct + 0x24) = 0x12c;

    spr_vif_flush();

    *(u8 *)(gpStruct + 0x10) = 1;

    vtable = (void (**)(void))0x001ED900;
    *(void (***)(void))(gpStruct + 0xc) = vtable;

    (*(void (***)(void))(gpStruct + 0xc))[0]();

    ((void (*)(void *))(*(void (***)(void))(gpStruct + 0xc))[3])(stack_args);

    stack_args[0] = (u32)param_2;
    stack_args[7] = param_3;
    stack_args[8] = param_4;
    stack_args[9] = param_5;

    ((void (*)(void *))(*(void (***)(void))(gpStruct + 0xc))[1])(stack_args);

    spr_vif_flush();

    diff = (s32)(*(u8 **)(gpStruct + 0x20) - (obj + 0x60));
    if (diff < 0) {
        diff += 0xf;
    }
    *(s32 *)(obj + 0x1328) = diff >> 4;

    *(u32 *)(gpStruct + 0x20) = saved_20;
    *(u32 *)(gpStruct + 0x24) = saved_24;
}
