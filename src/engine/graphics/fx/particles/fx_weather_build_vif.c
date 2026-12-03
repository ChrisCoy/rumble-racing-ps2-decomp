/* @orig func_001CAC40 0x001CAC40 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void spr_vif_flush(void);

/*
 * Global / pointer references
 * At 0x001CAC58: lw $s1, -0x3da0($gp) -> pointer to a structure/context
 * 0x001F0000 - 0x26d0 = 0x001ED930 -> table of function pointers
 */
extern void *D_001ED930[];
extern void *D_001CAC58_gp; /* Placeholder for gp relative if accessed via global pointer */

/*
 * func_001CAC40:
 * Saves previous state in the context struct if param_2 (s2) is non-zero,
 * installs param_2 and param_3 into the context, performs calls to
 * func_001C0530 and vtable methods from 0x001ED930, calculates delta
 * / 16 (arithmetic right shift by 4 with rounding for negatives),
 * restores previous state, and returns the computed delta (or 0).
 *
 * Notice the standard R5900 64-bit/128-bit prologue/epilogue instructions:
 * sd $ra, 0x40($sp) / sd $s3, 0x30($sp) / sd $s2, 0x20($sp) / sd $s1, 0x10($sp) / sd $s0, 0x00($sp)
 * which disassembled oddly with generic MIPS disassemblers (ext, dpa.w.ph, ld.b, aver_u.h).
 * Also notice the MMI/R5900 move instructions:
 * 001CAC5C: 70a09628 -> mfhi1 / mflo1 or similar 64-bit register manipulation,
 * moving $a1 to $s2, $a0 to $s3, etc.
 */

struct Context {
    u8 pad0[12];
    void (**vtable)(void); /* 0x0C */
    u8 flag;              /* 0x10 */
    u8 pad11[15];
    s32 val20;            /* 0x20 */
    s32 val24;            /* 0x24 */
};

extern struct Context *D_001ED950; /* Represents the context pointer from GP */

s32 fx_weather_build_vif(u32 arg0, s32 arg1, s32 arg2) {
    struct Context *ctx;
    s32 saved_val20 = 0;
    s32 saved_val24;
    s32 result = 0;

    ctx = D_001ED950;

    if (arg1 != 0) {
        saved_val24 = ctx->val24;
        saved_val20 = ctx->val20;
        ctx->val20 = arg1;
        ctx->val24 = arg2;
    }

    spr_vif_flush();

    ctx->flag = 4;
    ctx->vtable = (void (**)(void))D_001ED930;

    /* Call first virtual method */
    ctx->vtable[0]();

    /* Call second virtual method */
    ((void (*)(u32))ctx->vtable[1])(arg0);

    spr_vif_flush();

    if (arg1 != 0) {
        s32 diff = ctx->val20 - arg1;
        result = diff / 16;
        ctx->val20 = saved_val20;
        ctx->val24 = saved_val24;
    }

    return result;
}
