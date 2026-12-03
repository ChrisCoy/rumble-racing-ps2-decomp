/* @orig func_00119858 0x00119858 */
#include "ps2types.h"

/**
 * __malloc_lock - newlib's heap-lock hook. _malloc_r, _free_r and _malloc_trim_r call it on
 * entry (the matching __malloc_unlock runs on every exit path). Empty in this build: no locking.
 * The callers load the reent pointer into $a0 but this stub ignores it, so the prototype stays `void`.
 * @orig func_00119858
 */
void __malloc_lock(void)
{
}
