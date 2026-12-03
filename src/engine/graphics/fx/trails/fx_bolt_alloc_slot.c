#include "ps2types.h"

#define FX_BOLT_SLOT_FREE 1u

/*
 * fx_bolt_alloc_slot (@orig func_001AA610)
 *
 * Scans an emitter's 0x80-byte bolt slot pool (+0x80, count at +0x84) for the
 * first slot with FX_BOLT_SLOT_FREE (bit 0 at +0x78) set, or returns NULL.
 */
u8 *fx_bolt_alloc_slot(u8 *emitter)
{
    s32 count = *(s32 *)(emitter + 0x84);
    s32 i;
    for (i = 0; i < count; i++) {
        u8 *pool = *(u8 **)(emitter + 0x80);
        u8 *slot = pool + (i << 7);
        if ((*(u32 *)(slot + 0x78) & FX_BOLT_SLOT_FREE) != 0u) {
            return slot;
        }
    }
    return NULL;
}
