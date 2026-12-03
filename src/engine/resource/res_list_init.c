/* @orig func_00127B00 0x00127B00 */
#include "ps2types.h"

extern u32 D_001F018C; /* kept-resource list tail ($gp-0x1564) */
extern u32 D_001F0190; /* kept-resource list head ($gp-0x1560) */

/* Initializes the kept-resource doubly-linked list head and tail to NULL. */
void res_list_init(void)
{
    D_001F0190 = 0;
    D_001F018C = 0;
}
