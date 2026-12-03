/* @orig func_0011F308 0x0011F308 */
#include "ps2types.h"

extern void __unpack_d(const u64 *in, u8 *out);
extern s32 __fpcmp_parts_d(u8 *a, u8 *b);

s32 dpcmp(u64 a, u64 b)
{
    u64 da = a;
    u64 db = b;
    u8 pa[0x20];
    u8 pb[0x20];
    __unpack_d(&da, pa);
    __unpack_d(&db, pb);
    return __fpcmp_parts_d(pa, pb);
}
