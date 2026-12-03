/* @orig func_0010ACE0 0x0010ACE0 */
#include "ps2types.h"

s32 ftoi(u64 d)
{
    s32 exp = (s32)((d << 1) >> 53) - 0x433;
    u64 mant;
    if (exp < -53) {
        return 0;
    }
    if (exp >= 13) {
        return 9999;
    }
    mant = ((d << 12) >> 12) | (1ULL << 52);
    if (exp < 0) {
        s32 sh = (-exp) - 2;
        mant >>= sh;
        if ((mant & 3ULL) == 3ULL) {
            mant = (mant >> 2) + 1ULL;
        } else {
            mant >>= 2;
        }
    } else {
        mant <<= exp;
    }
    return (s32)mant;
}
