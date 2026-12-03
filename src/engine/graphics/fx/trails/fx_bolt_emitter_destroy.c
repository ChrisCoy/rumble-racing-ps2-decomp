#include "ps2types.h"

extern void heap_free(void *ptr); /* func_00121230 */

/*
 * fx_bolt_emitter_destroy (@orig func_001AA730)
 *
 * Frees every bolt slot's spline node buffer (+0x60), the slot pool (+0x80),
 * and finally the bolt emitter struct itself.
 */
void fx_bolt_emitter_destroy(u8 *emitter)
{
    s32 i;
    u8 *slot;

    if (*(u8 **)(emitter + 0x80) != NULL) {
        slot = *(u8 **)(emitter + 0x80);
        for (i = 0; i < *(s32 *)(emitter + 0x84); i++) {
            heap_free(*(void **)(slot + 0x60));
            slot += 0x80;
        }
        heap_free(*(void **)(emitter + 0x80));
    }

    heap_free(emitter);
}
