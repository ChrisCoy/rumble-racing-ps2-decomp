/* @orig func_0011A758 0x0011A758 */
#include "ps2types.h"

extern u64 _b2d(void *bignum, s32 *pShift);
extern u64 dpdiv(u64 a, u64 b);

u64 _ratio(u8 *a0, u8 *a1)
{
    s32 ka, kb;
    u64 da = _b2d(a0, &ka);
    u64 db = _b2d(a1, &kb);
    s32 k = ((*(s32 *)(a0 + 0x10) - *(s32 *)(a1 + 0x10)) << 5) + (ka - kb);
    u32 exp_adj = (u32)k << 20;
    if (k > 0) {
        u32 hi = (u32)(da >> 32) + exp_adj;
        da = ((u64)hi << 32) | (u32)da;
    } else {
        u32 hi = (u32)(db >> 32) - exp_adj;
        db = ((u64)hi << 32) | (u32)db;
    }
    return dpdiv(da, db);
}
