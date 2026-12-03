/* @orig func_00118A50 0x00118A50 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern void *_impure_ptr;
extern void _free_r(void *reent, void *mem);

void libc_free(void *ptr)
{
    _free_r(_impure_ptr, ptr);
}
