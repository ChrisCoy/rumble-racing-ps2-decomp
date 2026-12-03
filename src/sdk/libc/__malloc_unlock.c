/* @orig func_00119860 0x00119860 */
#include "ps2types.h"

/**
 * __malloc_unlock - newlib's heap-unlock hook, called on every exit path of _malloc_r, _free_r and
 * _malloc_trim_r (after the matching __malloc_lock). Empty in this build: no locking.
 * Callers pass the reent pointer in $a0; ignored, so the prototype stays `void`.
 * @orig func_00119860
 */
void __malloc_unlock(void)
{
}
