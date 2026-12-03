/* @orig func_00116130 0x00116130 */
#include "ps2types.h"

/* Forward declarations of callees */
extern f32 __ieee754_acosf(f32 x); /* func_00113818 */
extern s32 matherr(void *ctx); /* func_00115940 */
extern f32 libm_fabsf(f32 arg); /* func_00115D28 */
extern s32 libm_isnanf(f32 arg); /* func_00115E30 */
extern s32 *libc_get_reent(void); /* func_00117AB8 */
extern f32 dptofp(u64 arg); /* func_0011F5B0 */
extern u64 fptodp(f32 arg); /* func_001201A8 */

/* Global variables */
extern s32 D_001E7008;
extern char D_001E7068[];

struct Context_00116130 {
    s32 field_0;
    char *name;
    u64 field_8;
    u64 field_10;
    u64 field_18;
    s32 field_20;
};

/*
 * func_00116130
 *
 * Checks state variables and thresholds before initializing and processing
 * a context structure on the stack. Returns the result of func_00113818.
 */
f32 acosf(f32 param_1) {
    f32 ret;
    s32 state;
    struct Context_00116130 ctx;

    ret = __ieee754_acosf(param_1);
    state = D_001E7008;

    if (state != -1) {
        if (libm_isnanf(param_1) == 0) {
            if (1.0f < libm_fabsf(param_1)) {
                ctx.field_0 = 1;
                ctx.name = D_001E7068;
                ctx.field_20 = 0;
                ctx.field_8 = fptodp(param_1);
                ctx.field_18 = 0;
                ctx.field_10 = ctx.field_8;

                if (state == 2 || matherr(&ctx) == 0) {
                    s32 *ptr = libc_get_reent();
                    *ptr = 0x21;
                }

                if (ctx.field_20 != 0) {
                    s32 *ptr = libc_get_reent();
                    *ptr = ctx.field_20;
                }

                return dptofp(ctx.field_18);
            }
        }
    }

    return ret;
}
