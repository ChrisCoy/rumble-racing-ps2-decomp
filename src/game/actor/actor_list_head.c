/* @orig func_0016BCC0 0x0016BCC0 */
#include "ps2types.h"

extern s32 D_001F25F8; /* global actor linked-list head */

/* Returns the head pointer of the global actor linked list. */
s32 actor_list_head(void)
{
    return D_001F25F8;
}
