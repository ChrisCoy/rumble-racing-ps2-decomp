/* @orig func_0011ED78 0x0011ED78 */
#include "ps2types.h"

extern void __unpack_d(const u64 *in, u8 *out);
extern u8 *_fpadd_parts_d(u8 *a, u8 *b, u8 *dst);
extern u64 __pack_d(u8 *src);

u64 dpsub(u64 a, u64 b)
{
    u64 da = a;
    u64 db = b;
    u8 pa[0x20];
    u8 pb[0x20];
    u8 pc[0x20];
    __unpack_d(&da, pa);
    __unpack_d(&db, pb);
    *(u32 *)(pb + 4) ^= 1u;
    return __pack_d(_fpadd_parts_d(pa, pb, pc));
}
