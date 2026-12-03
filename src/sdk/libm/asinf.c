/* @orig func_00116230 0x00116230 */
#include "ps2types.h"

/*
 * Evaluates a condition on float argument (param_1) related to global state D_001E7008 (such as asinf/math error handling).
 * If valid and out of domain (> 1.0f), prepares an error/exception record structure on stack and reports it.
 */

extern s32 D_001E7008;
extern u8 D_001E7070[];

extern f32 __ieee754_asinf(f32 x); /* func_00113C48 */
extern s32 libm_isnanf(f32); /* func_00115E30 */
extern f32 libm_fabsf(f32); /* func_00115D28 */
extern s64 fptodp(f32); /* func_001201A8 */
extern s32 matherr(void *); /* func_00115940 */
extern s32 *libc_get_reent(void); /* func_00117AB8 */
extern f32 dptofp(s64); /* func_0011F5B0 */

struct ExceptionRecord {
    s32 type;
    void *name;
    s64 val1;
    s64 val2;
    s64 val3;
    s32 errCode;
};

f32 asinf(f32 arg0) {
    f32 defaultRet;
    s32 mode;
    struct ExceptionRecord record;

    defaultRet = __ieee754_asinf(arg0);
    mode = D_001E7008;

    if (mode != -1) {
        if (libm_isnanf(arg0) == 0) {
            if (1.0f < libm_fabsf(arg0)) {
                record.type = 1;
                record.name = (void *)D_001E7070;
                record.errCode = 0;
                record.val1 = fptodp(arg0);
                record.val3 = 0;
                record.val2 = record.val1;

                if (mode == 2 || matherr(&record) == 0) {
                    *libc_get_reent() = 0x21;
                }

                if (record.errCode != 0) {
                    *libc_get_reent() = record.errCode;
                }

                return dptofp(record.val3);
            }
        }
    }

    return defaultRet;
}
