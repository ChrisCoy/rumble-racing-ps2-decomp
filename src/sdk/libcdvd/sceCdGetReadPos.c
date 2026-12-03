/* @orig func_001104C0 0x001104C0 */
#include "ps2types.h"

extern volatile s32 D_001DC038;

u32 sceCdGetReadPos(void)
{
    if (D_001DC038 == 1) {
        return *(volatile u32 *)0x201FABC0;
    }
    return 0;
}
