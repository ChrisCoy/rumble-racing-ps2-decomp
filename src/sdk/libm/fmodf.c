/* @orig func_00116330 0x00116330 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern f32 __ieee754_fmodf(f32 x, f32 y); /* func_00113FE8 */
extern s32 matherr(void *arg); /* func_00115940 */
extern s32 libm_isnanf(f32 arg); /* func_00115E30 */
extern s32 *libc_get_reent(void); /* func_00117AB8 */
extern f32 dptofp(u64 arg); /* func_0011F5B0 */
extern u64 fptodp(f32 arg); /* func_001201A8 */

/*
 * Global variables
 */
extern s32 D_001E7008;
extern const char D_001E7078[];
extern u64 D_001E7080;

struct MathContext {
    s32 id;
    const char *name;
    u64 arg1;
    u64 arg2;
    u64 result;
    s32 status;
};

/*
 * func_00116330 (fmodf)
 * Calculates floating-point remainder of x / y with math error handling.
 */
f32 fmodf(f32 x, f32 y) {
    struct MathContext ctx;
    f32 default_ret;

    default_ret = __ieee754_fmodf(x, y);

    if (D_001E7008 != -1 && libm_isnanf(y) == 0 && libm_isnanf(x) == 0 && y == 0.0f) {
        ctx.id = 1;
        ctx.name = D_001E7078;
        ctx.status = 0;
        ctx.arg1 = fptodp(x);
        ctx.arg2 = fptodp(y);

        if (D_001E7008 == 0) {
            ctx.result = fptodp(x);
        } else {
            ctx.result = D_001E7080;
        }

        if (D_001E7008 == 2 || matherr(&ctx) == 0) {
            *libc_get_reent() = 0x21;
        }

        if (ctx.status != 0) {
            *libc_get_reent() = ctx.status;
        }

        return dptofp(ctx.result);
    }

    return default_ret;
}
