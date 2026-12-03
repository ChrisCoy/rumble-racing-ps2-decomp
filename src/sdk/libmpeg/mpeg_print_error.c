/* @orig func_00107EE0 0x00107EE0 */
#include "ps2types.h"
/* The original reaches its callee with a frameless tail jump (`j`); the build disables sibling calls
   globally, so enable them here: callees then run at the original stack depth. */
#pragma GCC optimize ("optimize-sibling-calls")


extern s32 printf(const char *fmt, ...);

void mpeg_print_error(const char *msg)
{
    printf((const char *)0x001E6228, msg);
}
