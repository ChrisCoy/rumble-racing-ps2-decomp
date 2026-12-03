/* @orig func_0010A6A0 0x0010A6A0 */
#include "ps2types.h"

typedef struct {
    u32 value;
    u32 unk4;
    void *ptr8;
    void *ptrC;
} Struct001F7000;

extern Struct001F7000 D_001F7000;

/* Initializes D_001F7000 with value, zeroes unk4, sets ptr8 and ptrC to the end of the struct, and returns &D_001F7000. */
Struct001F7000 *sceTty_ring_init(u32 value) {
    Struct001F7000 *s = &D_001F7000;
    void *end = (void *)(s + 1);

    s->value = value;
    s->ptr8 = end;
    s->unk4 = 0;
    s->ptrC = end;
    return s;
}
