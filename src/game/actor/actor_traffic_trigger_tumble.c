#include "ps2types.h"

extern u32 math_rand_next_b(void); /* func_00127E70 */

/*
 * actor_traffic_trigger_tumble (@orig func_0017E750)
 *
 * Resets a traffic actor's hit counter (+0xC4) and, if in normal state (bits
 * 31:30 == 0), probabilistically (12/16) transitions it into tumble state
 * (bit 30 set, bit 2 cleared).
 */
void actor_traffic_trigger_tumble(u8 *actor)
{
    u32 state = (*(u32 *)(actor + 0x154) >> 30) & 3;
    if (state == 1) {
        *(u16 *)(actor + 0xc4) = 0;
    } else if (state == 0) {
        if ((math_rand_next_b() & 0xf) < 12) {
            *(u32 *)(actor + 0x154) |= 0x40000000;
            math_rand_next_b();
            *(u32 *)(actor + 0x154) &= ~4;
            *(u16 *)(actor + 0xc4) = 0;
        }
    }
}
