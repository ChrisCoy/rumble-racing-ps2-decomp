#include "ps2types.h"

extern void freelist_pool_free(void *pool); /* func_00155E50 */
extern void heap_free(void *ptr);           /* func_00121230 */

/*
 * fx_spark_emitter_destroy (@orig func_00173370)
 *
 * Releases the embedded particle freelist pool at emitter+4 and frees the
 * emitter struct itself.
 */
void fx_spark_emitter_destroy(u8 *emitter)
{
    freelist_pool_free(emitter + 4);
    heap_free(emitter);
}
