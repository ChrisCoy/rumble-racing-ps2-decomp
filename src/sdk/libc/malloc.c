/* @orig func_00118A28 0x00118A28 */
#include "ps2types.h"

extern void *_impure_ptr;  /* _impure_ptr */
extern void *_malloc_r(void *reent, u32 size);  /* _malloc_r */

/* malloc(size): _malloc_r(_impure_ptr, size). */
void *malloc(u32 size)
{
    return _malloc_r(_impure_ptr, size);
}
