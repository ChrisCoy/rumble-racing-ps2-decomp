/* @orig func_0011EA40 0x0011EA40 */
#include "ps2types.h"

void __unpack_d(const u64 *in, u8 *out)
{
    u64 v = *in;
    u64 frac = v & 0x000fffffffffffffULL;
    u32 exp = (u32)((v >> 52) & 0x7ffu);
    *(u32 *)(out + 4) = (u32)(v >> 63);
    if (exp == 0u) {
        *(u32 *)out = 2u;
        return;
    }
    if (exp == 0x7ffu) {
        if (frac == 0ULL) {
            *(u32 *)out = 4u;
            return;
        }
        *(u32 *)out = (frac & (1ULL << 51)) ? 1u : 0u;
        *(u64 *)(out + 0x10) = frac;
        return;
    }
    *(u64 *)(out + 0x10) = (frac << 8) | (1ULL << 60);
    *(s32 *)(out + 8) = (s32)exp - 0x3ff;
    *(u32 *)out = 3u;
}
