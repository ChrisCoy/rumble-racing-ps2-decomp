/* @orig func_00116470 0x00116470 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern f32 __ieee754_logf(f32 x); /* func_00114238 */
extern s32 matherr(void *sp); /* func_00115940 */
extern s32 libm_isnanf(f32 val); /* func_00115E30 */
extern s32 *libc_get_reent(void); /* func_00117AB8 */
extern u64 dpsub(s32 a0, u64 a1); /* func_0011ED78 */
extern f32 dptofp(u64 a0); /* func_0011F5B0 */
extern u64 fptodp(f32 val); /* func_001201A8 */

/*
 * External data
 */
extern s32 D_001E7008;
extern u8 D_001E7088[];
extern u64 D_001E7090;
extern u64 D_001E7000;

/*
 * Math / logf domain validation and error reporting helper
 */
f32 logf(f32 x) {
    struct {
        s32 kind;
        void *p_data;
        u64 val1;
        u64 val2;
        u64 val3;
        s32 err;
    } ctx;
    s32 mode;
    f32 ret;

    ret = __ieee754_logf(x);
    mode = D_001E7008;
    if (mode == -1) {
        return ret;
    }

    if (libm_isnanf(x) != 0) {
        return ret;
    }

    if (x > 0.0f) {
        return ret;
    }

    ctx.err = 0;
    ctx.p_data = (void *)D_001E7088;
    ctx.val1 = fptodp(x);
    ctx.val2 = ctx.val1;

    if (mode == 0) {
        ctx.val3 = D_001E7090;
    } else {
        ctx.val3 = dpsub(0, D_001E7000);
    }

    if (x == 0.0f) {
        ctx.kind = 2;
        if (D_001E7008 == 2) {
            *libc_get_reent() = 0x22;
        } else {
            if (matherr(&ctx) == 0) {
                *libc_get_reent() = 0x21;
            }
        }
    } else {
        ctx.kind = 1;
        if (D_001E7008 == 2) {
            *libc_get_reent() = 0x21;
        } else {
            if (matherr(&ctx) == 0) {
                *libc_get_reent() = 0x21;
            }
        }
    }

    if (ctx.err != 0) {
        *libc_get_reent() = ctx.err;
    }

    return dptofp(ctx.val3);
}
