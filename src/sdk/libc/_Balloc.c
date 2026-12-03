/* @orig func_00119868 0x00119868 */
#include "ps2types.h"

/*
 * Callee: memory allocator / calloc-like helper (possibly calloc(context, count, size) or similar)
 */
extern void *_calloc_r(void *ctx, u32 count, u32 size);

/*
 * Structure representing a Bigint / Balloc block (from standard dtoa / gdtoa / mprec Balloc)
 */
struct Bigint {
    struct Bigint *next;
    s32 k;
    s32 maxwds;
    s32 sign;
    s32 wds;
    u32 x[1];
};

struct AllocContext {
    u8 pad[0x4c];
    struct Bigint **freelist;
};

/*
 * func_00119868 (_Balloc)
 * Allocates a Bigint structure for big-number arithmetic (dtoa/strtod support).
 * Checks a freelist array stored at context offset 0x4c indexed by k.
 * If freelist is empty or not yet allocated, allocates via func_001165B8.
 */
struct Bigint *_Balloc(void *ctx, s32 k) {
    struct AllocContext *context = (struct AllocContext *)ctx;
    struct Bigint **freelist;
    struct Bigint *b;

    freelist = context->freelist;
    if (freelist == NULL) {
        freelist = (struct Bigint **)_calloc_r(ctx, 4, 0x10);
        context->freelist = freelist;
        if (freelist == NULL) {
            return NULL;
        }
    }

    b = freelist[k];
    if (b != NULL) {
        freelist[k] = b->next;
    } else {
        s32 x = 1 << k;
        b = (struct Bigint *)_calloc_r(ctx, 1, (x * 4) + 0x14);
        if (b == NULL) {
            return NULL;
        }
        b->k = k;
        b->maxwds = x;
    }

    b->sign = 0;
    b->wds = 0;
    return b;
}
