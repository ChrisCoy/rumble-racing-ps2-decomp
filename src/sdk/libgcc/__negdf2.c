/* @orig func_0011F548 0x0011F548 */
#include "ps2types.h"

extern void __unpack_d(const u64 *in, u8 *out);
extern u64 __pack_d(u8 *src);

u64 __negdf2(u64 a)
{
    u64 da = a;
    u8 pa[0x20];
    __unpack_d(&da, pa);
    *(u32 *)(pa + 4) = (*(u32 *)(pa + 4) < 1u) ? 1u : 0u;
    return __pack_d(pa);
}
